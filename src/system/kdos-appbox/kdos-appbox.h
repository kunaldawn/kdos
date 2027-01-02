/*
 * ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   KD's Homebrew Linux Distro
 * ---------------------------------
 *
 * kdos-appbox — alien app runtime and box manager.
 */

#ifndef KDOS_APPBOX_H
#define KDOS_APPBOX_H

#include <stdarg.h>
#include <stddef.h>
#include <sys/types.h>

#include "kbase.h"

/* g_box's "nothing chosen yet" value: a launch resolves the real box from the
 * app's pack, and one that cannot is refused by name rather than composed. */
#define DEFAULT_BOX   "kdos-apps"
#define APP_TABLE     "/usr/share/kdos/alien-apps"
/* The security-context-v1 engine, a dependency of this port. $KDOS_BOXSOCK
 * names another one, which is how the selftest drives the launch path without
 * a compositor; it can only ever run as the user who set it. */
#define KDOS_BOXSOCK  "/usr/bin/kdos-boxsock"

#define MAX_LINE   4096

/* ---------------------------------------------------------------- util.c */

void tracef(const char *fmt, ...);
void notify(const char *summary, const char *body);
/* A launch's own notice. notice_start puts it up without waiting for the
 * notification server; notice_end takes it down. Until then notify() writes
 * over it, so what went wrong stands where "Starting" stood. */
void notice_start(const char *summary, const char *body, const char *icon);
void notice_end(void);
/* A usage error: the message on stderr and exit 2, the status every KDOS
 * program gives a command line it cannot take (kb_die's 1 is the status of a
 * command that ran and failed). */
void usage_die(const char *fmt, ...)
	__attribute__((noreturn, format(printf, 1, 2)));
unsigned long long proc_start_time(long pid);

/* Where writes to `path` land, asked of its nearest existing directory. A
 * live session's $HOME is an overlay whose upper is RAM, and a box made there
 * keeps its writes only as long as the session. */
#define FS_OVERLAY_MAGIC 0x794c7630UL
#define FS_TMPFS_MAGIC   0x01021994UL
int  fs_in_memory(const char *path);	/* overlayfs or tmpfs */
int  fs_is_overlay(const char *path);
unsigned long long fs_free_bytes(const char *path);
void podman_storage_dir(char *out, size_t n);
/* Run with stderr captured; on a failure `why` is its last line that says
 * something (podman's `Error: ` dropped), else the exit status. Returns the
 * child's status. */
int  run_last_line(const KbArgv *a, char *why, size_t n);

/* ----------------------------------------------------------------- box.c */

/*
 * A box's sandbox profile. Every field that changes a launch maps 1:1 onto a
 * container-engine flag, which is the whole point: KDOS does not invent
 * confinement it cannot enforce. The two that change nothing are marked below,
 * and profile_print() prints each of them as unenforced rather than letting it
 * read as a switch.
 * The defaults are what an unprofiled `distrobox create` already does, so an
 * existing box behaves identically whether or not it has a profile file.
 */
/* persistence — what happens to what a box writes. An app box is `frozen`
 * and a dev box is `persistent`; those three keys are the whole difference
 * between the two lanes. */
typedef enum {
	PERSIST_PERSISTENT = 0,	/* the upper is on disk and is yours        */
	PERSIST_EPHEMERAL,	/* the upper is tmpfs — gone next login     */
	PERSIST_FROZEN,		/* writes are discarded; an app box         */
} Persistence;

typedef struct {
	char name[64];
	char image[256];
	/* pack:<id> | image:<ref> | box:<name>; empty until the first launch
	 * composes the box and records what it is made of */
	char base[256];
	char accent[16];	/* a libkcolor scheme name; "" = the neutral box scheme */
	/* What a person calls the box, one line, "" for its name. Shown and
	 * never acted on: nothing is named after it. */
	char title[96];
	/* What the box may reach past the sandbox: KWin globals and bus names,
	 * by the names in box.c's grant table. */
	char grant[128];
	Persistence persist;
	int  netns;      /* 1 = private network namespace (--unshare-netns)  */
	int  netnone;    /* 1 = no network at all         (--network none)   */
	int  ipc;        /* 1 = private IPC namespace     (--unshare-ipc)    */
	int  devsys;     /* 1 = private /dev and /sys     (--unshare-devsys) */
	/* 1 = private PID namespace, 0 = the host's, -1 = the lane's own
	 * default; profile_private_pids() resolves it. */
	int  process;
	int  privhome;   /* 1 = private $HOME, not the user's                */
	int  init;       /* 1 = run an init inside the container (--init)    */
	/* What the box's private runtime directory holds. A box whose
	 * /run/user/<uid> is that directory reaches no socket it was not given,
	 * so `wayland = no` (no tagged socket) and `audio = no` (no PipeWire or
	 * PulseAudio socket) are enforced there; a box created over the
	 * session's runtime directory shares every socket in it whatever these
	 * say, and profile_print() reports that. */
	int  wayland;
	int  audio;
	int  gpu;
	/* `yes` (the default) or `no`: whether the box is handed the
	 * session's X11 display and its cookie. profile_x11() reads it; see
	 * the comment there for what each costs. */
	char x11[8];
	/* Recorded and printed, never acted on: `kdos-appbox genlaunchers`
	 * writes launchers for every installed pack and every store box at
	 * once, and `kdos-box export` is the per-application route. */
	int  autoexport;
	int  pids;       /* --pids-limit, 0 for unlimited                    */
	int  autostop_s; /* idle seconds before `kdos-box gc` stops it, 0 off*/
	/*
	 * `display` is carried and not interpreted: it means nothing to a
	 * container flag. It is held here so that a rewrite of this file keeps
	 * it — a profile writer that knows only its own keys silently deletes
	 * everybody else's.
	 *
	 * `render` IS WHO DRAWS. `auto` (the default) means the machine
	 * decides, `gpu` asks for the card and `software` refuses it; see
	 * profile_render_gpu(), which is the resolved form and the only one
	 * worth acting on here. The software answer sets
	 * LIBGL_ALWAYS_SOFTWARE=1 in the launch environment; the hardware one
	 * sets nothing at all, because Mesa asks the machine the same question
	 * by itself.
	 */
	char display[16];
	char render[16];
	char memory[32]; /* --memory                                          */
	char cpus[16];   /* --cpus                                            */
	/* What `profile_print` reports it could NOT enforce. A setting that
	 * silently does nothing is worse than an absent one, so an unknown key
	 * is kept here and named rather than dropped, and so is a value its
	 * key does not take, as `key=value`, the field left as it was. */
	char unknown[8][64];
	int  nunknown;
	char badvalue[8][96];
	int  nbad;
} Profile;

void  profile_defaults(Profile *p, const char *box);
int   profile_load(Profile *p, const char *box);
int   profile_save(const Profile *p);
/* 0 when set, -1 for no key=value or an unknown key, -2 for a value the key
 * does not take (recorded in badvalue[], the field unchanged). */
int   profile_set(Profile *p, const char *kv);
/* The values <key> takes, as a phrase ("host, private or none"); NULL for a
 * key whose value is free text. */
