/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kpkgadd — install a built package
 *
 *   kpkgadd [--force] [--root <path>] <name-version-release.tar.xz>
 *
 * The filename is the only metadata a package carries, so it is parsed back by
 * stripping suffixes: hyphens are legal in the NAME and not in the version or
 * the release. The one other thing an install reads is the `replaces =` line
 * of the recipe of that name in the ports tree.
 *
 * The rules this file keeps, each one a SILENT failure when it is broken:
 *
 *  - A file that cannot be placed aborts the install and no database entry is
 *    written. An entry written past a failure claims a complete install of a
 *    package that is half on disk.
 *  - The conflict scan and the install walk come off ONE list. Two walks
 *    gathered separately disagree about any path containing a space.
 *  - The scan asks the database about EVERY staged non-directory path, on an
 *    install and on an upgrade, whether or not the path is on disk. A path
 *    deleted from the root, or an upgrade over another package's file, is
 *    otherwise taken without a word and left claimed by two packages. A path
 *    another package claims is taken only from a package the recipe names in
 *    `replaces =`; any other claim refuses the install.
 *  - A staged directory whose path on the root is a file goes through the
 *    same scan and, when it passes, the file is unlinked before the directory
 *    is made. Left there, every path beneath it fails with ENOTDIR and the
 *    install aborts half-written.
 *  - An upgrade removes orphans: a file present in the old version and absent
 *    from the new otherwise stays on disk forever, owned by nothing. "Absent"
 *    is judged on the canonical spelling, and a path another package claims
 *    is never an orphan: `./bin/x` in the old version and `./usr/bin/x` in
 *    the new are one file, and deleting it deletes what was just installed.
 *  - `./.POSTINSTALL` is kept out of the manifest. It is deliberately never
 *    installed, so an entry for it has a removal try `rm -f /./.POSTINSTALL`.
 *  - The database is edited under its writer lock (kp_db_lock), taken before
 *    ownership is read and released after the index triggers, on every return.
 *    Two installs deciding conflicts against one table while the other is
 *    rewriting it each place a file the other then claims. A postinstall hook
 *    runs inside the lock, so a hook that calls kpkg never returns.
 *  - The database entry and its sidecars are replaced (kb_replace_all),
 *    never truncated and rewritten, and the filesystems are settled
 *    (kp_db_settle) once the files are placed and again before the lock is
 *    released. A power cut part-way leaves the previous entry, naming the
 *    previous version, so the package in flight is the one a rerun
 *    installs; no entry is ever empty, and none names files that are not
 *    yet on disk.
 *  - The run-time needs (`<db>/.needs/<name>`, kpkg.h) are measured from the
 *    installed files after the hook, like the file record, and every
 *    install replaces them: a record left from the previous version names
 *    what that version's files needed.
 *  - Under FACETS=run the development and documentation files are taken
 *    out of the stage and the manifest before the conflict scan (facets.c),
 *    so a file left out is never placed, scanned, recorded or swept; what
 *    was left out goes to `<db>/.facets/<name>`.
 *  - Nothing cosmetic may abort the install. A path canonicalisation done only
 *    to pretty-print a destination in a log line fails on a symlink loop, and
 *    an install that dies there dies for a reason that never mattered.
 * ---------------------------------
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#include "kdos-kpkg.h"

/* <name>-<version>-<release>.tar.xz, taken apart from the right. */
static int split_pkgname(const char *base, char *name, char *ver, char *rel,
			 size_t cap)
{
	char b[512];
	kb_strlcpy(b, base, sizeof(b));

	size_t n = strlen(b);
	if (n > 7 && !strcmp(b + n - 7, ".tar.xz"))
		b[n - 7] = 0;

	char *dash = strrchr(b, '-');
	if (!dash)
		return -1;
	kb_strlcpy(rel, dash + 1, cap);
	*dash = 0;

	dash = strrchr(b, '-');
	if (!dash)
		return -1;
	kb_strlcpy(ver, dash + 1, cap);
	*dash = 0;

	kb_strlcpy(name, b, cap);
	return *name && *ver && *rel ? 0 : -1;
}

/* ──────────────────────────────────────────────────────────────────────── */

/* The manifest is the extraction's own listing: `tar -xpvf` prints to stdout
 * exactly what `tar -tf` prints for the same archive, so the package is
 * decompressed once and the listing is taken from that one pass. It stays
 * verbatim — ./-prefixed, directories with a trailing slash — because removal
 * keys off that slash. The extraction runs with `--quoting-style=literal`, so
 * each line is the name's own bytes: GNU tar's default escapes every byte
 * outside printable ASCII, and an escaped line names no file, so removal and
 * every ownership question miss it. A name holding a newline cannot be one
 * line, and no package ships one. `./.POSTINSTALL` is dropped: it is hoisted
 * out before installation and was never a file the package owns. `raw` is
 * consumed. */
