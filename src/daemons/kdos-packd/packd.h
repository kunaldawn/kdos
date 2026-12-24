/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-packd — the only thing on this machine that mounts a pack
 * ---------------------------------
 */

#ifndef KDOS_PACKD_H
#define KDOS_PACKD_H

#include <sys/types.h>

#include "kbase.h"
#include "kpack.h"

#define KD_SOCKET   "/run/kdos-packd.sock"
#define KD_GROUP    "wheel"
#define KD_STORE    "/var/lib/kdos/packs"
/* The graft record, inside the store so every root that binds the store
 * reads one record (graft.c). */
#define KD_MANIFEST "pack-manifest"
#define KD_ISO      "/mnt/iso/packs"
#define KD_SHARE    "/usr/share"
/*
 * A KEY IS SCOPED TO WHAT IT SIGNS. `/etc/kdos/keys` is kpkg's binhost ring —
 * whoever is trusted to publish PACKAGES for the HOST — and a pack key has no
 * business there: it vouches for a pack or a pack index, not for a package
 * repository. ksig_ring_load reads *.pub flat and
 * never descends, so a subdirectory is a real boundary rather than a
 * convention.
 */
#define KD_KEYS     "/etc/kdos/keys/packs"

/*
 * As many packs as an index can name. The table is a few megabytes of BSS,
 * which is demand-zero: only the packs actually scanned ever touch a page, so
 * a machine with six packs pays for six.
 */
#define KD_PACKS    KPK_INDEX_MAX
#define KD_BOXES    32
#define KD_STACK    32

/* Derived paths are built by joining onto a directory this daemon owns, so
 * every buffer that holds one is wider than the widest thing joined into it.
 * The compiler checks this and will not be talked out of it. */
#define KD_PATH     (KPK_PATH * 4)

/* Where a pack came from. A pack on the medium costs nothing until it is
 * mounted, which is why `available` is a state and not an absence. */
typedef enum {
	KD_ORIGIN_STORE = 0,	/* /var/lib/kdos/packs — installed          */
	KD_ORIGIN_MEDIUM,	/* /mnt/iso/packs — available, not copied   */
} KdOrigin;

typedef struct {
	KpkMeta meta;
	char file[KD_PATH];		/* the pack file                    */
	char mnt[KD_PATH];		/* where it is mounted, or ""       */
	KdOrigin origin;
	unsigned long long size;
	int refs;			/* boxes composed over it           */
	int loop;			/* the loop device number, or -1    */
} KdPack;

typedef struct {
	char name[64];
	char merged[KD_PATH];
	char upper[KD_PATH];
	char work[KD_PATH];
	int stack[KD_STACK];		/* indices into the pack table, kept
					 * by id across a rescan; -1 gone   */
	int nstack;
	int ephemeral;			/* the upper is on tmpfs            */
	uid_t uid;
} KdBox;

/* ── the store (store.c) ───────────────────────────────────────────────── */

extern KdPack kd_pack[KD_PACKS];
extern int kd_npack;

const char *kd_store_dir(void);
const char *kd_medium_dir(void);
const char *kd_mnt_dir(void);
const char *kd_manifest(void);
/* The one place an unprivileged download may land: mode 01777 inside the
 * store, and the only path a client is expected to write to. */
const char *kd_staging_dir(void);
/* How many superseded versions of one pack the store keeps. `rollback` is a
 * rename of a file that is still there, so this is what makes it possible. */
int kd_retain(void);

/* Re-read both directories. Called on EVERY request rather than cached: a
 * medium pulled out between two requests must not still be offered, and the
 * scan is a footer read per file. */
void kd_scan(void);

int kd_find(const char *id);

/* libkbase's one name rule (kb_name_ok): 1 to 63 of [A-Za-z0-9._-], the
 * first a letter or a digit. Every id that reaches this daemon is a filename
 * it will join onto a directory it owns, and the box name of the pack's
 * box. */
#define kd_id_ok kb_name_ok

int kd_install(const char *staged, const char *index, char *msg, size_t n);
int kd_remove(const char *id, char *msg, size_t n);
int kd_rollback(const char *id, char *msg, size_t n);

/* ── mounting (mount.c) ────────────────────────────────────────────────── */

/* Which route the kernel gave us. Reported by `status`, because the answer
 * differs between kernels and a person debugging a failed mount needs it. */
typedef enum { KD_ROUTE_UNKNOWN = 0, KD_ROUTE_FILE, KD_ROUTE_LOOP } KdRoute;
extern KdRoute kd_route;
const char *kd_route_name(void);

int kd_mount(int idx, char *msg, size_t n);
int kd_unmount(int idx, char *msg, size_t n);

/* Adopt what is already mounted: the packs, and every box's overlay with the
 * references it holds on them. The daemon can be restarted while boxes are
 * running, and a table rebuilt from /proc/mounts is the only honest answer —
 * the alternative is a daemon that unmounts a live box's root because it does
 * not remember mounting it, and lets an install replace a pack under it.
 * kd_adopt_from reads another copy of the mount table, for the fixture. */
void kd_adopt(void);
void kd_adopt_from(const char *path);

extern KdBox kd_box[KD_BOXES];
extern int kd_nbox;

int kd_compose(const char *box, char *const *ids, int nids, uid_t uid,
	       char *msg, size_t n);
int kd_decompose(const char *box, uid_t uid, char *msg, size_t n);
int kd_box_find(const char *name, uid_t uid);

/* `rel` below `base`, made (`create`) or only walked, every component that
 * this daemon's uid owns handed to `uid`; never through a link. 0 made, 1 a
 * component is missing (create 0), -1 refused, with `msg`. */
int kd_user_dir(const char *base, const char *rel, uid_t uid, gid_t gid,
		int create, int *out, char *msg, size_t n);
/* A box's overlay: its upper and work under `ubase`/`urel`, its root at
 * `rbase`/kdos/boxes/<box>/root, each made by kd_user_dir and mounted
 * through the descriptor that walk took. kd_before_mount, when set, runs
 * between the walk and the mount, and kd_ovl_defaults, when set, is put
 * ahead of the daemon's own options as a kernel's defaults would be: both
 * for the fixture. */
int kd_box_mount(const char *ubase, const char *urel, const char *rbase,
		 const char *box, const char *lower, uid_t uid, gid_t gid,
		 char *msg, size_t n);
extern void (*kd_before_mount)(void);
extern const char *kd_ovl_defaults;
int kd_box_unmount(const char *rbase, const char *box, uid_t uid, gid_t gid,
		   char *msg, size_t n);
/* Box layer directories in a home that root owns, given back to the home's
 * user: kdos-appbox cannot make a box's bin and home in one. */
int kd_repair_home(const char *home, uid_t uid, gid_t gid);
void kd_repair_homes(void);

/* Is `$HOME`'s filesystem one an overlay upper may live on? */
int kd_fs_takes_upper(const char *path);

/* ── data packs (graft.c) ──────────────────────────────────────────────── */

int kd_graft(int idx, uid_t uid, char *msg, size_t n);
int kd_ungraft(const char *id, char *msg, size_t n);
/* Every host graft the store's record names and this root lacks, made
 * again; run at start. */
int kd_regraft(void);

/* ── shared ────────────────────────────────────────────────────────────── */

extern int kd_fixture;		/* mount nothing; a pack's mountpoint is named */
extern int kd_dry;		/* print each graft; write no link, no record */
/* The fixture still hashes a medium pack — that is the check being tested. */
extern int kd_fixture_trust;
void kd_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

#endif /* KDOS_PACKD_H */