const char *profile_value_rule(const char *key);
void  profile_print(const Profile *p);
/* The same report as one JSON object on stdout (`kdos-box profile --json`). */
void  profile_print_json(const Profile *p);
/* An accent as a person reads it: `none` for no accent, whose stored token is
 * `session`. */
const char *accent_shown(const char *accent);
/* 1 for no accent or a libkcolor accent name; 0 for a name the title-bar rule
 * cannot colour, which falls back to the neutral scheme. */
int   accent_known(const char *accent);
const char *persist_name(Persistence p);
char *profile_path(const char *box);
char *profile_home(const char *box);

/* A DRM render node this user can open, and its path when `out` is not NULL.
 * The question both a `render` decision and a `gpu` grant come down to, and
 * the reason it is an open() and not a stat() is in box.c. */
int  box_render_node(char *out, size_t n);
/* The `render` key resolved against this machine: 1 when the box's graphics
 * are the card's, 0 when they are the CPU's. */
int  profile_render_gpu(const Profile *p);

/*
 * WHAT MADE THE BOX, which decides what it can be given. A pack box is
 * `podman create --rootfs` over kdos-packd's overlay; a store box is the same
 * create over an image this machine built (`base=image:kdos/<id>`); both see
 * their own runtime directory as /run/user/<uid>. A box `distrobox create`
 * made from somebody else's image shares the session's.
 */
enum { BOX_LANE_PACK, BOX_LANE_STORE, BOX_LANE_DISTROBOX };
int  box_lane(const Profile *p);
/* The `processes` key resolved: 1 when the box has a PID namespace of its
 * own. A profile that does not say takes its lane's default: private for a
 * pack box and a store box, the host's for a development box. */
int  profile_private_pids(const Profile *p);

/*
 * A BOXED TRAY ICON'S BUS NAME IS ITS PID. Chromium's tray, and so every
 * Electron application's, registers its icon as
 * `org.freedesktop.StatusNotifierItem-<pid>-<n>`, <n> counting the
 * process's icons from 1, and registers none when the bus refuses that
 * name; KDE's KStatusNotifierItem asks for the same name spelled
 * `org.kde.`. The bus proxy owns only names it was given in full, with no
 * pattern for a number. So a box with a PID namespace of its own starts each
 * application at one of its BOX_TRAY_PIDS tray pids, box_tray_pid(box, 0)
 * to box_tray_pid(box, BOX_TRAY_PIDS - 1), and its proxy may own both
 * spellings for each of them and the first BOX_TRAY_ITEMS icons.
 *
 * THE PIDS ARE BOX_TRAY_STRIDE APART. An application's threads and children
 * take the pids the namespace hands out next, which a pid chosen with set_tid
 * does not move, so pids spaced across the range stay free for the next
 * launch where a block of neighbours would fill. The first is 1024 plus a
 * hash of the box's name modulo the stride, so two boxes running at once ask
 * for different names unless their names hash alike (one chance in 7936 for
 * two boxes), and the last stays under 32768, the smallest pid_max a kernel
 * has, so every pid exists in every namespace.
 */
#define BOX_TRAY_PIDS   4
#define BOX_TRAY_ITEMS  4
#define BOX_TRAY_STRIDE 7936
long box_tray_pid(const char *box, int i);

/* Whether `grant` names `name`, by the separators KWin's grant check splits
 * on: spaces, commas and tabs. */
int  profile_granted(const Profile *p, const char *name);
/* The `x11` key resolved: 1 when the box is handed the session's display. */
int  profile_x11(const Profile *p);
/* A box name is libkbase's one name rule, kb_name_ok: a container name, a
 * profile file name, a socket path component and a KWin app id at once.
 * BOX_NAME_RULE is that rule as a person reads it, the one wording every
 * refusal of a name prints. */
#define box_name_ok kb_name_ok
#define BOX_NAME_RULE "a box name is 1 to 63 of the characters A-Z a-z 0-9 . _ -, " \
		      "starting with a letter or a digit"

/*
 * A PROFILE `kdos-box remove` KEPT ON PURPOSE carries BOX_KEPT_MARK as its
 * first line: a comment, so it changes no setting. profile_save drops it:
 * `kdos-box create` saves before it creates, and a launch that makes the box
 * again (pack_box_ensure) saves once its create has succeeded.
 */
#define BOX_KEPT_MARK "# kept by kdos-box remove; remove --purge deletes it\n"
int  profile_is_kept(const char *box);
void profile_mark_kept(const char *box);

/*
 * THE KEYS A CONTAINER IS MADE FROM, recorded on it. Every create of a box
 * labels the container `io.kdos.profile=<digest>`, where the digest is one
 * 8-hex-digit hash per create-time key in PROFILE_CREATE_KEYS' order after a
 * `v1.`; profile_print and the report of a `kdos-box profile` write compare
 * the profile with the label key by key and name the keys that differ. The keys a launch reads (accent, grant, x11,
 * autostop, wayland, audio, render, display, export) are not in it: a change
 * to one of them applies at the box's next launch. Only letters, digits and
 * dots, so the value passes distrobox's `eval` of --additional-flags as one
 * word.
 */
#define BOX_PROFILE_LABEL "io.kdos.profile"
#define PROFILE_DIGEST_MAX 160
void profile_create_digest(const Profile *p, char *out, size_t n);
/* The create-time keys whose hash differs between two digests, comma
 * separated, into `out`; returns how many. A digest of another version or
 * length counts every key as changed. */
int  profile_digest_diff(const char *a, const char *b, char *out, size_t n);
/* The digest the box's container was created with, its BOX_PROFILE_LABEL,
 * "" when it has none or podman could not say. */
void box_profile_label(const char *box, char *out, size_t n);
/* 1 when `b` differs from `a` in a key a launch reads: every create-time key
 * of the digest, the accent and the title are left out of the comparison. */
int  profile_launch_differs(const Profile *a, const Profile *b);
/* 1 when the process is in the foreground of the terminal `fd` is: what an
 * exec needs before it hands podman the terminal (`--tty`), since a
 * background job that sets a terminal's modes is stopped by SIGTTOU. */
int  tty_foreground(int fd);

/* ─────────────────────────────────────────────────────────────── rundir.c */

/*
 * THE BOX'S PRIVATE RUNTIME DIRECTORY, $XDG_RUNTIME_DIR/kdos/box/<box>, is
 * what the box sees as its whole /run/user/<uid>: its tagged Wayland sockets,
 * its proxied bus, links to the audio sockets, the
 * accessibility bus when it is wanted and the X11 cookie when it is granted.
 * The session's Wayland socket (KWin's `wayland-1`) and `bus` are never in
 * it.
 */
#define BOX_PROXY_LEAF "dbus-proxy"

/* $XDG_RUNTIME_DIR, else /run/user/<uid> — never /tmp, which a box shares. */
const char *box_rundir(void);
/* Whether boxes get the accessibility bus: ~/.config/kdos/a11y, or
 * KDOS_A11Y=1 for one launch. */
