/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   libkbase — the pieces every KDOS program had written for itself
 *
 * Links nothing but libc. A program that writes its own copy of one of these
 * gets a `read_file` that means something different from everyone else's.
 * ---------------------------------
 */

#ifndef KBASE_H
#define KBASE_H

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

/* ────────────────────────────────────────────────────────────────────────
 * Allocation
 *
 * A library does not own the exit path. The application registers what has
 * to happen before the process dies — dropping the terminal, closing a log —
 * instead of kb_calloc knowing that it lives inside a program called
 * "kinstall" and that a `term_shutdown` exists to call.
 * ──────────────────────────────────────────────────────────────────────── */

typedef void (*kb_oom_fn)(void);

void kb_set_oom_handler(kb_oom_fn fn);

/* Prefixes kb_die/kb_warn and the OOM message. */
void kb_set_progname(const char *name);

/* Keeps this program's own static data in 4 KiB pages. Where transparent huge
 * pages are on for every program, the first byte written in an aligned 2 MiB
 * of .bss takes all of it, so a program with megabytes of static tables calls
 * this first in main(). It is not prctl(PR_SET_THP_DISABLE), which an exec'd
 * child inherits: a service would lose huge pages with its supervisor. */
void kb_small_pages(void);

void kb_die(const char *fmt, ...)
	__attribute__((noreturn, format(printf, 1, 2)));
