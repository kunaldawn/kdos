/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   firmware.h — what firmware.c and hardware.c both read
 *
 * The firmware map, the kernel log's failed loads, the module aliases and a
 * module's firmware list. Every path is under $KDOS_FIRMWARE_SYSROOT when
 * that is set, which is how a test stands in for a machine; a `root` below
 * is the system whose installed firmware is asked about, "" the running one.
 */
#ifndef KDOS_FIRMWARE_H
#define KDOS_FIRMWARE_H

#include <stddef.h>

#define KDT_FW_MAP "/usr/share/kdos/firmware-map"

typedef struct {
	char *path;		/* relative to /lib/firmware, no .zst */
	char *port;
} KdtFwEntry;

typedef struct {
	KdtFwEntry *v;
	int n;
	char *text;
} KdtFwMap;

const char *kdt_fw_sysroot(void);		/* "" on a real machine */
/* The kernel release whose modules are read: $KDOS_FIRMWARE_KVER or
 * uname's. */
void kdt_fw_kver(char *out, size_t n);

int kdt_fw_map_load(KdtFwMap *m, const char *path);	/* 0, or -1 */
void kdt_fw_map_free(KdtFwMap *m);
/* The port that ships `name`, or NULL. A name with a wildcard (a few
 * drivers declare one) is the first map path it matches. */
const char *kdt_fw_map_port(const KdtFwMap *m, const char *name);
int kdt_fw_safe_name(const char *s);
int kdt_fw_present(const char *root, const char *name);
int kdt_fw_installed(const char *root, const char *port);

/* Each firmware file the kernel log says could not be loaded, with the
 * device as the kernel names it ("0000:00:14.3", "hci0"). 1 when the log
 * was read. */
typedef void (*KdtFwLogFn)(const char *dev, const char *file, void *arg);
int kdt_fw_klog(KdtFwLogFn fn, void *arg);

/* Loads modules.alias and the built-in drivers' aliases from `kdir`; 0 when
 * neither could be read. kdt_fw_match then calls `fn` for each alias that
 * matches, so a module with two matching aliases is named twice. */
typedef void (*KdtFwModFn)(const char *mod, void *arg);
int kdt_fw_aliases(const char *kdir);
void kdt_fw_match(const char *modalias, KdtFwModFn fn, void *arg);
void kdt_fw_aliases_free(void);
/* Module names are equal with '-' and '_' as one, as the kernel compares. */
int kdt_fw_mod_eq(const char *a, const char *b);

/* The files `mod` may request (modinfo -F firmware). 1 when modinfo ran. */
typedef void (*KdtFwFileFn)(const char *file, void *arg);
int kdt_fw_module_files(const char *kver, const char *mod, KdtFwFileFn fn,
			void *arg);

#endif /* KDOS_FIRMWARE_H */