int  box_a11y_wanted(void);
/* /run/user/<uid>: the path the box sees its private directory at. */
const char *box_inbox_rundir(void);
/* 0 and the path, or -1 when it would not fit a Unix socket address with a
 * socket leaf under it. */
int  box_private_dir(const char *box, char *out, size_t n);
/* $XDG_RUNTIME_DIR/kdos/boxes, created this user's: the state files and the
 * launch ledgers. Made before kdos-packd is asked anything, because the
 * daemon creates the same parent as root when it gets there first. */
int  box_state_dir(char *out, size_t n);
/* Make the private directory and refresh what it links. Returns 0, or -1
 * with the reason printed. */
int  rundir_prepare(const Profile *p);
/* The session's X11 display and cookie: those of the user's kwin_wayland
 * whose --socket is `wayland`'s name, else of the lowest-pid one; with no
 * KWin, the lowest-numbered X<n> socket in `x11dir` the user owns and no
 * cookie. 0, or -1 when there is none. */
int  x11_session_find(const char *procdir, const char *x11dir, uid_t uid,
		      const char *wayland, char *display, size_t dn,
		      char *xauth, size_t xn);
/* With DISPLAY unset or empty, sets DISPLAY and XAUTHORITY to the session's. */
void x11_session_env(void);
/* The audio and accessibility sockets, linked into the private directory.
 * Idempotent; the keeper runs it again whenever one of them is replaced. */
void rundir_link_sockets(const char *box, int audio, int a11y);
/* The path a file in the private directory has INSIDE the box: under
 * /run/user/<uid> for a private-layout box, at its host path for one that
 * shares the session's runtime directory. */
int  rundir_inbox_path(const char *box, int private_layout, const char *leaf,
		       char *out, size_t n);

/* What the container was created over: 1 when its /run/user/<uid> is the
 * private directory, 0 when it is the session's, -1 when there is no such
 * container. */
int  box_layout_private(const char *box);
/* A tree under a box's layer directory gone: the user's own removal first,
 * then `podman unshare` for what the box's root wrote there. */
int  box_tree_remove(const char *path);
/* The source of the container's mount at `dest`: 1 and `src` when there is
 * one, 0 when there is none, -1 when there is no such container. */
int  box_mount_source(const char *box, const char *dest, char *src, size_t n);
/* The cgroup a new pack box is created under: a scope in the current login
 * session's delegated subtree, or 0 and "" when there is none to use. */
int  box_cgroup_parent(const char *box, char *out, size_t n);
/* The cgroup scope a box's container was created under: 1 and its path when
 * it is a scope of this program's, 0 and "" when podman chose the cgroup, -1
 * when there is no such container. */
int  box_cgroup_scope(const char *box, char *out, size_t n);
/* Whether a process in cgroup `self` may be moved into `parent` (both paths
 * under the cgroup mount at `root`): 1 when the user can write their nearest
 * common ancestor's cgroup.procs. */
int  box_cgroup_movable(const char *root, const char *self, const char *parent);
/* Why a container's recorded scope cannot take a start from this process: 1
 * when the login session that held it has gone, 2 when it is another login's,
 * whose scope this login's processes cannot be moved into; 0 when it can, or
 * when the box has no scope of this program's. */
int  box_cgroup_stale(const char *box);
/* What a stopped pack box's start does, from box_cgroup_stale's answer,
 * box_cgroup_scope's, whether box_cgroup_parent finds a scope in this login
 * and whether the profile sets `memory`, `cpus` or `pids`: 0 keeps the
 * container; 1, 2 and 3 make it again (its login ended, it is another
 * login's, it has no scope this login can give it); -1 refuses the start. */
int  box_scope_verdict(int stale, int scope, int can_scope, int limits);
/* A removed box's scope `scope` (box_cgroup_scope's path, under the cgroup
 * mount at `root`) removed when no process is left in it: its empty child
 * cgroups, deepest first, then the scope itself. 0 when it is gone or was
 * never there; -1 when it is not a scope of this program's or still holds a
 * process, which is waited for up to `wait_ms` and never signalled. */
int  box_scope_reap(const char *root, const char *scope, int wait_ms);
/* A scope's name, `app-<launcher>-<box>-<n>.scope` with the box's dashes
 * escaped: what System Monitor and the portal parse the box out of. */
void box_scope_name(const char *launcher, const char *box, long n, char *out,
		    size_t on);
/* A scope for a box's bus proxy alone, `app-kdosbus-<box>-<n>.scope` in the
 * login session's delegated subtree: what names the box to the desktop portal
 * when its container has no scope of its own. 1 and its path when this login
 * can hold one, else 0. */
int  box_bus_scope(const char *box, char *out, size_t n);
/* `pid` put in `scope` under the cgroup mount at `root`, which is made for it.
 * 0, or -1 with the process where it was and no scope left behind. */
int  box_bus_scope_enter(const char *root, const char *scope, long pid);
/* The box's other bus scopes beside `scope` that nothing is in, removed: a
 * keeper that was killed left them. */
void box_bus_scope_sweep(const char *root, const char *box, const char *scope);
/* How long removing a scope waits for its last process to leave. */
#define BOX_SCOPE_WAIT_MS 2000

/*
 * WHICH BOUNDARY HELD, recorded for every launch in
 * $XDG_RUNTIME_DIR/kdos/boxes/<box>.state and read by the Boxes page.
 */
typedef enum {
	CONF_UNCONFINED = 0,	/* no tag: the launch was refused             */
	CONF_TAGGED,		/* tagged, and the box can reach past the tag */
	CONF_CONFINED,		/* tagged, private runtime, filtered bus, no X11 */
} Confinement;

typedef struct {
	int  tagged;		/* kdos-boxsock served the launch's socket    */
	int  private_rundir;	/* the container's runtime dir is the box's   */
	int  bus;		/* 1 the keeper's filtered proxy, 0 none      */
	int  x11;		/* the X11 display is reachable from the box  */
	char launcher[128];
	char reason[256];	/* why it is not confined, for a person       */
} BoxBoundary;

Confinement boundary_state(const BoxBoundary *b);
const char *confinement_name(Confinement c);
/* 1 when the session's X11 cookie is somewhere the box can read without
 * being handed it: under /tmp, or under a $HOME the box shares. */
int  x11_cookie_exposed(const Profile *p);
int  box_state_write(const char *box, const BoxBoundary *b);
void box_state_clear(const char *box);
/* The desktop id of an application with no launcher, a throwaway AppImage's,
 * for its keeper: beside the box's state, and gone with it. */
int  box_ownid_write(const char *box, const char *id);
int  box_ownid_read(const char *box, char *id, size_t n);

/* The launch ledger, $XDG_RUNTIME_DIR/kdos/boxes/<box>.apps: one line per
 * running launch, which `session save` reads and the keeper keeps current. */
void box_ledger_add(const char *box, const char *launcher, int argc,
		    char **argv);

/* ─────────────────────────────────────────────────────────────── mimepkg.c */

