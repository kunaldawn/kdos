/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-portup — --revert: a failed bump back to a released recipe
 *
 * The recipe comes back through git, never through this tool's own edits:
 * pu_rewrite_version puts back a version line, and a bump changes more than
 * that — hashes, patches, flags, a vendor bundle. Only the directory as the
 * ref holds it rebuilds under the hash that ref's packages were built from.
 * ---------------------------------
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "kbase.h"
#include "kpkg.h"
#include "portup.h"

/* The header a holds file opens with, the line format of every line after. */
#define HOLDS_HEADER "# <port> <version> <reason>\n"

static void git_argv(KbArgv *a, const char *repo_root)
{
	kb_argv_add(a, "git");
	kb_argv_add(a, "-C");
	kb_argv_add(a, repo_root);
}

static int git_quiet(const char *repo_root, const char *const *args)
{
	KbArgv a = {0};
	git_argv(&a, repo_root);
	for (; *args; args++)
		kb_argv_add(&a, *args);
	kb_argv_end(&a);
	return kb_run(&a);
}

/* The directory on disk is `ref`'s, file for file and byte for byte. Asked
 * against an index read from `ref` alone, in a scratch file: the
 * repository's own index still lists what the bump added and lacks what it
 * removed, so a diff through it would call a restored file untracked and a
 * removed one deleted. Nothing else of the repository is written. */
static int same_as_ref(const char *repo_root, const char *ref, const char *rel)
{
	char dir[] = "/tmp/portup-revert.XXXXXX";
	if (!mkdtemp(dir))
		return 0;
	char *idx = kb_path_join(dir, "index");
	const char *was = getenv("GIT_INDEX_FILE");
	char *saved = was ? kb_strdup(was) : NULL;
	setenv("GIT_INDEX_FILE", idx, 1);

	const char *read[] = { "read-tree", ref, NULL };
	const char *fresh[] = { "update-index", "-q", "--refresh", NULL };
	const char *diff[] = { "diff", "--quiet", "--", rel, NULL };
	int same = git_quiet(repo_root, read) == 0;
	if (same) {
		git_quiet(repo_root, fresh);
		same = git_quiet(repo_root, diff) == 0;
	}
	if (same) {
		KbArgv u = {0};
		git_argv(&u, repo_root);
		kb_argv_add(&u, "ls-files");
		kb_argv_add(&u, "--others");
		kb_argv_add(&u, "--exclude-standard");
		kb_argv_add(&u, "--");
		kb_argv_add(&u, rel);
		kb_argv_end(&u);
		KbBuf extra = {0};
		same = kb_run_capture_buf(&u, &extra) == 0 &&
		       !(extra.n && extra.p[0]);
		kb_buf_free(&extra);
	}

	if (saved)
		setenv("GIT_INDEX_FILE", saved, 1);
	else
		unsetenv("GIT_INDEX_FILE");
	free(saved);
	unlink(idx);
	free(idx);
	rmdir(dir);
	return same;
}

/* `<name> <version> <reason>` into the holds file, in place of any line that
 * already names the port: a port reverted twice is held once, at the version
 * it now builds. The file is created with its header when missing. */
static int record_hold(const char *path, const char *name, const char *version,
		       const char *reason)
{
	char *old = kb_read_all(path, NULL);
	KbBuf b = {0};
	if (!old)
		kb_buf_str(&b, HOLDS_HEADER);
	size_t nl = strlen(name);
	int replaced = 0;
	for (char *line = old, *next; line && *line; line = next) {
		next = strchr(line, '\n');
		size_t len = next ? (size_t)(next - line) : strlen(line);
		if (next)
			next++;
		if (len > nl && !strncmp(line, name, nl) &&
		    (line[nl] == ' ' || line[nl] == '\t')) {
			if (!replaced)
				kb_buf_printf(&b, "%s %s %s\n", name, version,
					      reason);
			replaced = 1;
			continue;
		}
		kb_buf_add(&b, line, len);
		kb_buf_str(&b, "\n");
	}
	if (!replaced)
		kb_buf_printf(&b, "%s %s %s\n", name, version, reason);
	int rc = pu_write_atomic(path, b.p, b.n);
	kb_buf_free(&b);
	free(old);
	return rc;
}