static char *manifest(char *raw, size_t *len)
{
	KbBuf out = {0};
	for (char *line = raw, *next; line && *line; line = next) {
		char *nl = strchr(line, '\n');
		next = nl ? nl + 1 : NULL;
		if (nl)
			*nl = 0;
		if (!strcmp(line, "./.POSTINSTALL"))
			continue;
		kb_buf_printf(&out, "%s\n", line);
	}
	free(raw);
	if (!out.p)
		kb_buf_str(&out, "");
	if (len)
		*len = out.n;
	return out.p;
}

/* Every path in the staged tree, directories first (pre-order), so reversing
 * the list gives children before their parent. */
static void walk(const char *root, const char *rel, KbBuf *dirs, KbBuf *files)
{
	char *dir = *rel ? kb_path_join(root, rel) : kb_strdup(root);
	char **names = kb_listdir(dir, NULL);
	for (char **p = names; p && *p; p++) {
		char *child = *rel ? kb_path_join(rel, *p) : kb_strdup(*p);
		char *full = kb_path_join(dir, *p);
		struct stat st;
		if (lstat(full, &st) == 0 && S_ISDIR(st.st_mode) &&
		    !S_ISLNK(st.st_mode)) {
			kb_buf_printf(dirs, "%s\n", child);
			walk(root, child, dirs, files);
		} else {
			kb_buf_printf(files, "%s\n", child);
		}
		free(child);
		free(full);
	}
	kb_strv_free(names);
	free(dir);
}

static int for_each(const char *blob, int (*fn)(const char *, void *), void *u)
{
	for (const char *line = blob; line && *line;) {
		const char *nl = strchr(line, '\n');
		size_t n = nl ? (size_t)(nl - line) : strlen(line);
		char one[1024];
		if (n < sizeof(one)) {
			memcpy(one, line, n);
			one[n] = 0;
			if (fn(one, u) != 0)
				return -1;
		}
		line = nl ? nl + 1 : NULL;
	}
	return 0;
}

/* ──────────────────────────────────────────────────────────────────────── */

typedef struct {
	const char *stage;
	const char *root;
	int conflicts;
	KbBuf *report;
	const KpOwned *owned;
	/* The package being installed, whose own claims (an upgrade's old
	 * version) are never a conflict. */
	const char *self;
	/* The recipe's `replaces =`, space-separated. A path one of these
	 * claims is recorded rather than refused: the path and the package
	 * that has to give it up. */
	const char *replaces;
	char **taken;
	char **taken_from;
	int ntaken, taken_cap;
	/* The installed version and release are the ones going in: a facet
	 * restore or a forced reinstall. place() then keeps an unchanged file
	 * where it is; `kept` counts them. */
	int same;
	int kept;
} Ctx;

static void take_note(Ctx *x, const char *rel, const char *from)
{
	if (x->ntaken == x->taken_cap) {
		x->taken_cap = x->taken_cap ? x->taken_cap * 2 : 64;
		char **p = kb_calloc((size_t)x->taken_cap, sizeof(*p));
		char **f = kb_calloc((size_t)x->taken_cap, sizeof(*f));
		/* The first growth has no old arrays: memcpy from NULL is
		 * undefined even for zero bytes. */
		if (x->ntaken) {
			memcpy(p, x->taken, (size_t)x->ntaken * sizeof(*p));
			memcpy(f, x->taken_from,
			       (size_t)x->ntaken * sizeof(*f));
		}
		free(x->taken);
		free(x->taken_from);
		x->taken = p;
		x->taken_from = f;
	}
	x->taken[x->ntaken] = kb_strdup(rel);
	x->taken_from[x->ntaken] = kb_strdup(from);
	x->ntaken++;
}

/* `name` as a whole word of the space-separated `replaces =` list. */
static int declared(const char *list, const char *name)
{
	size_t nl = strlen(name);
	for (const char *p = list; p && *p;) {
		while (*p == ' ' || *p == '\t')
			p++;
		size_t n = strcspn(p, " \t");
		if (n == nl && !strncmp(p, name, nl))
			return 1;
		p += n;
	}
	return 0;
}

static int check_conflict(const char *rel, void *u)
{
	Ctx *x = u;

	/* A conflict is between PACKAGES. A file that exists but that no
	 * installed package claims is adopted, not refused: `00_cross` and
	 * `10_bootstrap` install tar, musl, binutils and gcc by hand, leaving
	 * files no database entry owns, and the self-hosting phase rebuilds
	 * exactly those packages with kpkg. Refusing them makes the bootstrap
	 * impossible. The question goes to the database whether or not the
	 * path is on disk: a file deleted from the root is still claimed. */
	const char *owner =
		x->owned ? kp_owned_other(x->owned, rel, x->self) : NULL;
	if (!owner)
		return 0;

	/* Symlink splice: a link-to-directory landing on a link-to-directory
	 * is the usual /lib -> /usr/lib shape, not a conflict. It is skipped
	 * at install time too. */
	char *src = kb_path_join(x->stage, rel);
	char *dst = kb_path_join(x->root, rel);
	struct stat ss, ds;
	int splice = lstat(dst, &ds) == 0 && lstat(src, &ss) == 0 &&
		     S_ISLNK(ss.st_mode) && kb_is_dir(src) &&
		     S_ISLNK(ds.st_mode) && kb_is_dir(dst);
	free(src);
	free(dst);
	if (splice)
		return 0;

	if (declared(x->replaces, owner)) {
		take_note(x, rel, owner);
	} else {
		x->conflicts++;
		kb_buf_printf(x->report, "\n  %s (owned by %s)", rel, owner);
	}
	return 0;
}

