/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   a release's packages on this machine's own media
 * ---------------------------------
 *
 * Shared by `kdos update` (update.c, relidx.c) and the installer
 * (kinstall-core/probe.c, through the links kinstall-core/medium.[ch]), so
 * the two never disagree about whether a release can be installed from with
 * no network. medium.c documents the layouts.
 */

#ifndef KDOS_MEDIUM_H
#define KDOS_MEDIUM_H

#include <stddef.h>

/* The binhost of the medium this session booted from. */
#define KM_BOOT_BINHOST "/mnt/iso/sources/binhost"

/* What km_find() found. */
enum { KM_NONE, KM_BOOT, KM_STICK };

/*
 * The binhost of release `version` on the boot medium or on a mounted stick
 * or disk, as a path in `out`: a directory holding kdos-update.idx, or a
 * volume set's stem (medium.c). `root` prefixes every path read, "" or "/"
 * for the running system. A volume set with volumes missing counts only
 * when `online` is 0. Nothing found here is trusted: the caller verifies the
 * index's signature before it reads one entry.
 */
int km_find(const char *root, const char *version, int online, char *out,
	    size_t cap);

/* How a read of a volume set ended. */
enum { KM_READ_OK, KM_READ_ABSENT, KM_READ_FAILED, KM_WRITE_FAILED };

/* 1 when at least one volume of the set `stem` is there. */
int km_set_there(const char *stem);
/* 1 when every volume of the set is there. */
int km_set_whole(const char *stem);
/* The member `name` of the set's volumes into `out`, continuing a partial
 * `out` when `resume` is set: KM_READ_*. */
int km_set_read(const char *stem, const char *name, const char *out,
		int resume);
/* The file name of the volume the set's own list says holds `name`, when
 * that volume is not there; 0 when the list does not say. */
int km_set_missing(const char *stem, const char *name, char *out, size_t cap);

#endif