void kb_warn(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

void *kb_calloc(size_t n, size_t sz);
/* Grow an allocation. Same OOM policy as kb_calloc — never returns NULL — so
 * a growth loop has no failure branch. The added tail is uninitialised. */
void *kb_realloc(void *p, size_t n);
char *kb_strdup(const char *s);

/* ────────────────────────────────────────────────────────────────────────
 * Strings
 * ──────────────────────────────────────────────────────────────────────── */

void kb_strlcpy(char *d, const char *s, size_t n);
int kb_str_ieq(const char *a, const char *b);
const char *kb_basename(const char *p);

/*
 * THE ONE NAME RULE: 1 to 63 characters of [A-Za-z0-9._-], the first a letter
 * or a digit. A box, a pack id and a service name are each a container name,
 * a file name and a socket or pid-file path component at once, so every
 * program that takes one checks it with this. A leading `-` is an option to
 * every program the name is handed to, a leading `.` is a hidden file or the
 * parent directory, and a leading `_` is refused by podman's container-name
 * rule: two private rules would let one program accept a name the next one
 * refuses after the first has written files under it.
 */
#define KB_NAME_MAX 63
int kb_name_ok(const char *s);

/* 1024-based, one decimal below 10. Returns one of eight rotating static
 * buffers, so several calls can appear in the same printf. */
const char *kb_human_size(unsigned long long bytes);

/*
 * DOES THIS ROW MATCH WHAT WAS TYPED, and how well. A subsequence — so `sm`
 * finds `System Monitor`, which no substring search can do — scored so that a
 * prefix beats an acronym, an acronym beats a run, and a run beats a scatter.
 *
 * HIGHER IS BETTER; ZERO IS NO MATCH. An empty needle matches everything with
 * the same small score, because a caller filtering as somebody types starts
 * with nothing typed.
 *
 * No program outside the self-test calls it; KRunner does the desktop's
 * searching. A caller that sorts on this must sort DESCENDING: a sort written
 * for a lower-is-better matcher ranks a correct list backwards.
 */
int kb_fuzzy(const char *hay, const char *needle);

/* ────────────────────────────────────────────────────────────────────────
 * Files
 * ──────────────────────────────────────────────────────────────────────── */

/* Reads at most cap-1 bytes and NUL-terminates. Returns the byte count, or
 * -1. Short reads are not retried: every caller is a /sys or /proc file, whose
 * length the kernel bounds. A file a PERSON edits wants kb_read_whole. */
int kb_read_file(const char *path, char *buf, size_t cap);

/* The whole file, NUL-terminated, on the heap; the caller frees it. `len` may
 * be NULL. Returns NULL if the file cannot be read. For anything whose length
 * is not bounded — a configuration file grows, and a fixed buffer stops seeing
 * the end of one without saying so. Past 128 MiB the read fails with EFBIG
 * rather than returning a prefix; a blob that size wants kb_read_all. */
char *kb_read_whole(const char *path, size_t *len);

/* First line, newline stripped. Returns its length, or -1. */
int kb_read_line_file(const char *path, char *buf, size_t cap);

/*
 * THE PATH A KDOS BOX PRESENTS, and it has to be one string because TWO
 * programs set it for two different sets of processes: kdos-boxinit exports it
 * for pid 1's children, and kdos-appbox puts it in front of the command it
 * execs — `podman exec` does NOT inherit pid 1's environment, so a PATH set
 * only by boxinit leaves every `podman exec` with podman's own default.
 *
 * `/usr/games` is the reason the list is written out rather than left to the
 * container: Debian puts aisleriot, supertux, wesnoth and the rest there, and
 * without it the shim dies on `env: 'sol': No such file or directory` for
 * every game in the catalogue.
 */
#define KB_BOX_PATH \
	"/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin:" \
	"/usr/games:/usr/local/games"

/*
 * THE COMMENT THAT OPENS EFI/kdos/<slot>/release, one printf format taking the
 * slot's name. The installer writes the first record and `kdos-bootctl
 * deploy` every later one, rewriting it only when its bytes differ: a header
 * worded apart in either writer makes the first deploy rewrite a record whose
 * data has not changed, on a FAT filesystem.
 */
#define KB_SLOT_RELEASE_HEAD \
	"# What slot %s holds. Written by the installer and by kdos-bootctl " \
	"deploy\n# from that root's /etc/kdos-release.\n"

int kb_write_file(const char *path, const char *data);
/* Replace a state file atomically: temp, fsync the file, rename, fsync the
 * directory. Use this wherever an empty file is a LOSS rather than a retry. */
int kb_write_file_atomic(const char *path, const char *data);
int kb_path_exists(const char *p);
int kb_have_prog(const char *name);

/* ────────────────────────────────────────────────────────────────────────
 * A growable byte buffer
 *
 * Everything KDOS generates — stylesheets, index.theme, launcher tables — is
 * built by appending in one linear pass and written once. This is that, and
 * nothing cleverer.
 * ──────────────────────────────────────────────────────────────────────── */

typedef struct {
	char *p;
	size_t n, cap;
} KbBuf;

void kb_buf_add(KbBuf *b, const void *s, size_t n);
void kb_buf_str(KbBuf *b, const char *s);
void kb_buf_printf(KbBuf *b, const char *fmt, ...)
	__attribute__((format(printf, 2, 3)));
void kb_buf_free(KbBuf *b);

/*
 * Append `s` to `b` as a JSON string, quotes included.
 *
 * Every KDOS `--json` output funnels through this. Package descriptions, file
 * paths and window titles all reach it, and every one of them can contain a
 * quote, a backslash or a control character — which is exactly how a program
 * emits output that looks like JSON and does not parse. Escapes the two
 * mandatory characters, the five shorthand controls, and anything else below
 * 0x20 as \u00xx; bytes >= 0x80 pass through, because the input is already
 * UTF-8 and JSON strings are Unicode.
 */
void kb_json_str(KbBuf *b, const char *s);

/* Whole-file read. malloc'd and NUL-terminated; *len excludes the NUL so the
 * buffer is usable as both a string and a blob. NULL on error. */
char *kb_read_all(const char *path, size_t *len);
/* Truncates the file in place and writes it: another hard link to the file,
 * and a reader that has it open, see it empty and then half-written. */
int kb_write_all(const char *path, const void *data, size_t len);
/* Replaces `path` whole: the bytes go to a dot-named temporary file beside
 * it, created 0644 and fsync'ed, which is renamed over the name. The name
 * gets a new inode, so another hard link and a reader that already opened
 * the old file keep the old bytes, and a reader that opens the name, or a
 * boot after a power cut, finds the old file or the new one, never part of
 * either. A failure leaves `path` as it was. The directory is not fsync'ed:
 * a caller whose rename must survive a power cut settles the filesystem
 * afterwards (kp_db_settle). 0 or -1. */
int kb_replace_all(const char *path, const void *data, size_t len);

int kb_is_dir(const char *p);
int kb_is_link(const char *p);
int kb_copy_file(const char *src, const char *dst);
int kb_rmtree(const char *path);

/* Names in a directory, sorted, without "." and "..". Returns a malloc'd,
 * NULL-terminated vector of malloc'd names; NULL if the directory cannot be
 * read. Sorted because the generated icon theme has to come out the same on
 * every filesystem, and readdir order is not a promise. */
char **kb_listdir(const char *path, int *count);
void kb_strv_free(char **v);

/* ────────────────────────────────────────────────────────────────────────
 * the freedesktop trash — one implementation, the spec's, because Dolphin's
 * Delete key and `kdos trash` at a prompt must mean the same thing.
 *
 * Every call returns -1 on failure with errno as the syscall left it, so a
 * caller can say EXDEV ("it is on another filesystem") rather than "failed".
 */
#define KB_TRASH_PATH 1024
#define KB_TRASH_NAME 256

typedef struct {
	char name[KB_TRASH_NAME];	/* the name inside files/           */
	char orig[KB_TRASH_PATH];	/* where it came from, unescaped    */
	char when[32];			/* the record's DeletionDate        */
	int isdir;
	unsigned long long bytes;
} KbTrashItem;

int kb_trash_dirs(char *files, size_t fn, char *info, size_t in);
/* EEXIST when no unique name is free for this basename: the alternative is
 * renaming over an already-trashed file and its record. */
int kb_trash_put(const char *path);
int kb_trash_list(KbTrashItem **out);	/* count; caller free()s *out       */
int kb_trash_restore(const char *name, char *to, size_t tn);
int kb_trash_remove(const char *name);
int kb_trash_empty(void);		/* items removed, or -1             */

const char *kb_runtime_dir(void);	/* $XDG_RUNTIME_DIR, or /tmp       */
const char *kb_home_dir(void);		/* $HOME, or /root                 */

/* a + "/" + b, malloc'd, with exactly one slash at the join: none is added
 * after an `a` that ends in one, and the leading slashes of `b` are dropped,
 * so ("/", "usr/share/man") is "/usr/share/man". An empty `a` gives "/" + b.
 * A doubled slash names the same file but not the same string, and a tool
 * that compares a base directory with its files' paths by prefix (makewhatis
 * -d) refuses every file under "//usr/share/man". */
char *kb_path_join(const char *a, const char *b);
int kb_mkdir_p(const char *path);

/* flock() wrapper. Returns the held fd, or -1. Close to release. */
int kb_lock_file(const char *path, int nonblock);

/*
 * A PATH UNDER THE STATE DIRECTORY, and the one place either spelling of it
 * appears. `$XDG_STATE_HOME` when the session set one, `~/.local/state`
 * otherwise; `rel` is the part below it, without a leading slash.
 *
 * Rebuilt on every call rather than cached, because a program that re-execs
 * after `$HOME` changed under it would otherwise keep writing where nobody is
 * reading. Returns 0 when there is no home to put it in — which a caller must
 * treat as "no state", never as a relative path it can use anyway.
 */
int kb_state_path(const char *rel, char *out, size_t n);

/*
 * THE FIRST NAME IN $XDG_CURRENT_DESKTOP, which is the prefix a desktop's own
 * `<desktop>-mimeapps.list` is spelled with — lowercased, because the variable
 * is `KDE` and the file the spec asks for is `kde-mimeapps.list`.
 *
 * Returns 0 when the variable is unset or empty, and the caller then searches
 * only the plain lists: a machine with no desktop declared has no per-desktop
 * choices to honour, and inventing a prefix would look for a file nobody wrote.
 */
int kb_desktop_prefix(char *out, size_t n);

/*
 * WHICH TERMINAL A `Terminal=true` ENTRY IS RUN IN: `konsole`, in the Plasma
 * session. Named here rather than at each call site so the answer cannot
 * differ between two of them.
 *
 * NULL WHERE THERE IS NO SESSION, which is a bare virtual terminal, a serial
 * console or an ssh login. There is no emulator to open and nothing to open it
 * in, so the caller runs the program where it already is — which on every one
 * of those is a terminal. A caller that cannot is a caller with nowhere to
 * draw, and it must say so rather than name a window nobody gets.
 */
const char *kb_terminal(void);

/* ────────────────────────────────────────────────────────────────────────
 * Processes
 *
 * There is no system() and no popen() here, and no KDOS program is allowed
 * one. App names, package names, device paths and file arguments all reach
 * this code from .desktop files, /sys and argv; a shell in the middle turns
 * every one of them into an injection point. Everything execs through an
 * argv that was built element by element.
 * ──────────────────────────────────────────────────────────────────────── */

#define KB_MAX_ARGV 256

typedef struct {
	const char *v[KB_MAX_ARGV];
	int n;
} KbArgv;

void kb_argv_add(KbArgv *a, const char *s);
void kb_argv_addf(KbArgv *a, const char *fmt, ...)
	__attribute__((format(printf, 2, 3)));
void kb_argv_end(KbArgv *a);

/* When 0, a child's stderr goes to /dev/null. */
extern int kb_proc_verbose;

int kb_run(const KbArgv *a);		/* exec, wait, return exit status   */
/* Same, but `in` (n bytes) is written to the child's stdin, which then sees
 * EOF. A password belongs here and never in argv: /proc/<pid>/cmdline is
 * world-readable for the life of the process. SIGPIPE is blocked around the
 * write, so a child that exits early cannot kill the caller. */
int kb_run_feed(const KbArgv *a, const char *in, size_t n);
/* Same as kb_run_feed, except the child keeps the caller's stdout and stderr.
 * That is the difference between feeding a CHECKER and feeding a PAGER: the
 * kb_run_feed sends the child's output to /dev/null, which is right for a
 * child fed for what it does rather than what it prints, and would make
 * `kdos help --pager` render the help text into nothing. Same reason kb_run_tty exists beside kb_run. */
int kb_run_feed_tty(const KbArgv *a, const char *in, size_t n);
/* Fed on stdin, with the child's stdout AND stderr written to `path`
 * (created or truncated): a build log, which needs the progress on stdout and
 * the verdict on stderr in one file and in the order they were printed.
 * -1 when the file cannot be created, else the child's exit status. */
int kb_run_feed_to_file(const KbArgv *a, const char *in, size_t n,
			const char *path);
/* Fed on stdin AND captured from stdout — a FILTER, which neither of the other
 * two serve. THE INPUT MUST FIT IN ONE PIPE BUFFER: nothing reads the output
 * until the whole input is written, so a child that fills its output pipe
 * before draining its input deadlocks. Feeding a word and reading a picture of
 * it is the case this is for. */
int kb_run_feed_capture(const KbArgv *a, const char *in, size_t n, char *buf,
			size_t cap);
/* Fed on stdin, with `nenv` `NAME=VALUE` strings ADDED to the child's
 * environment, and the child's stderr captured into `err`. A mount helper is
 * the case: `mount.cifs` takes a password from the descriptor `$PASSWD_FD`
 * names, so the secret reaches it on stdin and never through argv, where
 * /proc/<pid>/cmdline would publish it; and its refusal is on stderr, so a
 * caller that dropped it could report a status and no reason. THE INPUT MUST
 * FIT IN ONE PIPE BUFFER, for kb_run_feed_capture's reason. */
int kb_run_feed_env(const KbArgv *a, const char *const *env, int nenv,
		    const char *in, size_t n, char *err, size_t cap);
/* Same, but the child INHERITS stdin/stdout/stderr. A package build writes
 * straight to the build log, unbuffered and interleaved, and that is what the
 * per-port logs are. */
int kb_run_tty(const KbArgv *a);
/* Same, but copy up to n-1 bytes of stdout into buf, NUL terminated with any
 * trailing newline stripped. */
int kb_run_capture(const KbArgv *a, char *buf, size_t n);

/*
 * A DESKTOP NOTIFICATION, over `gdbus`.
 *
 * Best effort and detached: a program that emitted OSC 9 has finished, and a
 * terminal that blocked raising a toast about it would be a terminal that
 * stopped drawing to say something had stopped. Nothing here links a bus
 * library — `gdbus` is on every image for the portal — and a machine without
 * it silently raises nothing, which is what a machine with no notification
 * daemon should do. gdbus's output and its errors both go to /dev/null, so a
 * refused toast prints nothing on the caller's terminal.
 *
 * The sender is always kdos.notifyrc's Name, "KDOS Tools", with the hint
 * x-kde-appname=kdos, and `app` is ignored: Plasma heads the toast and files
 * its history under the sender, so another name would split one application
 * into two history groups.
 */
void kb_notify(const char *app, const char *summary, const char *body);
/* Same, unbounded: stdout is appended to a growing buffer, NUL terminated,
 * with the trailing newline left alone. Use this whenever the output has no
 * natural ceiling — a `tar -tf` listing does not. */
int kb_run_capture_buf(const KbArgv *a, KbBuf *out);
/* Same, but stdout is written to `path` (created 0644, truncated). The `>` a
 * shell would provide, without the shell. */
int kb_run_to_file(const KbArgv *a, const char *path);
/* Double-forked fire and forget: the caller can never block on the child or
 * collect a zombie. gdbus's default reply timeout is 25 seconds and a
 * notification must never be able to gate an app launch behind that. */
void kb_run_detach(const KbArgv *a);
/*
 * Put a child's signals back to what a process starts with: an empty mask and
 * no inherited SIG_IGN.
 *
 * CALL IT BETWEEN FORK AND EXEC WHEREVER THE PARENT MAY BE IGNORING A SIGNAL,
 * which every program with a display backend does: libktui's tty backend sets
 * SIGPIPE to SIG_IGN so that a peer declining its clipboard cannot kill it. An ignored disposition survives execve, so without this a
 * shell launched from such a program never ends a pipeline and `yes | head`
 * runs until something else stops it. A program that ignores nothing loses
 * nothing by calling it either.
 */
void kb_child_reset_signals(void);

/* Membership of a group in /etc/group, counting the group's own gid as well as
 * its member list. Answer it here and nowhere else: two copies of a security
 * decision eventually disagree, invisibly. */
int kb_user_in_group(const char *user, gid_t primary, const char *group);

/*
 * MAY A ROOT DAEMON OBEY `uid` — is it root, or a member of `group`?
 *
 * The authorisation boundary every root daemon here is built on. Each reads
 * the peer's uid from SO_PEERCRED, which the peer cannot forge, and asks this
 * before acting as root on that peer's behalf; a daemon that needs a wider or
 * narrower rule says so beside its own call, never by keeping a second copy of
 * this one.
 *
 * A uid with no passwd entry is refused — refusal is the safe direction for a
 * caller about to act as root.
 */
int kb_uid_allowed(uid_t uid, const char *group);

/*
 * THE HUMAN ACCOUNTS ON THIS MACHINE, in /etc/passwd order.
 *
 * uid >= 1000 and a shell that is not a refusal — the two tests every login
 * screen makes, and why `nobody` and the service accounts are not offered.
 * One answer, because two would disagree and the disagreement would be
 * invisible: a greeter offering an account the user manager does not list
 * looks like a bug in whichever one was opened second.
 *
 * `gecos` is the FIRST field of the GECOS record only. The rest of it is an
 * office number and a phone extension, and neither belongs on a login screen.
 */
typedef struct {
	char name[64];
	char gecos[64];
	char home[128];
	char shell[64];
	uid_t uid;
	gid_t gid;
} KbUser;

int kb_users(KbUser *out, int max);

/* ────────────────────────────────────────────────────────────────────────
 * Time
 * ──────────────────────────────────────────────────────────────────────── */

double kb_now_s(void);

/* ────────────────────────────────────────────────────────────────────────
 * SHA-256 (FIPS 180-4)
 *
 * For `sha256 =` in a recipe: kpkg has to check an archive before extracting
 * it, and kpkg links libkbase and nothing else.
 *
 * A hash, not a signature — it proves the bytes are the bytes the recipe
 * named, and nothing about who named them.
 * ──────────────────────────────────────────────────────────────────────── */

typedef struct {
	uint32_t h[8];
	uint64_t len;
	uint8_t buf[64];
	size_t n;
} KbSha256;

void kb_sha256_init(KbSha256 *s);
void kb_sha256_update(KbSha256 *s, const void *data, size_t n);
void kb_sha256_final(KbSha256 *s, char out[65]);	/* lowercase hex */

/* Streamed, so a 552 MB tarball costs one 64 K buffer. -1 on read error. */
int kb_sha256_file(const char *path, char out[65]);

/*
 * MD5 — a FILE NAME, never a security claim.
 *
 * The thumbnail standard names its cache files by the MD5 of the source URI,
 * and every other program on the machine that writes one does the same. A
 * stronger hash here would produce a cache nothing else could read and would
 * read nothing else's, in exchange for a property nothing here relies on:
 * `kb_sha256_*` is what authenticates.
 */
typedef struct {
	uint32_t h[4];
	uint64_t len;
	uint8_t buf[64];
	size_t n;
} KbMd5;

void kb_md5_init(KbMd5 *s);
void kb_md5_update(KbMd5 *s, const void *data, size_t n);
void kb_md5_final(KbMd5 *s, char out[33]);	/* lowercase hex */
void kb_md5_str(const char *s, char out[33]);

/*
 * A path as a `file://` URI. THE ESCAPE SET IS NOT A CHOICE: the thumbnail
 * cache is named by the MD5 of this string and the cache is SHARED, so a
 * character escaped differently is a thumbnail nothing else can find. The set
 * is glib's `G_URI_RESERVED_CHARS_ALLOWED_IN_PATH` plus the unreserved ones,
 * in uppercase hex, which is what `g_filename_to_uri()` writes.
 */
void kb_uri_file(const char *path, char *out, size_t n);

/*
 * THE OTHER DIRECTION: a `file://` URI back to a path, percent-decoded.
 *
 * A STRING THAT IS NOT A URI IS COPIED THROUGH. One surface hands a program a
 * path and another hands it a URI — a file dialog returns one, a command
 * line carries the other — and a caller that had to know which it was given is a
 * caller that will one day be given the other.
 *
 * A HOST IS REFUSED, NOT DROPPED. `file://otherbox/etc/passwd` names a file on
 * another machine; ignoring the host would silently open THIS machine's copy,
 * which is a different file and not a failure anybody would see. Only an empty
 * host and `localhost` are here.
 *
 * Returns 0 when the URI names another host, decodes to something that is not
 * an absolute path, or does not fit.
 */
int kb_uri_path(const char *uri, char *out, size_t n);

/* ────────────────────────────────────────────────────────────────────────
 * Console keymaps
 *
 * THE ONE TABLE FROM AN XKB LAYOUT TO THE kbd MAP of the text consoles and
 * the initramfs's LUKS prompt. The installer and kdos-settingsd both write
 * /etc/keymap and EFI/kdos/keymap from it, so the map a layout gets cannot
 * depend on which of them wrote it. kb_keymaps.c is generated by
 * genkeymaps.py from a built tree's kbd and xkeyboard-config, measured key
 * by key; never edit it by hand.
 * ──────────────────────────────────────────────────────────────────────── */

typedef struct {
	const char *layout, *variant; /* as evdev.lst names them; "" = none */
	const char *vt;		      /* the kbd map, by the name loadkeys takes */
	/* 0: the layout types a script the console does not start in
	 * (Cyrillic, Greek, Devanagari ...), so a passphrase typed on it
	 * cannot be judged and is never taken as typeable at the prompt. */
	int latin;
	/* The printable ASCII characters `vt` types on another key than the
	 * layout, or that the layout has no key for (a dead key's ^ ` ~). */
	const char *differ;
	/* The non-ASCII characters, UTF-8, `vt` types on the layout's own
	 * key: the umlauts a passphrase may hold and still be typed. */
	const char *same;
} KbKeymap;

/* The row of one layout and variant (NULL or "" for none), each a single
 * name, not a comma list; NULL for a pair evdev.lst does not hold. */
const KbKeymap *kb_keymap_for(const char *layout, const char *variant);

/*
 * HOW MANY CHARACTERS OF `s` THE BOOT PROMPT MAY TYPE DIFFERENTLY from the
 * layout `m` is the row of; 0 means a passphrase typed on that layout is
 * typed the same at the prompt on `m->vt`. Every character counts when `m`
 * is NULL or not Latin, as does a control character or a byte that does not
 * start a UTF-8 character. `out` gets each printable one once (UTF-8,
 * NUL-terminated, whole characters only), for a message to name them; it
 * may be NULL when `n` is 0.
 */
int kb_keymap_misses(const KbKeymap *m, const char *s, char *out, size_t n);

/* ────────────────────────────────────────────────────────────────────────
 * Landlock — unprivileged self-sandboxing. Three syscalls, no library.
 *
 * Deny by default: a ruleset starts with NOTHING reachable, and each
 * kb_landlock_allow() opens one subtree back up. Enforcement is one-way and
 * inherited by every child — there is no unsandbox.
 *
 * Usage is fixed: new() -> allow()* -> enforce() -> exec(). Everything after
 * enforce() runs inside.
 * ──────────────────────────────────────────────────────────────────────── */

typedef struct {
	int fd;			/* ruleset fd, -1 once enforced            */
	int abi;		/* what the RUNNING kernel supports        */
	int net_handled;	/* TCP is being policed at all             */
	int scope_handled;	/* abstract sockets and signals scoped     */
} KbLandlock;

/* ABI version the kernel reports, or -errno. -ENOSYS: no Landlock in this
 * kernel. -EOPNOTSUPP: compiled in but not enabled in CONFIG_LSM or lsm=,
 * which is the quiet failure worth naming — everything degrades to no
 * sandbox and nothing says so. */
int kb_landlock_abi(void);

/* Build a ruleset covering everything this ABI can police. net_off also
 * denies TCP bind and connect (needs ABI >= 4); ipc_off additionally scopes
 * the abstract AF_UNIX namespace and same-uid signals to the sandbox (needs
 * ABI >= 6). Either is silently not applied below its ABI, so a caller that
 * must not run without one tests kb_landlock_abi() first and refuses; the
 * struct's net_handled and scope_handled say which were actually claimed.
 * kb_landlock_new is the ipc_off = 0 case. */
int kb_landlock_new_scoped(KbLandlock *ll, int net_off, int ipc_off);
int kb_landlock_new(KbLandlock *ll, int net_off);

/* Allow one subtree, read-only or read-write. A missing path is -ENOENT and
 * is the caller's to decide about. */
int kb_landlock_allow(KbLandlock *ll, const char *path, int write);
int kb_landlock_allow_tcp(KbLandlock *ll, uint16_t port, int connect);

/* Sets PR_SET_NO_NEW_PRIVS then restricts. Irreversible, and it closes the
 * ruleset fd. A caller that builds a ruleset and then does not enforce it owns
 * that fd and must close() it, or the descriptor leaks into every child. */
int kb_landlock_enforce(KbLandlock *ll);

#endif /* KBASE_H */