/* The staged non-directory paths as a vector, for the ownership load. */
typedef struct {
	char **v;
	int n, cap;
} Paths;

static int collect(const char *rel, void *u)
{
	Paths *p = u;
	if (p->n == p->cap) {
		p->cap = p->cap ? p->cap * 2 : 64;
		char **nv = kb_calloc((size_t)p->cap, sizeof(*nv));
		if (p->n)
			memcpy(nv, p->v, (size_t)p->n * sizeof(*nv));
		free(p->v);
		p->v = nv;
	}
	p->v[p->n++] = kb_strdup(rel);
	return 0;
}

static void paths_free(Paths *p)
{
	for (int i = 0; i < p->n; i++)
		free(p->v[i]);
	free(p->v);
}

/* `<sha256> <mode> ./<path>` for every placed regular file, the record
 * `kpkg check` compares the root against. Taken from the root once the
 * install hook has run, so it is what this install left there. */
typedef struct {
	const char *root;
	KbBuf *out;
} Record;

static int record_file(const char *rel, void *u)
{
	Record *r = u;
	char *dst = kb_path_join(r->root, rel);
	struct stat st;
	char hex[65];
	if (lstat(dst, &st) == 0 && S_ISREG(st.st_mode) &&
	    kb_sha256_file(dst, hex) == 0)
		kb_buf_printf(r->out, "%s %04o ./%s\n", hex,
			      (unsigned)(st.st_mode & 07777), rel);
	free(dst);
	return 0;
}

/* The `replaces =` line of the recipe named `name`, or "" when the ports tree
 * holds no such recipe. */
static void read_replaces(const KpConf *c, const char *name, char *out,
			  size_t cap)
{
	char *dir = NULL;
	char err[1024];
	out[0] = 0;
	if (kp_port_find(c, name, &dir, err, sizeof(err)) == 1)
		kp_recipe_key(dir, "replaces", out, cap);
	free(dir);
}

/* A staged directory whose path on the root is a file — a zipped Python egg
 * that a new version ships unpacked. Asked about like a file: the path is
 * replaced only when no other package claims it. */
static int blocked_dir(const char *root, const char *rel)
{
	char *dst = kb_path_join(root, rel);
	struct stat ds;
	int blocked = lstat(dst, &ds) == 0 && !S_ISDIR(ds.st_mode) &&
		      !kb_is_dir(dst);
	free(dst);
	return blocked;
}

typedef struct {
	const char *root;
	Paths *p;
} Blocked;

static int collect_blocked(const char *rel, void *u)
{
	Blocked *b = u;
	if (blocked_dir(b->root, rel))
		collect(rel, b->p);
	return 0;
}

static int mkdirs(const char *rel, void *u)
{
	Ctx *x = u;
	char *dst = kb_path_join(x->root, rel);
	/* Unlinked first, or every path beneath it fails with ENOTDIR. The
	 * dirs list is pre-order, so a child of a replaced path is never
	 * asked: its lstat is ENOTDIR, not a file. */
	if (blocked_dir(x->root, rel) && unlink(dst) == 0)
		kp_msg("Replacing file %s with a directory", rel);
	kb_mkdir_p(dst);
	free(dst);
	return 0;
}

/* The EXDEV path: reproduce `src` at `dst` rather than moving it. Every type a
 * package can legitimately carry is handled — a regular file loses its mode if
 * copied naively, and a symlink or a device node cannot be copied as bytes at
 * all, which is exactly what a /dev entry is. Returns 0 on success. */
static int copy_across(const char *src, const char *dst)
{
	struct stat st;
	if (lstat(src, &st) != 0)
		return -1;

	unlink(dst);	/* replacing, not merging */

	if (S_ISLNK(st.st_mode)) {
		char target[4096];
		ssize_t n = readlink(src, target, sizeof(target) - 1);
		if (n < 0)
			return -1;
		target[n] = 0;
		return symlink(target, dst);
	}
	if (S_ISCHR(st.st_mode) || S_ISBLK(st.st_mode) || S_ISFIFO(st.st_mode) ||
	    S_ISSOCK(st.st_mode))
		return mknod(dst, st.st_mode, st.st_rdev);
	if (S_ISDIR(st.st_mode))
		return kb_mkdir_p(dst);

	if (kb_copy_file(src, dst) != 0)
		return -1;
	/* After the bytes, because kb_copy_file creates with the umask — and a
	 * fusermount3 that arrives without its setuid bit is a rootless
	 * fuse-overlayfs that cannot mount. */
	if (chmod(dst, st.st_mode & 07777) != 0)
		return -1;
	return 0;
}