/*
 * THE FILE TYPES A BOXED APPLICATION BRINGS, on the host. A box's packages
 * under <root>/usr/share/mime/packages are read, reduced to what may reach the
 * host, and written as <data>/mime/packages/kdos-<box>-<package>.xml.
 * mimepkg_collect adds one box's to the set, mimepkg_commit makes the user's
 * directory hold that set and nothing else of this program's.
 */
/* The host's own types, aliases and file-name patterns, from the compiled
 * tables in `dir`; NULL when they cannot be read. */
typedef struct MimeHost MimeHost;
MimeHost *mimehost_load(const char *dir);
void mimehost_free(MimeHost *h);
/* One package reduced to the types and patterns the host has no answer for.
 * How many types are in `out`; 0 and nothing written for none; -1 when the
 * file is not a well-formed package, which then gives nothing. */
int  mimepkg_filter(const MimeHost *h, const char *xml, size_t len, KbBuf *out);
void mimepkg_reset(void);
void mimepkg_collect(const char *root, const char *box);
int  mimepkg_commit(const char *data);

/* ──────────────────────────────────────────────────────────────── keeper.c */

/* `kdos-appbox keeper <box>`: the box's bus proxy, its socket links and its
 * launch ledger, for as long as the box's container runs. Started detached
 * by a launch; a second one for the same box exits at once. */
int  cmd_keeper(const char *box);
/* Start the keeper if none runs, and wait for the proxied bus, one that owns
 * the application id of every launcher the box has. 0 when the box's bus
 * answers at BOX_PROXY_LEAF, -1 with `why` filled otherwise. */
int  keeper_ensure(const char *box, char *why, size_t n);
/* The xdg-dbus-proxy arguments after the two addresses, for `p`. Pure: what
 * `--selftest` asserts the policy against. Returns how many were written;
 * PROXY_POLICY_MAX holds every rule for a box of 16 launchers. */
#define PROXY_POLICY_MAX 96
int  proxy_policy(const Profile *p, const char *const *owns, int nowns,
		  int a11y, char out[][192], int max);

/* ───────────────────────────────────────────────────────────────── rules.c */

/*
 * One KWin window rule per box in kwinrulesrc, in groups named
 * `kdos-box-<box>`: the title bar takes the box's accent scheme. Every other
 * group is left as it was. `path` NULL means ~/.config/kwinrulesrc.
 * Returns how many rules were written, or -1.
 */
int  rules_write(const char *path, const char *const *boxes,
		 const char *const *accents, int n);
/* The colour scheme a box's title bar is forced to: KDOS<Title> of its
 * accent, or KDOSBox for a box with none. */
void rules_scheme(const char *accent, char *out, size_t n);
/* Every box the user has — launchers and profiles — written as rules into
 * ~/.config/kwinrulesrc, and KWin told to read them. */
int  box_rules_refresh(void);
/* The boxes box_rules_refresh writes rules for, with their accents: every box
 * a launcher in `apps` names and every profile in `pdir`, except a profile
 * `remove` kept whose box has no container. Returns how many. */
int  box_rules_collect(const char *apps, const char *pdir, char (*boxes)[64],
		       char (*accents)[16], int max);
void kwin_reconfigure(void);

/* ─────────────────────────────────────────────────────────────── session.c */

/* `kdos-appbox session save|restore`: the boxes a logout leaves running, and
 * the box applications KDE's own session restore does not bring back. */
int  cmd_session(int argc, char **argv);

/* ───────────────────────────────────────────────────────────── throwaway.c */

/* `kdos-appbox throwaway [--pack <id>] <file>`: the file, read-only, in a
 * fresh box with no network that is removed when the application exits. */
int  cmd_throwaway(int argc, char **argv);

/* ──────────────────────────────────────────────────────────────── boxtest.c */

/* `kdos-appbox boxes --selftest`: names, launcher ids, the proxy policy, the
 * confinement states and the window rules, with no engine and no session. */
int  boxes_selftest(void);

int  box_exists(const char *box);
int  box_state(const char *box, char *buf, size_t n);
/* Force a `stopping` container back to a startable state with the stop
 * sequence. Answers 0 (it was not stuck), 2 (killed), 3 (a pack box, removed,
 * so the caller must create it again) or 4 (any other box, still stuck and
 * kept, because its writes are in the container). */
int  box_unstick(const char *box, char *state, size_t n);
/* `sig` to every process of the box but its init and to every launch still
 * waiting for the box, by its wait mark ($XDG_RUNTIME_DIR/kdos/boxes/
 * <box>.wait.<pid>). A process is the box's when it is in the init's mount
 * namespace; when the init is gone, when it carries the box's KDOS_BOX or is
 * in a mount namespace a process under one of the box's conmons was found in
 * during this stop; and when its parent chain reaches one of the container's
 * conmons, except the main conmon's exit-command and runtime children. The
 * main conmon is never signalled; the exec conmons only at SIGKILL. Signal 0
 * counts all of them, the exec conmons and the main conmon included. Returns
 * how many were signalled. */
int  box_signal_all(const char *box, int sig);
/* Stop boxes without `podman stop`: SIGHUP then SIGTERM to the exec
 * sessions, SIGTERM to the other applications, the waiting launches and the
 * init, `grace` seconds for the box and its main conmon to be gone, then
 * SIGKILL (never to the main conmon) and three more; a box left `stopped`
 * with nothing alive gets `podman container cleanup`. Returns how many are
 * still up. box_unstick runs the same sequence without the waiting
 * launches. */
int  box_stop_many(const char *const *boxes, int n, int grace);
int  box_create(const Profile *p);
/*
 * THE CREATE THAT MADE A CONTAINER, as the value of its BOX_MAKE_LABEL label:
 * set for the length of one `kdos-box create` and added to the container by
 * box_create and pack_box_create. A cancelled create removes a container only
 * when it carries this run's own value, so it never takes one another create
 * made under the same name. Hexadecimal digits only, "" for none.
 */
#define BOX_MAKE_LABEL "io.kdos.make"
extern char box_make_token[40];
int  box_list(void);
int  box_setup_done(const char *box);
int  box_setup_ever(const char *box);
/* Up to `seconds` for this start's container_setup_done, with `line` called
 * for each line the box's init prints meanwhile. 0 when the box is ready, -1
 * when the time ran out, -3 when the box stopped running first. */
int  box_setup_watch(const char *box, int seconds,
		     void (*line)(const char *text));
int  box_wait_ready(const char *box, int seconds);
int  box_wait_ready_note(const char *box, int seconds, int quiet,
			 void (*note)(const char *box));
int  image_exists(const char *image);
int  image_has_label(const char *image, const char *label);

/* ---------------------------------------------------------------- pack.c */

/* Where the packs and their staging directory live: $KDOS_PACK_STORE when it
 * is set, else /var/lib/kdos/packs. A caller that spells the default itself
 * instead of asking loses the override, and a bake writing staging and a mount
 * reading it then land in two different stores. */
const char *pack_store(void);

/* 0 the daemon said ok, 1 it said err, -1 there is no daemon. A caller must
 * tell the last two apart: they send a person to different places. */
int  packd_ask(const char *req, char *out, size_t n);
char *pack_list(void);