int pu_revert(const char *repo_root, const char *portdir, const char *name,
	      const char *ref, const char *holds, const char *reason,
	      char *version)
{
	version[0] = 0;
	size_t rl = strlen(repo_root);
	if (strncmp(portdir, repo_root, rl) || portdir[rl] != '/') {
		kb_warn("%s: %s is outside the tree at %s", name, portdir,
			repo_root);
		return -1;
	}
	const char *rel = portdir + rl + 1;

	/* The ref names a commit, or "holds no recipe" below would be said of
	 * a ref that is not there at all. A leading '-' would reach read-tree
	 * as an option. */
	KbArgv v = {0};
	git_argv(&v, repo_root);
	kb_argv_add(&v, "rev-parse");
	kb_argv_add(&v, "--verify");
	kb_argv_add(&v, "--quiet");
	kb_argv_addf(&v, "%s^{commit}", ref);
	kb_argv_end(&v);
	KbBuf sha = {0};
	int known = ref[0] != '-' && kb_run_capture_buf(&v, &sha) == 0 && sha.n;
	kb_buf_free(&sha);
	if (!known) {
		kb_warn("%s: %s names no commit in %s", name, ref, repo_root);
		return -1;
	}

	KbArgv a = {0};
	git_argv(&a, repo_root);
	kb_argv_add(&a, "cat-file");
	kb_argv_add(&a, "-e");
	kb_argv_addf(&a, "%s:%s/kpkgbuild", ref, rel);
	kb_argv_end(&a);
	if (kb_run(&a) != 0) {
		kb_warn("%s: %s holds no recipe at %s; a port that is new since "
			"then is removed, not reverted", name, ref, rel);
		return -1;
	}

	/* A file git neither tracks nor ignores, and the ref does not hold,
	 * would survive the restore and be hashed into the recipe as if the
	 * ref had it. Refused before anything changes; whose file it is is the
	 * maintainer's call. One the ref holds is overwritten by the restore,
	 * as after an earlier revert of a port whose bump removed it. */
	KbArgv u = {0};
	git_argv(&u, repo_root);
	kb_argv_add(&u, "ls-files");
	kb_argv_add(&u, "--others");
	kb_argv_add(&u, "--exclude-standard");
	kb_argv_add(&u, "--");
	kb_argv_add(&u, rel);
	kb_argv_end(&u);
	KbBuf left = {0};
	if (kb_run_capture_buf(&u, &left) != 0) {
		kb_buf_free(&left);
		kb_warn("%s: git could not list %s", name, rel);
		return -1;
	}
	KbBuf stray = {0};
	for (char *f = left.p, *nl; f && *f; f = nl) {
		nl = strchr(f, '\n');
		if (nl)
			*nl++ = 0;
		KbArgv e = {0};
		git_argv(&e, repo_root);
		kb_argv_add(&e, "cat-file");
		kb_argv_add(&e, "-e");
		kb_argv_addf(&e, "%s:%s", ref, f);
		kb_argv_end(&e);
		if (kb_run(&e) != 0)
			kb_buf_printf(&stray, "%s\n", f);
	}
	kb_buf_free(&left);
	if (stray.n) {
		kb_warn("%s: %s holds files git does not track and %s does not "
			"hold; move or add them first:\n%s", name, rel, ref,
			stray.p);
		kb_buf_free(&stray);
		return -1;
	}

	/* No overlay: a file the bump added and the ref does not have goes,
	 * which is what makes the directory the ref's byte for byte. The index
	 * is not touched; committing the revert stays the maintainer's. */
	KbArgv r = {0};
	git_argv(&r, repo_root);
	kb_argv_add(&r, "restore");
	kb_argv_addf(&r, "--source=%s", ref);
	kb_argv_add(&r, "--worktree");
	kb_argv_add(&r, "--");
	kb_argv_add(&r, rel);
	kb_argv_end(&r);
	if (kb_run_tty(&r) != 0) {
		kb_warn("%s: git could not restore %s from %s", name, rel, ref);
		return -1;
	}

	if (!same_as_ref(repo_root, ref, rel)) {
		kb_warn("%s: %s still differs from %s after the restore", name,
			rel, ref);
		return -1;
	}

	/* `version =` is declarative and precedes every helper, so the line as
	 * written is the version. */
	kp_recipe_key(portdir, "version", version, PU_MAX_VER);
	if (!version[0]) {
		kb_warn("%s: the restored recipe names no version", name);
		return -1;
	}

	char *hp = kb_path_join(repo_root, holds);
	int rc = record_hold(hp, name, version, reason);
	if (rc != 0)
		kb_warn("%s: reverted, but %s could not be written; add \"%s %s "
			"%s\" to it by hand", name, hp, name, version, reason);
	free(hp);
	return rc;
}