/* Both paths are symlinks with the same target text. */
static int same_link(const char *src, const char *dst)
{
	char a[4096], b[4096];
	ssize_t na = readlink(src, a, sizeof(a));
	ssize_t nb = readlink(dst, b, sizeof(b));
	return na >= 0 && na < (ssize_t)sizeof(a) && na == nb &&
	       memcmp(a, b, (size_t)na) == 0;
}

/* `dst` is a regular file with the staged file's size, mode, owner and
 * bytes. */
static int same_file(const char *src, const char *dst)
{
	struct stat ss, ds;
	if (lstat(src, &ss) != 0 || lstat(dst, &ds) != 0 ||
	    !S_ISREG(ss.st_mode) || !S_ISREG(ds.st_mode) ||
	    ss.st_size != ds.st_size || ss.st_mode != ds.st_mode ||
	    ss.st_uid != ds.st_uid || ss.st_gid != ds.st_gid)
		return 0;
	FILE *a = fopen(src, "rb");
	FILE *b = a ? fopen(dst, "rb") : NULL;
	int same = a && b;
	char ba[65536], bb[65536];
	while (same) {
		size_t na = fread(ba, 1, sizeof(ba), a);
		size_t nb = fread(bb, 1, sizeof(bb), b);
		if (na != nb || memcmp(ba, bb, na) != 0 || ferror(a) ||
		    ferror(b))
			same = 0;
		else if (na == 0)
			break;
	}
	if (a)
		fclose(a);
	if (b)
		fclose(b);
	return same;
}

/* A link to a directory on the root is never replaced: the root's
 * directories are reached through it (/lib -> usr/lib, an icon theme's
 * 16@2x -> 16), and putting a file or a different link there would cut off
 * everything below it. A staged link with the same target is the link the
 * root already has, whether this package or another put it there, and is
 * dropped without a word; any other staged entry is reported by its path on
 * the root and left out.
 *
 * A same-version install (Ctx.same: a facet restore, a forced reinstall)
 * keeps a regular file that already has the staged file's size, mode, owner
 * and bytes, and drops the staged copy. Renamed over, the file would get a
 * new inode with the same contents: every running program that maps it then
 * maps a deleted file, and the restarts check behind kdos-notice tells the
 * user to log out after an install that changed nothing. Every other install
 * replaces the file, whatever it holds. */
static int place(const char *rel, void *u)
{
	Ctx *x = u;
	char *src = kb_path_join(x->stage, rel);
	char *dst = kb_path_join(x->root, rel);
	int rc = 0;

	struct stat ds;
	if (lstat(dst, &ds) == 0 && S_ISLNK(ds.st_mode) && kb_is_dir(dst)) {
		if (same_link(src, dst))
			unlink(src);
		else
			kp_msg("Skipping /%s (a link to a directory on the "
			       "root; the package ships something else there)",
			       rel);
	} else if (lstat(dst, &ds) == 0 && S_ISDIR(ds.st_mode) &&
		   !S_ISLNK(ds.st_mode)) {
		kp_err("Conflict: %s is a file in package but a directory on "
		       "system", rel);
	} else if (x->same && same_file(src, dst)) {
		unlink(src);
		x->kept++;
	} else {
		if (rename(src, dst) < 0) {
			/* The staging dir is on the target fs so that placing a
			 * file is a rename — but the target fs is not one
			 * filesystem. /dev, /proc, /sys, /run and /tmp are all
			 * separate mounts inside the build chroot, so a package
			 * shipping ANY path under one of them gets EXDEV;
			 * without this copy fallback the install aborts
			 * half-written. libfuse is the real case: its
			 * install_helper mknods a /dev/fuse into DESTDIR. */
			if (errno == EXDEV && copy_across(src, dst) == 0) {
				unlink(src);
			} else {
				kp_err("Failed to install %s: %s", rel,
				       strerror(errno));
				rc = -1;
			}
		}
	}
	free(src);
	free(dst);
	return rc;
}

/* ──────────────────────────────────────────────────────────────────────── */

/* The one root check of kpkgadd, kpkgdel and kpkg facets --strip. The test
 * is "is this a directory I can write", not "am I uid 0": a build installs
 * into a sysroot it owns without being root, and a uid check would refuse
 * it. A root that is missing or is not a directory is a mistyped path and
 * reads "no such directory", as `kpkg list` says it; access() alone passes a
 * writable regular file, which would then fail at the database lock with a
 * message naming a path under a file. The rest of the message follows errno,
 * since a read-only root is not a permission problem and telling root to run
 * as root hides the typo; the three commands share it so that their messages,
 * and the pages that list them, agree. */
int kp_root_unwritable(const char *root)
{
	struct stat st;
	int e;
	if (stat(root, &st) == 0 && !S_ISDIR(st.st_mode))
		e = ENOTDIR;
	else if (access(root, W_OK) == 0)
		return 0;
	else
		e = errno;
	if (e == ENOENT || e == ENOTDIR)
		kp_err("no such directory: %s", root);
	else if (e == EROFS)
		kp_err("%s is read-only", root);
	else if (e == EACCES || e == EPERM)
		kp_err("cannot write to %s — run as root", root);
	else
		kp_err("cannot write to %s: %s", root, strerror(e));
	return 1;
}