/* Every `env =` the pack's own stack declares, nearest pack first. The pack
 * lane's answer to the image label: which QT_QPA_PLATFORMTHEME works is a fact
 * about the runtime that installed the platform theme, and the runtime is what
 * declares it. Returns how many were written. */
#define PACK_ENV_MAX 24
int  pack_env(const char *id, char out[][256], int max);
int  pack_compose(const char *box, const char *id, char *merged, size_t n);
int  pack_decompose(const char *box);
/* A pack box that is neither running nor stopping has its stack released. */
void pack_box_release(const char *box);
/* `extra` is appended to podman's create flags, before the rootfs: what a
 * throwaway box adds for the one file it is given. `sealed` gives the box a
 * /tmp of its own instead of the host's, which a throwaway box needs and every
 * other box cannot do without (see pack.c). */
int  pack_box_create(const Profile *p, const char *merged,
		     const char *const *extra, int nextra, int sealed);
int  pack_box_ensure(const char *box, const char *id);
int  pack_box_start(const char *box);
/* Why the last create or start failed: podman's last line, or this program's
 * own reason; never empty. */
const char *pack_box_error(void);
void pack_box_set_error(const char *fmt, ...)
	__attribute__((format(printf, 1, 2)));
/* Run podman with its stderr captured. On a failure its last line is printed
 * against `box` and kept for pack_box_error(); returns podman's status. */
int  podman_run_reason(const KbArgv *a, const char *box);

/* ----------------------------------------------------------------- app.c */

/* Which pack provides the app a command line runs — the third field of the
 * alien-apps table, empty where the row predates the pack lane. */
int  app_pack_by_exec(const char *exec, char *pack, size_t pn);
/* The basename of the program a command line runs, `env`/`sh -c` skipped. */
void app_exec_key(const char *cmdline, char *out, size_t n);
int  app_lookup_pack(const char *name, char *cmd, size_t n, char *pack,
		     size_t pn);
/* The same lookup, with the fourth field: the launcher id the row's
 * application runs under, "" for a command-only row. */
int  app_lookup(const char *name, char *cmd, size_t n, char *pack, size_t pn,
		char *launcher, size_t ln);
int  app_list(void);

/* ----------------------------------------------------------- launchers.c */

/* Regenerate the launchers, their icons, the mime cache, the alien-apps
 * table, the /usr/local/bin shims and the boxes' window rules. */
int cmd_genlaunchers(const char *srcdir, const char *fsroot, int user, int packsdir,
		     int verbose);
/* The flags a launcher adds for `program` of pack `pack`, given the image's
 * engine record (NULL for none): the catalogue's `args` row for it when the
 * catalogue is loaded and has one, else its browser engine's. */
void launch_extra(const char *pack, const char *program, const char *engines,
		  char *out, size_t n);
/* `verbose` prints how many packs were read and the launcher, mime type and
 * shim counts: the `genlaunchers` verb's report. An install or a removal
 * regenerates quietly, and every warning prints either way. */

/* How many written entries (an ENTRIES row whose package the catalogue row
 * `id` installs itself) a store box of that row gets: a box with one has a
 * launcher to write even when its image holds no applications directory. */
int launcher_entry_rows(const char *id);

/* Whether a desktop id out of a box, which is a file name there, may be
 * written into an entry on the host (launchers.c). */
int desktop_id_ok(const char *id);

/* A generated launcher of a box, read back: its launcher id, the in-box
 * command after `run`, and its MimeType. */
typedef struct {
	char id[128];
	char upstream[128];	/* the application's own desktop id */
	char exec[1024];
	char mime[2048];
} BoxLauncher;

/* The launchers genlaunchers wrote for `box`, the user's tree first, then the
 * skeleton's. Returns how many. */
int box_launchers(const char *box, BoxLauncher *out, int max);
/* The command line of the desktop entry, in an image copied out to `root`,
 * that runs `program`, that entry's own id, and its Terminal key. */
int launcher_command(const char *root, const char *program, char *out,
		     size_t n, char *id, size_t in, int *terminal);
/* 1, and the launcher it runs, when `box` is a throwaway box's name,
 * `<launcher-id>.tw<n>`, and that launcher exists (throwaway.c). */
int throwaway_launcher(const char *box, BoxLauncher *out);
/* The launcher id a box gives one of its launchers: the box alone when the
 * pack exports one launcher, `<box>.<stem>` for each of several. The stem is
 * the shim name with every character a bus or app id component cannot carry
 * turned into `_`. */
/*
 * An application's icon, copied out of a root directory under the launcher
 * id's name: every size of `<root>/usr/share/icons/hicolor/<size>/apps/
 * <icon>.<ext>` into `<data>/icons/hicolor/<size>/apps/<lid>.<ext>`, else
 * `<root>/usr/share/pixmaps/<icon>.<ext>` into `<data>/pixmaps`, and an
 * absolute `icon` as `<root><icon>`. Each file written is listed in
 * `manifest` (relative to `data`) when it is not NULL. Returns how many.
 */
int  launcher_icons_copy(const char *root, const char *icon, const char *lid,
			 const char *data, KbBuf *manifest);
/* Every icon launcher_icons_copy can have written for `lid` under `data`,
 * deleted. Returns how many went. */
int  launcher_icons_remove(const char *lid, const char *data);
/* The StartupWMClass a launcher names: the measured class of an X11 program
 * that does not say its own, else upstream's, else the launcher id. */
const char *launcher_wmclass(const char *cmd, const char *upstream,
			     const char *lid);
/* The key that lets Plasma find a launcher by the desktop id its application
 * calls itself. Nothing for an empty id. */
void launcher_renamed_from(KbBuf *b, const char *upstream);
/* After an entry was written to or deleted from `dir`, the user's applications
 * directory: its mimeinfo.cache and KService's. */
void launchers_reindex(const char *dir);
/* What a person knows the launcher `lid` by: its entry's Name and Icon. 0, or
 * -1 when it has no entry. */
int  launcher_face(const char *lid, char *name, size_t nn, char *icon,
		   size_t in);
void launcher_id(const char *box, const char *stem, int several, char *out,
		 size_t n);

/* ---------------------------------------------------------------- open.c */

/* A path, opened by whatever the freedesktop association says opens it —
 * host app or boxed app, since both are ordinary desktop entries here. */
int cmd_open(int argc, char **argv);

/* ------------------------------------------------------------- box_cmd.c */

/* `kdos-box` — a second name on this binary, basename-dispatched. */
int box_main(int argc, char **argv);
/* ~/.local/share/kdos/boxes/<box>, malloc'd: where kdos-packd keeps a pack
 * box's upper, and this program its snapshots. */
char *box_dir(const char *box);
/* The bytes of every file under `path` the user can read. */
unsigned long long dir_bytes(const char *path);
/* 1 when `box` is a container, a profile or an installed pack's id. */
int  box_known(const char *box);
/* `podman unshare cp -a <from>/. <to>` or `podman unshare rm -rf <from>`, by
 * `op` ("cp" or "rm"): a tree the box's root wrote in. */
int  userns_tree(const char *op, const char *from, const char *to);
/* 0 when no stack is mounted over the box's upper any more; -1, the reason in
 * `msg`, when one is or may be. */
int  box_stack_release(const char *box, char *msg, size_t n);
/* One key=value word of a command line read into `p`: 0, or -1 with the whole
 * refusal in `why`. */
int  profile_word(Profile *p, const char *arg, char *why, size_t n);

/* ------------------------------------------------------------- boxjson.c */

/* kb_json_str, with every byte that is no part of a UTF-8 character replaced
 * by U+FFFD: an application's name is the box's text, and one stray byte in
 * it makes the whole document one no reader takes. */
void json_text(KbBuf *b, const char *s);

/* A desktop entry of a box's own, its strings unescaped. */
typedef struct {
	char id[192];		/* the file name less `.desktop`             */
	char name[128];
	char comment[256];
	char icon[256];
	char exec[512];		/* as written, its field codes included      */
	int  terminal;
	int  nodisplay;
	int  skip;		/* Hidden, or a Type that is not Application */
} BoxApp;

/* The [Desktop Entry] group of `text`, which is modified. 1 when it has one
 * with an Exec. */
int  box_app_parse(char *text, BoxApp *o);

/* An entry `kdos-box export` wrote, read back. */
typedef struct {
	char box[64];
	char launcher[192];	/* its own id: the file name less `.desktop` */
	char app[192];		/* the desktop id or command exported        */
} BoxExport;

/* Every one of them, malloc'd; `*n` is how many. */
BoxExport *box_exports(int *n);

/* The desktop id of the menu entry that is the command `cmd`: 1, or 0. */
int  box_app_of_command(const char *box, const char *cmd, char *id, size_t n);

/* `kdos-box apps|snapshots|bases`. */
int  cmd_box_apps(const char *box, int json);
int  cmd_box_snapshots(const char *box, int json);
int  cmd_box_bases(int json);

/* ------------------------------------------------------------- boxmake.c */

/* `kdos-box create`, `clone`, `import … as` and `start --wait`. */
int  cmd_box_create(int argc, char **argv);
int  cmd_box_clone(int argc, char **argv);
/* A new box over `base`, with the options and key=value words of `argv`. */
int  box_make_over(const char *name, const char *base, int argc, char **argv);
/* `kdos-box start <name> [--wait] [--progress=json]`. */
int  cmd_box_start(int argc, char **argv);
/* No such box: dies with the line that says what makes one. */
void die_not_created(const char *box) __attribute__((noreturn));
/* `kdos-box install <box> <package>...`. */
int  cmd_box_install(int argc, char **argv);
/* What an install exits with when the box has no package manager this knows,
 * and what it, a create and a start with --wait exit with when the box's
 * first setup has not finished. */
#define BOX_EXIT_NO_MANAGER 69
#define BOX_EXIT_UNSET      70

/* The distributions `kdos-box bases` offers, one a line, tab-separated: id,
 * title, compressed bytes, reference. $KDOS_BASES names another file. */
#define BASES_PATH "/usr/share/kdos/appstore/bases"
typedef struct {
	char id[32];
	char title[64];
	unsigned long long bytes;
	char ref[256];
} BoxBase;
/* How many were read into `out`; -1 when the file cannot be read. */
int  box_bases_load(BoxBase *out, int max);

/* ----------------------------------------------------------- catalogue.c */

/*
 * The catalogue: every application this system knows how to build, as a parent
 * chain of apt packages. Shipped at CAT_PATH and read by the store surface,
 * kinstall and `kdos app` alike — there is no second copy.
 */
#define CAT_PATH       "/usr/share/kdos/appstore/catalogue"
#define CAT_ID_MAX     64
#define CAT_MAX_PACKS  512
#define CAT_MAX_GROUPS 32
/* A chain is base -> runtime -> runtime -> app; sixteen is four times the
 * deepest the catalogue has and bounds a file that names a parent loop. */
#define CAT_CHAIN_MAX  16

typedef struct {
	char id[CAT_ID_MAX];
	char kind[8];			/* base | runtime | app | data       */
	char parent[CAT_ID_MAX];	/* "" for a base                     */
	char image[256];		/* a base's own ref, else ""         */
	char name[128];			/* meta, else the id                 */
	char category[32];		/* meta, else "Other"                */
	char tagline[192];
	unsigned long long bytes;	/* meta: an installed-size ESTIMATE  */
	char *packages;			/* space-separated, "" when none     */
} CatPack;

typedef struct {
	char id[CAT_ID_MAX];
	char desc[128];
	char members[CAT_MAX_PACKS][CAT_ID_MAX];
	int  nmember;
} CatGroup;

/* `path` NULL means $KDOS_CATALOGUE, else CAT_PATH. The override is what the
 * fixture test sets and is the only reason it exists. */
int  cat_load(const char *path, char *err, size_t errn);
void cat_free(void);

int  cat_count(void);
const CatPack  *cat_find(const char *id);
int  cat_ngroups(void);
const CatGroup *cat_group_at(int i);
const CatGroup *cat_group_find(const char *id);

/* Walk `id` up to its base, BASE-FIRST because that is the build order — a
 * runtime is built FROM its base, so the other order names an image that does
 * not exist yet. -1 when a parent is missing or the chain is too long. */
int cat_chain(const char *id, const CatPack *out[CAT_CHAIN_MAX]);

/* The whole chain's env rows, base-first: a runtime's variable has to be set
 * for an application that never declares one. */
int cat_env(const char *id, char out[][256], int max);
int cat_cmds(const char *id, char out[][64], int max);
int cat_needs(const char *id, char out[][CAT_ID_MAX], int max);

/*
 * Where a row's own package comes from when Debian does not carry it:
 *   CAT_SRC_GITHUB   `deb <id> github <owner>/<repo> <asset> [<tag-prefix>]`
 *   CAT_SRC_URL      `deb <id> url <https-url> [<sha256>]`
 *   CAT_SRC_REPO     `repo <id> <uri> <suite> <component|-> <key-url>
 *                     <fingerprint>[,<fingerprint>…]`
 * A GitHub `asset` is the file name with `{tag}` and `{version}` standing for
 * the release's tag and the tag less its prefix. CAT_SRC_BAD is a row that
 * names a source in a form the build refuses: a value outside its alphabet
 * would otherwise reach a RUN line.
 */
enum { CAT_SRC_NONE, CAT_SRC_GITHUB, CAT_SRC_URL, CAT_SRC_REPO, CAT_SRC_BAD };
typedef struct {
	int  kind;
	char url[512];		/* URL: the .deb; REPO: the repository URI */
	char repo[128];		/* GITHUB: <owner>/<repo>                  */
	char asset[128];	/* GITHUB: the asset's file-name template  */
	char prefix[32];	/* GITHUB: "" when the row names no prefix */
	char sha256[65];	/* URL: "" when the download is not pinned */
	char suite[64];		/* REPO                                    */
	char component[64];	/* REPO: "" for a flat repository          */
	char key[512];		/* REPO: the signing key, over https       */
	char fpr[256];		/* REPO: the pinned fingerprints           */
} CatSource;
int cat_source(const char *id, CatSource *out);