/* ──────────────────────────────────────────────────────────────────────── */

void kp_db_shown(const KpConf *c, char *buf, size_t cap)
{
	size_t n = strlen(c->root);
	while (n && c->root[n - 1] == '/')
		n--;
	snprintf(buf, cap, "%.*s%s%s", (int)n, c->root,
		 c->pkgdb_dir[0] == '/' ? "" : "/", c->pkgdb_dir);
}

int add_main(int argc, char **argv)
{
	KpConf c;
	kp_conf_load(&c);

	int force = 0;
	const char *pkgfile = NULL;

	for (int i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "-f") || !strcmp(argv[i], "--force"))
			force = 1;
		else if (!strcmp(argv[i], "--root") && i + 1 < argc)
			kb_strlcpy(c.root, argv[++i], sizeof(c.root));
		else if (argv[i][0] == '-' && argv[i][1]) {
			/* An unknown option is rejected rather than falling
			 * through to become the package FILE: taken as one, a
			 * stray flag produces "Package file not found:
			 * --whatever". */
			kp_err("unknown option: %s", argv[i]);
			return 1;
		} else
			pkgfile = argv[i];
	}

	if (!pkgfile) {
		fprintf(stderr, "Usage: kpkgadd [--force] [--root <path>] "
		       "<package.tar.xz>\n");
		return 2;
	}
	if (!kb_path_exists(pkgfile)) {
		kp_err("Package file not found: %s", pkgfile);
		return 1;
	}

	/*
	 * The signature, BEFORE anything is unpacked.
	 *
	 * A `<file>.sig` that does not verify stops the install: a bad signature
	 * is a stronger statement than no signature, and treating the two the
	 * same is how signing becomes decoration. An ABSENT sidecar is allowed
	 * by default, because the packages kpkg builds locally are the
	 * overwhelming majority and are never signed — `KPKG_REQUIRE_SIG=1` is
	 * the stricter rule for a machine that only installs from a binhost.
	 */
	const char *req = getenv("KPKG_REQUIRE_SIG");
	int need_sig = req && *req && strcmp(req, "0");
	char signer[KSIG_ID_HEX];
	int vr = kp_verify_package(pkgfile, need_sig, signer);
	if (vr < 0) {
		kp_err("%s: signature check FAILED — not installing", pkgfile);
		return 1;
	}
	if (vr == 0)
		kp_msg("Signature good (key %s)", signer);

	const char *root = c.root[0] ? c.root : "/";
	if (kp_root_unwritable(root))
		return 1;

	char name[256], ver[128], rel[128];
	if (split_pkgname(kb_basename(pkgfile), name, ver, rel, sizeof(name))) {
		kp_err("Cannot parse a name-version-release out of %s", pkgfile);
		return 1;
	}

	char *db = kp_db_dir(&c);
	char *dbfile = kb_path_join(db, name);

	char iver[128] = {0}, irel[128] = {0};
	int upgrade = kp_installed_version(&c, name, iver, sizeof(iver), irel,
					   sizeof(irel)) == 0;
	if (upgrade)
		kp_msg("Upgrading %s (%s-%s => %s-%s)", name, iver, irel, ver, rel);
	else
		kp_msg("Installing %s-%s-%s", name, ver, rel);

	/* Staging lives on the TARGET filesystem so that placing a file is a
	 * rename and not a copy. */
	char *vartmp = kb_path_join(root, "var/tmp");
	kb_mkdir_p(vartmp);
	char tmpl[1024];
	snprintf(tmpl, sizeof(tmpl), "%s/kpkgadd.XXXXXX", vartmp);
	free(vartmp);
	if (!mkdtemp(tmpl)) {
		kp_err("cannot create a staging directory: %s", strerror(errno));
		return 1;
	}

	KbArgv x = {0};
	kb_argv_add(&x, "tar");
	/*
	 * ONE DECODER THREAD, or a package fails to install on a small machine.
	 * xz decodes a multi-block file with a thread per core by default, and
	 * every thread of a -9 package with 32 MiB blocks holds about 100 MB, so
	 * a large package on a 4 GB live session is killed by kdos-oomd after
	 * anything else has used the memory. One thread holds the 64 MiB
	 * dictionary and little more. tar splits the compressor on spaces
	 * itself; there is no shell involved.
	 */
	kb_argv_add(&x, "--use-compress-program=xz -T1");
	kb_argv_add(&x, "--quoting-style=literal");
	/*
	 * `-p` OR EVERY SETUID BIT IN EVERY PACKAGE IS SILENTLY DROPPED.
	 *
	 * GNU tar restores permissions in full only for the superuser unless
	 * it is asked; extracting as an ordinary user applies the umask and
	 * strips setuid and setgid without a word. Without `-p`, a build run
	 * as a person rather than as root produces an image whose `su`,
	 * `mount` and `newuidmap` are plain executables — and nothing fails
	 * until something needs the privilege, in a program that has no way
	 * to say why it cannot have it.
	 */
	kb_argv_add(&x, "-xpvf");
	kb_argv_add(&x, pkgfile);
	kb_argv_add(&x, "-C");
	kb_argv_add(&x, tmpl);
	kb_argv_end(&x);
	KbBuf listing = {0};
	/* tar's and xz's stderr reach ours, so a failed extraction says why
	 * (a killed decoder, a short file, a full disk) beside the line below;
	 * the -v listing goes to the capture, not to the terminal. */
	int was_verbose = kb_proc_verbose;
	kb_proc_verbose = 1;
	/* Flushed first: a piped stdout holds the Installing line in its buffer,
	 * and the log would read tar's complaint before the package it is
	 * about. */
	fflush(stdout);
	fflush(stderr);
	int xrc = kb_run_capture_buf(&x, &listing);
	kb_proc_verbose = was_verbose;
	if (xrc != 0) {
		kp_err("Failed to extract %s", pkgfile);
		kb_buf_free(&listing);
		kb_rmtree(tmpl);
		return 1;
	}
	size_t mn = 0;
	char *m = manifest(listing.p, &mn);

	/* The hook is hoisted out of the tree before anything is placed, so it
	 * is never installed and never owned. */
	char *hook = kb_path_join(tmpl, ".POSTINSTALL");
	char *hook_kept = NULL;
	if (kb_path_exists(hook)) {
		char keep[1032];
		snprintf(keep, sizeof(keep), "%s.hook", tmpl);
		if (rename(hook, keep) == 0)
			hook_kept = kb_strdup(keep);
	}
	free(hook);

	/* THE FACETS (facets.c), before anything is scanned or placed. Under
	 * FACETS=run a first install, and an upgrade of a package that has a
	 * facet record, leave the development and documentation files out of
	 * the stage and the manifest; an upgrade of a package installed whole
	 * stays whole, which is what keeps a `kdos update install --dev`
	 * restore across updates. Every whole install drops the record. */
	int strip = 0;
	if (c.facets_run) {
		char *was = upgrade ? kp_installed_facets(&c, name, NULL) : NULL;
		strip = !upgrade || was;
		free(was);
	}
	KbBuf left = {0};
	kb_buf_str(&left, "");
	if (strip) {
		char extra[1024];
		kp_facets_extra(&c, name, extra, sizeof(extra));
		KpFacetSplit fs;
		kp_facets_split(tmpl, m, extra, &fs);
		if (fs.nfiles)
			kp_msg("Leaving out %d development and documentation "
			       "file%s (FACETS=run)", fs.nfiles,
			       fs.nfiles == 1 ? "" : "s");
		kp_facets_remove(tmpl, fs.gone.p, NULL, NULL);
		free(m);
		m = fs.keep.p;
		mn = fs.keep.n;
		fs.keep.p = NULL;
		kb_buf_add(&left, fs.left.p, fs.left.n);
		kp_facets_split_free(&fs);
	}

	KbBuf dirs = {0}, files = {0};
	walk(tmpl, "", &dirs, &files);

	char replaces[1024];
	read_replaces(&c, name, replaces, sizeof(replaces));
	Ctx ctx = { tmpl, root, 0, NULL, NULL, name, replaces,
		    NULL, NULL, 0, 0,
		    upgrade && !strcmp(iver, ver) && !strcmp(irel, rel), 0 };

	int lock = kp_db_lock(&c);
	if (lock < 0) {
		int e = errno;
		char shown[1100];
		kp_db_shown(&c, shown, sizeof(shown));
		kp_err("cannot lock the package database %s: %s", shown,
		       strerror(e));
		kb_rmtree(tmpl);
		return 1;
	}

	/* `--force` skips the scan outright: the files are placed over
	 * whatever claims them and both packages keep the claim. */
	if (!force) {
		Paths pv = { NULL, 0, 0 };
		for_each(files.p, collect, &pv);
		Blocked bl = { root, &pv };
		for_each(dirs.p, collect_blocked, &bl);
		KbBuf report = {0};
		if (pv.n) {
			/* Loaded once, for exactly the paths it is asked
			 * about. */
			KpOwned *owned = kp_owned_load_some(&c, pv.v, pv.n);
			ctx.owned = owned;
			ctx.report = &report;
			for (int i = 0; i < pv.n; i++)
				check_conflict(pv.v[i], &ctx);
			kp_owned_free(owned);
			ctx.owned = NULL;
		}
		paths_free(&pv);
		if (ctx.conflicts) {
			kp_err("File conflict detected:%s\n"
			       "  %s may take a path from a package only "
			       "when its recipe names that package in "
			       "`replaces =`", report.p, name);
			kb_buf_free(&report);
			for (int i = 0; i < ctx.ntaken; i++) {
				free(ctx.taken[i]);
				free(ctx.taken_from[i]);
			}
			free(ctx.taken);
			free(ctx.taken_from);
			kb_rmtree(tmpl);
			close(lock);
			return 1;
		}
		kb_buf_free(&report);
	}

	for_each(dirs.p, mkdirs, &ctx);
	if (for_each(files.p, place, &ctx) != 0) {
		kp_err("install of %s aborted; the tree is partially written",
		       name);
		kb_rmtree(tmpl);
		close(lock);
		return 1;
	}
	if (ctx.kept)
		kp_msg("Keeping %d unchanged file%s in place", ctx.kept,
		       ctx.kept == 1 ? "" : "s");

	KpTriggers trig = {0};

	/* An upgrade drops what the old version owned and the new one does not.
	 * Deepest first, so a directory is only removed once it is empty, and
	 * only when no other package lists it: an empty directory may be
	 * another package's (hicolor-icon-theme's icon sizes, which an icon set
	 * that stopped shipping one leaves empty), and removing it fails that
	 * package's `kpkg check`. */
	if (upgrade) {
		size_t on = 0;
		char *old = kb_read_all(dbfile, &on);
		if (old) {
			/* Both sides canonical, each line fenced by newlines so
			 * that a path matches only as a whole line. */
			KpCanon canon;
			kp_canon_load(&c, &canon);
			KbBuf keep = {0};
			kb_buf_str(&keep, "\n");
			for (char *l = m, *e; l && *l; l = e ? e + 1 : NULL) {
				e = strchr(l, '\n');
				if (e)
					*e = 0;
				char *k = kp_canon_path(&canon, l);
				kb_buf_printf(&keep, "%s\n", k);
				free(k);
				if (e)
					*e = '\n';
			}
			char *body = strchr(old, '\n');
			int lines = 0, pcap = 8192;
			/* Grown, not capped: zig's manifest is 20831 paths and
			 * a fixed ceiling silently leaves the tail owned by a
			 * version that is no longer installed. */
			char **paths = kb_calloc((size_t)pcap, sizeof(*paths));
			for (char *l = body ? body + 1 : old; l && *l;) {
				char *nl = strchr(l, '\n');
				if (nl)
					*nl = 0;
				if (*l) {
					if (lines == pcap) {
						pcap *= 2;
						char **nv = kb_calloc(
							(size_t)pcap,
							sizeof(*nv));
						memcpy(nv, paths,
						       (size_t)lines *
							       sizeof(*nv));
						free(paths);
						paths = nv;
					}
					paths[lines++] = l;
				}
				l = nl ? nl + 1 : NULL;
			}
			/* An orphan is a path of the old version the new one
			 * does not list. Only an orphan FILE is asked about,
			 * so only those claims are read. */
			char *orphan = kb_calloc((size_t)(lines ? lines : 1), 1);
			char **ask = kb_calloc((size_t)(lines ? lines : 1),
					       sizeof(*ask));
			int nask = 0;
			for (int i = 0; i < lines; i++) {
				char *k = kp_canon_path(&canon, paths[i]);
				KbBuf pat = {0};
				kb_buf_printf(&pat, "\n%s\n", k);
				orphan[i] = strstr(keep.p, pat.p) == NULL;
				kb_buf_free(&pat);
				free(k);
				size_t vl = strlen(paths[i]);
				if (orphan[i] && vl && paths[i][vl - 1] != '/')
					ask[nask++] = paths[i];
			}
			KpOwned *owned = kp_owned_load_some(&c, ask, nask);
			KpDirClaims claims;
			int claimed = 0;
			for (int i = lines - 1; i >= 0; i--) {
				if (!orphan[i])
					continue;
				char *victim = kb_path_join(root, paths[i]);
				size_t vl = strlen(paths[i]);
				const char *rel = paths[i];
				if (!strncmp(rel, "./", 2))
					rel += 2;
				const char *other = NULL;
				if (vl && paths[i][vl - 1] == '/') {
					/* The database still holds the old
					 * version, so its own claim is among
					 * them and is the one dropped. */
					if (!claimed) {
						kp_dirclaims_load(&c, &claims);
						claimed = 1;
					}
					if (!kp_dirclaims_drop(&claims, paths[i]) &&
					    rmdir(victim) == 0)
						kp_triggers_gone(&trig, paths[i]);
				} else if ((other = kp_owned_other(owned, rel,
								   name))) {
					kp_msg("Keeping %s: %s claims it",
					       paths[i], other);
				} else if (unlink(victim) == 0) {
					kp_msg("Removing orphan %s", paths[i]);
					kp_triggers_gone(&trig, paths[i]);
				}
				free(victim);
			}
			if (claimed)
				kp_dirclaims_free(&claims);
			free(orphan);
			free(ask);
			free(paths);
			kb_buf_free(&keep);
			kp_owned_free(owned);
		}
		free(old);
	}

	kb_rmtree(tmpl);

	kp_triggers_note(&trig, m);
	kb_mkdir_p(db);

	/* The files, on disk BEFORE the entry that names them: after a power
	 * cut before this, the entry is still the old version's (or absent)
	 * and a rerun installs the package again; after it, the files the
	 * entry names hold their bytes. */
	if (kp_db_settle(&c) != 0)
		kp_msg("Warning: a filesystem under %s reported a write error",
		       root);

	/* The recipe hash goes BEFORE the entry is replaced: it names the
	 * recipe the previous bytes were built from, and nothing here knows
	 * what these were built from. The caller that does (kpkg install,
	 * --commit, binhost) records it again once this returns; left in
	 * place, the solver would take these bytes for that recipe's build.
	 * Absent reads as unknown, so an interruption past here is safe. */
	{
		char *rdir = kb_path_join(db, ".recipe");
		char *rfile = kb_path_join(rdir, name);
		unlink(rfile);
		free(rfile);
		free(rdir);
	}

	KbBuf entry = {0};
	kb_buf_printf(&entry, "%s %s\n", ver, rel);
	kb_buf_add(&entry, m, mn);
	int wrote = kb_replace_all(dbfile, entry.p, entry.n);
	kb_buf_free(&entry);
	free(m);

	/* The package file's hash, after the entry and only when it landed:
	 * the package store keys every dependent port on it, and a hash beside
	 * an entry that is not there names an install that did not happen. An
	 * unwritten sidecar reads as unknown, which only costs a store hit. */
	char pkgsha[65];
	if (wrote == 0 && kb_sha256_file(pkgfile, pkgsha) == 0)
		kp_record_pkg_sha(&c, name, pkgsha);
	if (wrote == 0 && !strip)
		kp_forget_facets(&c, name);
	else if (wrote == 0 && kp_record_facets(&c, name, left.p, left.n) != 0)
		kp_msg("Warning: no facet record written for %s; it upgrades "
		       "whole", name);
	kb_buf_free(&left);

	/* The new owner's entry is written FIRST and the old owners are edited
	 * after: an interruption in between leaves a path claimed twice, which
	 * is recoverable, rather than claimed by nobody, which is not. */
	for (int i = 0; i < ctx.ntaken; i++) {
		if (!ctx.taken_from[i])
			continue;
		const char *from = ctx.taken_from[i];
		char *group[512];
		int gn = 0;
		for (int j = i; j < ctx.ntaken && gn < 512; j++) {
			if (ctx.taken_from[j] && !strcmp(ctx.taken_from[j], from)) {
				group[gn++] = ctx.taken[j];
				if (j != i) {
					free(ctx.taken_from[j]);
					ctx.taken_from[j] = NULL;
				}
			}
		}
		int dropped = kp_db_drop_paths(&c, from, group, gn);
		if (dropped)
			kp_msg("Taking %d path%s from %s", dropped,
			       dropped == 1 ? "" : "s", from);
	}
	for (int i = 0; i < ctx.ntaken; i++) {
		free(ctx.taken[i]);
		free(ctx.taken_from[i]);
	}
	free(ctx.taken);
	free(ctx.taken_from);

	if (hook_kept) {
		KbArgv h = {0};
		kb_argv_add(&h, hook_kept);
		kb_argv_end(&h);
		setenv("PKG_ROOT", root, 1);
		/* The version this install replaced, "<version>-<release>",
		 * empty on a first install: a hook compares it with its own
		 * $version-$release to tell a same-version reinstall. */
		char old[260] = "";
		if (upgrade)
			snprintf(old, sizeof(old), "%s-%s", iver, irel);
		setenv("PKG_OLD_VERSION", old, 1);
		/* The hook inherits stdio: whatever it prints belongs in the
		 * build log, the same way it did when a shell ran it. */
		if (kb_run_tty(&h) != 0)
			kp_msg("Warning: Postinstall hook failed");
		unlink(hook_kept);
		free(hook_kept);
	}

	/* The file record, beside the entry and replaced with it, taken after
	 * the hook: a hook that sets a mode (dbus's setuid helper) or
	 * regenerates a file its package ships (ca-certificates' bundle) would
	 * otherwise fail `kpkg check` on every root it was installed into. An
	 * upgrade whose record cannot be written leaves none, never the old
	 * version's: a stale record reports every file this install changed. */
	if (wrote == 0) {
		KbBuf rec = {0};
		Record r = { root, &rec };
		for_each(files.p, record_file, &r);
		if (kp_record_files(&c, name, rec.p ? rec.p : "", rec.n) != 0)
			kp_msg("Warning: no file record written for %s; "
			       "`kpkg check` can test only that its files "
			       "exist", name);
		kb_buf_free(&rec);
		/* The run-time needs, read from the files as the hook left
		 * them, beside the file record and replaced with it. */
		kp_needs_note(&c, name);
	}

	kp_triggers_run(&trig, root);
	/* The entry, its records and the shared indexes the triggers wrote,
	 * on disk before the lock goes: the next package's install starts
	 * from a committed one. */
	if (kp_db_settle(&c) != 0)
		kp_msg("Warning: a filesystem under %s reported a write error",
		       root);
	close(lock);

	kp_msg("Package '%s' installed successfully", name);
	free(dbfile);
	free(db);
	kb_buf_free(&dirs);
	kb_buf_free(&files);
	return 0;
}