/* `grant <id> <name>…`, joined with commas for `kdos-box create grant=`. */
int cat_grant(const char *id, char *out, size_t n);
/* `args <id> <program> <flags…>`: -1 when no row names `program`. */
int cat_args(const char *id, const char *program, char *out, size_t n);
/* The licence and author of an `about` row; -1 when the row has none. */
int cat_about(const char *id, char *licence, size_t ln, char *author,
	      size_t an);
/* An `about` licence of this prefix (AppStream's own spelling) marks a row
 * whose software is proprietary: fetched from its vendor on this machine,
 * under the vendor's licence, and never hosted by KDOS. */
#define CAT_PROPRIETARY "LicenseRef-proprietary"
/* 1 when the row's `about` licence is CAT_PROPRIETARY, alone or with
 * `=<url>`. */
int cat_proprietary(const char *id);
/*
 * A row's publisher download, out of its `bin` row and the `sha256` and `sig`
 * rows beside it: an archive or an AppImage unpacked under /opt/<id>. A
 * GitHub row names `repo`, `asset` (with `{tag}` and `{version}`) and
 * `prefix`, as a `deb github` row does; otherwise `tmpl` is "" when `url` is
 * the download itself, and any other `tmpl` is the file-name tail of the
 * first URL the `url` answer lists.
 */
typedef struct {
	char format[12];		/* tar | zip | appimage             */
	char url[512];
	char tmpl[512];
	char repo[128];			/* GitHub: <owner>/<repo>           */
	char asset[128];		/* GitHub: the file-name template   */
	char prefix[32];		/* GitHub: "" for no tag prefix     */
	char sha256[72];		/* "" when the row pins none        */
	char sigfpr[72];		/* "" when the row checks none      */
	char sigkey[512];
} CatBin;
int cat_bin(const char *id, CatBin *out);

/* An `entry` row: the launcher written into the image for a download that
 * ships none, and the command on the box's PATH that it runs. */
typedef struct {
	char cmd[64];
	char name[128];
	char program[256];		/* under /opt/<id>, with its arguments */
	char icon[512];			/* a path under /opt/<id>, an https URL
					   or an icon-theme name            */
	char cats[256];
	char mime[512];
} CatEntry;
int cat_entries(const char *id, CatEntry *out, int max);

/* The Debian suite a `release` row adds for this row and every row built on
 * it, nearest first; "" when the chain names none. */
int cat_release(const char *id, char *out, size_t n);
/* `box` selects boxgraft over graft. */
int cat_grafts(const char *id, int box, char from[][256], char to[][256],
	       int max);
const char *cat_snapshot(void);
/* The catalogue's own identity, for an exported set's provenance. */
const char *cat_version(void);

/* Expand ids, any of which may be a group, into app/data ids with duplicates
 * removed — installing one twice is a second build of an image that exists.
 * -1 with `err` filled when a name is neither. */
int cat_expand(const char *const *ids, int n, char out[][CAT_ID_MAX], int max,
	       char *err, size_t errn);

/* One line per app for the surfaces, or `--groups`. */
int cmd_catalogue(int argc, char **argv);

/* The assertion helpers the two --selftest seams share. One copy, so a failure
 * counts the same however it was reached. */
extern int cat_fail;
void cat_chk(int cond, const char *what);
int  cat_selftest(void);

/* --------------------------------------------------------------- store.c */

/*
 * Building an application out of the catalogue, on this machine.
 *
 * An image per catalogue row, each FROM the one below, so a runtime's layers
 * are stored once however many applications sit on it.
 */
/* The image a base row with no `image` row builds FROM; the shipped
 * catalogue names a dated tag for its `base` instead (store_base_image). */
#define STORE_BASE_IMAGE "debian:trixie-slim"
/* KDOS's distribution XDG defaults, bound read-only into every box at the
 * same path and named last in each launch's XDG_CONFIG_DIRS. */
#define BOX_KDOS_XDG "/usr/share/kdos/xdg"
/* Where every box sees the host's /usr/share/fonts, read-only: the local
 * fonts directory fontconfig's default configuration reads, which a box's
 * own packages never install into. */
#define BOX_HOST_FONTS "/usr/local/share/fonts"

/* Where every box sees the host's /usr/share/themes, read-only: GTK reads
 * $XDG_DATA_DIRS, which holds /usr/local/share by default, and no package
 * manager writes there. */
#define BOX_HOST_THEMES "/usr/local/share/themes"
/* The accents' qt5ct palettes, at the path the user's qt5ct.conf names them:
 * read-only in every pack and store box that is made where they exist. */
#define BOX_QT5CT_COLORS "/usr/share/qt5ct/colors"
#define STORE_IMG_PREFIX "kdos/"
/* An EMPTY build context. Nothing is COPY'd in, and handing podman a real
 * directory makes it read and hash whatever is there for nothing. */
#define STORE_EMPTY_CTX  "/var/empty"
/* Where a `repo` row's pinned keyring and its sources file go in its image:
 * <prefix><id>.gpg and <prefix><id>.sources. */
#define STORE_VENDOR_KEYRING "/etc/apt/keyrings/kdos-"
#define STORE_VENDOR_SOURCES "/etc/apt/sources.list.d/kdos-"
/* An application image's record of its programs that run on a browser engine,
 * one `chromium <program>` or `electron <program>` line each, written as the
 * image is built and read by the launcher generator. Under usr/share, so the
 * copy-out of a store box's entries and an exported pack both carry it. */
#define STORE_ENGINES_DIR "/usr/share/kdos-appbox"
#define STORE_ENGINES     STORE_ENGINES_DIR "/engines"

/* The Containerfile for one row. Pure — no network, no podman, no filesystem —
 * which is why it is the seam --selftest drives. -1 when it would not fit:
 * half a Containerfile builds an image missing whatever the tail installs;
 * -2 when the row's vendor source is CAT_SRC_BAD. */
int store_containerfile(const CatPack *p, const CatPack *parent,
			const char *snapshot, char *out, size_t n);

/* `snapshot = auto` resolved against the base image, once per process. */
const char *store_snapshot(void);

/* ------------------------------------------------------------ appimage.c */

#define APPIMAGE_SQUASHFS 1
#define APPIMAGE_DWARFS   2
#define APPIMAGE_ID_MAX   31
#define APPIMAGE_VERSION_MAX 48
#define APPIMAGE_VERSION_CHARS "ABCDEFGHIJKLMNOPQRSTUVWXYZ" \
			       "abcdefghijklmnopqrstuvwxyz0123456789._+~-"
#define APPIMAGE_ICON_MAX (4u << 20)
/* The file's name in its build context, whatever it is called outside. */
#define APPIMAGE_CTX_NAME "appimage"
/* The labels its image carries: sha256, name, version, source. */
#define APPIMAGE_LABEL    "io.kdos.appimage."

typedef struct {
	char path[4096];
	unsigned long long size;
	unsigned long long offset;	/* where the payload starts           */
	int  payload;			/* APPIMAGE_SQUASHFS or _DWARFS       */
	int  inside;			/* its desktop entry was read         */
	char id[APPIMAGE_ID_MAX];
	char name[81];
	char version[APPIMAGE_VERSION_MAX];
	char comment[200];
	char icon[64];
	char sha256[65];
} AppImage;

/* Pure, over bytes: 0 and the payload's offset, or -1 and why not. */
int  appimage_head(const unsigned char *head, size_t n, unsigned long long size,
		   unsigned long long *offset, char *why, size_t wn);
/* Pure: what starts at the payload, `room` bytes before the file's end. */
int  appimage_payload(const unsigned char *sb, size_t n,
		      unsigned long long room, char *why, size_t wn);
void appimage_from_filename(const char *path, AppImage *ai);
void appimage_text(const char *in, char *out, size_t n);
int  appimage_id_ok(const char *id);
void appimage_label_encode(const char *in, char *out, size_t n);
void appimage_label_decode(char *s);
/* 1 when an AppImage may own `id` on the session bus; `share` is the system's
 * /usr/share. */
int  appimage_bus_ok(const char *id, const char *share);
int  appimage_probe(const char *path, const char *name_from, AppImage *ai,
		    char *why, size_t wn);
char *appimage_icon(const AppImage *ai, size_t *len);
int  appimage_containerfile(const char *box, const char *parent,
			    const char *sha256, const AppImage *ai, char *out,
			    size_t n);
/* The private copy an install works on, and its removal. */
int  appimage_stage(const char *path, const char *want, AppImage *ai,
		    char *ctx, size_t cn, char *why, size_t wn);
void appimage_unstage(const char *ctx);
int  appimage_route(const char *v4, const char *v6);
int  appimage_online(void);
int  cmd_appimage(int argc, char **argv);
int  appimage_selftest(void);

/* --------------------------------------------------------------- store.c */

int store_install(const char *id, int dry);
int store_uninstall(const char *id);
/* Over a list that may name groups. Returns how many failed; every outcome is
 * printed as it happens and nothing rolls back. */
int store_install_many(const char *const *ids, int n, int dry);
/* `deb:<package>`, Discover's Debian lane: the box `deb.<package>` (each `+`
 * written `_`) over the base row with that one package installed. 0 done,
 * 1 refused or failed. */
#define STORE_DEB_PREFIX "deb."
int store_deb_install(const char *spec, int dry);
/* The catalogue row a lane box's image is built on: the image's
 * STORE_PARENT_LABEL, or "base" for an image without one. Its chain is the
 * box's, for the launch environment and for what an uninstall keeps. */
#define STORE_PARENT_LABEL "io.kdos.parent"
void store_deb_parent(const char *box, char *out, size_t n);
int store_deb_uninstall(const char *spec);
/* `appimage:<path>` to install and `appimage:<id>` for what is installed: the
 * box `appimage.<id>` over the row STORE_APPIMAGE_ROW (appimage.c). */
#define STORE_APPIMAGE_PREFIX "appimage."
#define STORE_APPIMAGE_ROW    "rt-appimage"
/* A box of either lane: in no catalogue row, its image naming its parent. */
int store_lane_box(const char *box);
/* A throwaway box's name, `….tw<digits>`. */
int store_try_box(const char *box);
/* `sha256` is the digest the caller was shown, "" for none; `shared` gives a
 * new box the user's own home in place of one of its own. */
int store_appimage_install(const char *spec, const char *sha256, int shared,
			   int dry);
/* The image kdos/<box> alone, with no box over it and no launcher; its AppImage
 * is staged by the caller. `replaced` gets the ID the name stood for, "" for
 * none: an image a box still stands on, which the caller drops after it. */
int store_appimage_build(const char *box, const AppImage *ai, const char *ctx,
			 int dry, char replaced[96]);
/* The command line its launcher would run, field codes included, the
 * application's own desktop id, and whether it draws in a terminal. */
int store_appimage_command(const char *box, char *out, size_t n, char *id,
			   size_t in, int *terminal);
/* One tried AppImage's box and image, and those whose process is gone. */
void store_appimage_try_rm(const char *tw);
void store_appimage_sweep(void);
void throwaway_drop(const char *tw);
/* 1 while the launcher's application runs in the box (throwaway.c). */
int running_in_box(const char *box, const char *launcher);
int store_appimage_uninstall(const char *spec);
/* `appimage list`: every installed one, as a JSON array. */
int store_appimage_list(void);
/* A label of the image kdos/<box>, "" for none. */
void store_image_label(const char *box, const char *label, char *out, size_t n);
int store_uninstall_many(const char *const *ids, int n);
/* Each row's digest, base-first: the SHA-256 of the row below's and the row's
 * own Containerfile, which a built image carries as its io.kdos.row label.
 * -1 when a row has no Containerfile. */
int store_chain_digests(const CatPack *const *chain, int n, char dig[][65]);
/* Build again what is out of date under each id (a catalogue id, a group,
 * deb:<package> or appimage:<id>), or under every store box with `all`, and make each box again
 * over its new image with its profile kept. Returns how many failed. */
int store_update_many(const char *const *ids, int n, int all, int dry);
/* `catalogue --updates`: one line per store box whose image is not its
 * chain's digest. */
int store_list_updates(void);
/* Regenerate the user's launchers, shims and mime cache from every store box
 * and every installed app pack. The pack walk cannot see a store box: it is an
 * IMAGE and kdos-packd has never heard of it, so an application installed here
 * would have no Start menu entry, no $PATH shim and no "Open with" row.
 * `verbose` is cmd_genlaunchers'. Returns how many store boxes were read. */
int store_launchers(int verbose);

/* A set, as signed packs in one file. Packs and not `podman save`: kdos-packd
 * hashes and signature-checks a pack where it MOUNTS it, which is what makes
 * an imported application verified where a store-installed one is not. */
int store_export(const char *out, const char *const *ids, int n);
/* The SELECTION manifest — flat and commentable, so a set can be diffed and
 * hand-edited. A `group` line records what was picked; the id lines are what
 * is installed. */
int store_selection(const char *const *ids, int n, const char *catver,
		    char *out, size_t outn);
int store_selection_parse(const char *text, char out[][CAT_ID_MAX], int max);
/* Stage each pack through kdos-packd — which verifies it where it MOUNTS it —
 * and create a box per id. `n == 0` imports the whole SELECTION. */
int store_import(const char *archive, const char *const *ids, int n);
/* Remove what an import of this account that was killed left in staging. */
void store_import_sweep(void);
int store_selftest(void);

/* ---------------------------------------------------------------- main.c */

extern const char *g_box;
/* The launcher a launch is for, from `-l`, the table, or the box itself. */
extern const char *g_launcher;

int cmd_run(int argc, char **argv);
/* cmd_run that waits for the application instead of becoming it, and
 * returns its exit status: what a throwaway box needs to remove itself. */
int cmd_run_wait(int argc, char **argv);
int cmd_warmup(void);
int cmd_status(void);

#endif /* KDOS_APPBOX_H */
