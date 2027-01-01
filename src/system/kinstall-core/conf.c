/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kinstall-core — the answers, and the layout they imply
 * ---------------------------------
 */

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "kinstall-core.h"

Config cfg;

/* ── what the answers lost ─────────────────────────────────────────────── */

static char (*answer_notes)[256];
static int nanswer_notes;

void ki_answer_note(const char *fmt, ...)
{
	char line[256];
	va_list ap;

	va_start(ap, fmt);
	vsnprintf(line, sizeof(line), fmt, ap);
	va_end(ap);
	fprintf(stderr, "kinstall: %s\n", line);
	for (int i = 0; i < nanswer_notes; i++)
		if (!strcmp(answer_notes[i], line))
			return;
	answer_notes = kb_realloc(answer_notes, (size_t)(nanswer_notes + 1) *
							sizeof(*answer_notes));
	kb_strlcpy(answer_notes[nanswer_notes++], line, sizeof(line));
}

int ki_answer_notes(void)
{
	return nanswer_notes;
}

const char *ki_answer_note_at(int i)
{
	return i >= 0 && i < nanswer_notes ? answer_notes[i] : "";
}

void ki_answer_notes_clear(void)
{
	free(answer_notes);
	answer_notes = NULL;
	nanswer_notes = 0;
}

/* What the LUKS header and LVM's metadata take out of the erase plan's root
 * partition before any volume is made, in MiB: 32 covers both. */
#define KI_VOLUME_META_MB 32ULL

/* Only the services a person would actually want to decide about. udev,
 * dbus, elogind and the rest are not choices, they are the system. */
const Service ki_services[] = {
	{ "networkmanager", "NetworkManager", "wired, wifi and VPN", 1 },
	{ "bluetooth", "Bluetooth", "bluez daemon", 1 },
	{ "alsa", "ALSA state", "restore mixer levels at boot", 1 },
	{ "cups", "CUPS", "printing daemon", 1 },
	{ "sshd", "OpenSSH server", "accepts remote logins", 0 },
};

int ki_nservices = (int)(sizeof(ki_services) / sizeof(ki_services[0]));

/*
 * ext4 first because it is the default and the one the kernel has built in.
 * btrfs and xfs are built in too; f2fs is a MODULE, which is why
 * 090_initramfs.sh carries it — a root the initramfs cannot mount is a machine
 * that installs fine and never boots again.
 *
 * EACH NOTE IS AT MOST 43 CELLS: the terminal wizard's Layout page draws a
 * row as the radio, the name padded to six and the note, on one line of the
 * 54-cell body an 80-column console leaves. A longer note wraps onto a second
 * line, and with every mkfs present, as on the medium, the page's diagram
 * falls below an 80x33 screen.
 */
const Filesystem ki_filesystems[] = {
	{ "ext4",  "mkfs.ext4",  "-F", "-L", "defaults,noatime", 1,
	  KI_SWAPFILE_FALLOCATE,
	  "default: journalled, built into the kernel" },
	{ "btrfs", "mkfs.btrfs", "-f", "-L", "defaults,noatime,compress=zstd:3", 0,
	  KI_SWAPFILE_BTRFS,
	  "snapshots and transparent zstd compression" },
	{ "xfs",   "mkfs.xfs",   "-f", "-L", "defaults,noatime", 0,
	  KI_SWAPFILE_DD,
	  "large files, parallel IO; cannot be shrunk" },
	/* fs_passno 0: there is no fsck.f2fs worth running at boot — f2fs.fsck
	 * exists but is a repair tool, not a boot-time check. The swapfile is
	 * dd'd for the same reason xfs's is: a file written out in full has no
	 * unwritten extent for any kernel's `swapon -a` to refuse at the NEXT
	 * boot, where a refusal leaves no swap and nothing saying why. */
	{ "f2fs",  "mkfs.f2fs",  "-f", "-l", "defaults,noatime", 0,
	  KI_SWAPFILE_DD,
	  "log-structured, for flash: stick, SD, eMMC" },
};

int ki_nfilesystems = (int)(sizeof(ki_filesystems) / sizeof(ki_filesystems[0]));

const Filesystem *ki_fs(const char *name)
{
	for (int i = 0; i < ki_nfilesystems; i++)
		if (!strcmp(ki_filesystems[i].name, name))
			return &ki_filesystems[i];
	return &ki_filesystems[0];
}

/* The templates `org.kdos.desk.<name>` that kdos-plasma-look installs, in the
 * order every front end offers them. */
const char *const ki_desks[] = { "kdos", "dock", "tiling" };
const int ki_ndesks = (int)(sizeof(ki_desks) / sizeof(ki_desks[0]));

int ki_desk_ok(const char *name)
{
	for (int i = 0; i < ki_ndesks; i++)
		if (!strcmp(ki_desks[i], name))
			return 1;
	return 0;
}

const char *const ki_store_paths[] = {
	".local/share/containers",
	".config/containers",
	".local/share/kdos/boxes",
	".config/kdos/boxes",
	".local/share/kdos/alien-apps",
	".local/share/applications",
	".local/share/icons",
	".local/share/pixmaps",
	".local/bin",
	NULL,
};

int ki_store_kept(void)
{
	return cfg.with_appbox && !cfg.oem &&
	       !strcmp(cfg.username, KI_LIVE_USER);
}

unsigned long long ki_need_bytes(void)
{
	return (unsigned long long)(ki_store_kept()
					    ? ki_sys.payload_kb
					    : ki_sys.payload_kb - ki_sys.appbox_kb) *
	       1024;
}

unsigned long long ki_root_need_bytes(void)
{
	return ki_need_bytes() + (KI_ROOT_FREE_MB << 20);
}

unsigned long long ki_disk_need_bytes(void)
{
	return ki_root_need_bytes() + KI_DISK_MARGIN;
}

void ki_part_name(const char *disk, int n, char *out, size_t cap)
{
	size_t l = strlen(disk);
	int digit = l && isdigit((unsigned char)disk[l - 1]);

	snprintf(out, cap, "%s%s%d", disk, digit ? "p" : "", n);
}

int ki_own_layout(void)
{
	return cfg.plan == PLAN_WIPE || cfg.plan == PLAN_BESIDE;
}

/* The beside plan's k-th new partition: the k-th free entry of the disk's
 * table, 0 when the disk was not probed or has none. */
static int gap_num(int k)
{
	const Disk *d = disk_by_path(cfg.disk);

	return d ? d->gap_num[k] : 0;
}

int ki_wipe_part_esp(void)
{
	return cfg.plan == PLAN_BESIDE ? gap_num(0) : KI_PART_ESP;
}

int ki_wipe_part_swap(void)
{
	if (cfg.swap != SWAP_PART || cfg.swap_mb <= 0 || ki_ab())
		return 0;
	return cfg.plan == PLAN_BESIDE ? gap_num(1) : 3;
}

int ki_wipe_part_root(void)
{
	int swap = ki_wipe_part_swap() != 0;

	return cfg.plan == PLAN_BESIDE ? gap_num(1 + swap) : 3 + swap;
}

int ki_bios_boot_part(void)
{
	Disk *d;

	if (cfg.plan == PLAN_WIPE)
		return KI_PART_BIOS_BOOT;
	if (cfg.plan == PLAN_BESIDE)
		return -1;
	d = disk_by_path(cfg.disk);
	if (!d)
		return -1;
	for (int i = 0; i < d->nparts; i++)
		if (d->part[i].is_bios_boot && d->part[i].num > 0)
			return d->part[i].num;
	return !strcmp(d->table, "dos") ? 0 : -1;
}

/* What the install's own layout is made in: the whole disk, or on the beside
 * plan its largest free space. */
static unsigned long long layout_bytes(const Disk *d)
{
	return cfg.plan == PLAN_BESIDE ? d->gap_sectors * 512ULL
				       : ki_disk_bytes(d);
}

/* That space less the ESP and the BIOS boot partition, which the beside plan
 * does not make: what the root partition holds when nothing else is carved
 * out of it. */
static unsigned long long wipe_rest_bytes(void)
{
	Disk *d = disk_by_path(cfg.disk);
	unsigned long long total, used = KI_ESP_MB;

	if (!d)
		return 0;
	if (cfg.plan != PLAN_BESIDE)
		used += KI_BIOS_BOOT_MB;
	used <<= 20;
	total = layout_bytes(d);
	return total > used ? total - used : 0;
}

/* The layout do_partition writes: the ESP, the BIOS boot partition, the swap
 * partition when one was asked for, and the rest. */
unsigned long long ki_wipe_root_bytes(void)
{
	unsigned long long rest = wipe_rest_bytes();

	if (ki_wipe_part_swap()) {
		unsigned long long swp = (unsigned long long)cfg.swap_mb << 20;
		return rest > swp ? rest - swp : 0;
	}
	return rest;
}

/*
 * A SLOT IS THE SYSTEM, WHAT IS INSTALLED ON IT AND ROOM FOR ITS NEXT
 * VERSION. An update is written whole into the slot that is not running, so
 * a slot made exactly the size of today's install refuses the first update
 * that grows: half as much again as the payload is the least. The medium
 * carries the base alone and every native program a person installs, a
 * group at a time, goes into the slot with the binhost's cached package
 * beside it, so a slot is also never less than KI_SLOT_SHARE percent of the
 * room left after the swap and the volume metadata, the share that leaves
 * the home the rest. The box store and every other file under /home live on
 * the shared home, not in a slot, so they are not counted here. Rounded up
 * to a whole GiB, which is how lvcreate's sizes read back.
 *
 * KI_SLOT_MIN_MB, 11 GiB, IS THE NEXT RELEASE WITH THE LARGEST GROUP. 0.3's
 * system copies 5.1 GiB and the office group adds 2.2 GiB in the slot, 7.3
 * GiB together; with a sixth more for a release's growth the next release
 * with the same group is about 8.5 GiB, which an ext4 filesystem on 11 GiB
 * holds with 2 GiB left for the logs and the package cache. Half again the
 * system alone, 7.6 GiB, leaves no room for a group, so a lower floor fills
 * a slot that holds one on its next update. Two 11 GiB slots, the least
 * home and the ESP take 26.5 GiB, 30.5 GiB with the default 4 GiB swap.
 */
unsigned long long ki_slot_mb(void)
{
	unsigned long long kb = ki_sys.payload_kb > ki_sys.appbox_kb
					? ki_sys.payload_kb - ki_sys.appbox_kb
					: 0;
	unsigned long long mb = (kb + kb / 2) / 1024;
	unsigned long long room = wipe_rest_bytes() >> 20;
	unsigned long long taken = KI_VOLUME_META_MB + ki_swap_lv_mb();
	unsigned long long share =
		room > taken ? (room - taken) * KI_SLOT_SHARE / 100 : 0;

	if (mb < share)
		mb = share;
	if (mb < KI_SLOT_MIN_MB)
		mb = KI_SLOT_MIN_MB;
	return (mb + 1023) / 1024 * 1024;
}

unsigned long long ki_swap_lv_mb(void)
{
	return cfg.swap != SWAP_NONE && cfg.swap_mb > 0
		       ? (unsigned long long)cfg.swap_mb
		       : 0;
}

/*
 * TWO SLOTS, THE SWAP AND A HOME, OR ONE ROOT. The LUKS header and LVM's
 * metadata come out of the partition first (KI_VOLUME_META_MB). The home
 * must hold the box store the copy carries into it as well as the floor.
 */
unsigned long long ki_ab_need_mb(void)
{
	unsigned long long home = KI_HOME_MIN_MB;

	if (ki_store_kept())
		home += ki_sys.appbox_kb / 1024;
	return KI_VOLUME_META_MB + 2 * ki_slot_mb() + ki_swap_lv_mb() + home;
}

int ki_ab(void)
{
	if (!ki_own_layout() || !cfg.lvm)
		return 0;
	return (wipe_rest_bytes() >> 20) >= ki_ab_need_mb();
}

/* ──────────────────────────────────────────────────────────────────────── */

int ki_xkb_word_ok(const char *s)
{
	if (!*s)
		return 0;
	for (const char *c = s; *c; c++)
		if (!isalnum((unsigned char)*c) && !strchr("_+,:.-", *c))
			return 0;
	return 1;
}

/* A kbd keymap by name, compressed or not, anywhere under `dir`. kbd sorts
 * its maps into a tree of directories by keyboard type and layout family. */
static int keymap_in(const char *dir, const char *name, int depth)
{
	char **ents;
	int found = 0;
	size_t nl = strlen(name);

	if (depth > 4)
		return 0;
	ents = kb_listdir(dir, NULL);
	for (char **e = ents; e && *e && !found; e++) {
		char p[1024];

		if (!strncmp(*e, name, nl) && !strncmp(*e + nl, ".map", 4) &&
		    (!(*e)[nl + 4] || (*e)[nl + 4] == '.')) {
			found = 1;
			break;
		}
		snprintf(p, sizeof(p), "%s/%s", dir, *e);
		if (kb_is_dir(p) && !kb_is_link(p))
			found = keymap_in(p, name, depth + 1);
	}
	kb_strv_free(ents);
	return found;
}

static int keymap_installed(const char *share, const char *name)
{
	char p[512];

	snprintf(p, sizeof(p), "%s/keymaps", share);
	if (keymap_in(p, name, 0))
		return 1;
	snprintf(p, sizeof(p), "%s/kbd/keymaps", share);
	return keymap_in(p, name, 0);
}

/* A kbd map name loadkeys looks up, never a path or an option: the
 * initramfs refuses anything else in EFI/kdos/keymap by the same rule. */
int ki_keymap_name_ok(const char *s)
{
	if (!s || !*s || *s == '.' || *s == '-' || strlen(s) > 63)
		return 0;
	for (; *s; s++)
		if (!isalnum((unsigned char)*s) && !strchr("_.+-", *s))
			return 0;
	return 1;
}

/* The first of a comma list, the layout the console follows. */
static void first_word(const char *s, char *out, size_t n)
{
	size_t l = strcspn(s ? s : "", ",");

	if (l >= n)
		l = n - 1;
	memcpy(out, s ? s : "", l);
	out[l] = 0;
}

static const KbKeymap *xkb_row(const char *layout, const char *variant)
{
	char l[64], v[64];

	first_word(layout, l, sizeof(l));
	first_word(variant, v, sizeof(v));
	return kb_keymap_for(l, v);
}

/*
 * THE CONSOLE MAP OF AN XKB LAYOUT, for the text consoles, the recovery login
 * and the LUKS prompt of the initramfs: libkbase's table, the one
 * kdos-settingsd writes from too, for the first layout and its variant. A
 * pair the table does not hold, or a map that is not installed under
 * `share`, leaves `us`, which every kbd carries, rather than a name loadkeys
 * cannot load.
 */
void ki_xkb_to_vt(const char *share, const char *layout, const char *variant,
		  char *out, size_t cap)
{
	const KbKeymap *m;

	kb_strlcpy(out, "us", cap);
	if (!layout || !*layout || !ki_xkb_word_ok(layout))
		return;
	m = xkb_row(layout, variant);
	if (m && keymap_installed(share, m->vt))
		kb_strlcpy(out, m->vt, cap);
}

int ki_console_misses(const char *s)
{
	const KbKeymap *m;

	if (!cfg.xkb_layout[0])
		return 0;
	m = xkb_row(cfg.xkb_layout, cfg.xkb_variant);
	if (!m || !m->latin || (cfg.keymap_set && strcmp(cfg.keymap, m->vt)))
		return -1;
	return kb_keymap_misses(m, s, NULL, 0);
}

const char *ki_console_keymap(void)
{
	const KbKeymap *m;

	if (cfg.keymap_set || !cfg.xkb_layout[0])
		return cfg.keymap;
	m = xkb_row(cfg.xkb_layout, cfg.xkb_variant);
	return m ? m->vt : "us";
}

/* ──────────────────────────────────────────────────────────────────────── */

void conf_defaults(void)
{
	memset(&cfg, 0, sizeof(cfg));
	kb_strlcpy(cfg.keymap, "us", sizeof(cfg.keymap));
	/* The colon form, not a rules string: musl reads the zone FILE when
	 * `TZ` starts with a colon, so this cannot name different rules from
	 * the `/etc/localtime` the same install writes. */
	kb_strlcpy(cfg.tz, ":/etc/localtime", sizeof(cfg.tz));
	kb_strlcpy(cfg.tz_label, "UTC", sizeof(cfg.tz_label));
	kb_strlcpy(cfg.fstype, "ext4", sizeof(cfg.fstype));
	kb_strlcpy(cfg.hostname, "kdos", sizeof(cfg.hostname));
	kb_strlcpy(cfg.username, "kdos", sizeof(cfg.username));
	kb_strlcpy(cfg.fullname, "KDOS User", sizeof(cfg.fullname));
	kb_strlcpy(cfg.theme, KCOL_DEFAULT_NAME, sizeof(cfg.theme));
	kb_strlcpy(cfg.desk, ki_desks[0], sizeof(cfg.desk));
	cfg.plan = PLAN_WIPE;
	cfg.format_esp = 1;
	/* THE A/B LAYOUT IS THE DEFAULT. Updates are written into the slot not
	 * running, and only the erase plan on LVM makes the second slot; a
	 * default without it is a machine whose first update has nowhere to
	 * go. */
	cfg.lvm = 1;
	cfg.swap = SWAP_FILE;
	cfg.swap_mb = 4096;
	cfg.autologin_lock = 1;
	cfg.user_wheel = 1;
	cfg.root_locked = 1;
	cfg.with_appbox = 1;
	cfg.reboot_after = 1;
	cfg.screen_reader = ki_live_screen_reader(ki_live_root());

	for (int i = 0; i < ki_nservices; i++)
		if (!ki_services[i].def_on)
			cfg.svc_off |= 1u << i;
}

/* ──────────────────────────────────────────────────────────────────────── */

static int yes(const char *v)
{
	return !strcmp(v, "yes") || !strcmp(v, "1") || !strcmp(v, "true");
}

/* A `disk =` answer longer than cfg.disk holds. Cut short it names another
 * path, which the install would report as gone away, or worse find; the
 * answers check refuses it by name instead. */
static int disk_cut;

/*
 * A SPACE-SEPARATED LIST INTO A FIELD WORD BY WORD: `apps`, `groups` and
 * `ports`. A word that does not fit whole is left off, with every word
 * after it, and each is named (ki_answer_note()) as an unknown port is.
 * Cut inside a word, a value names another program (`pod` for `podman`)
 * or none, and a pick lost without a word installs less than was chosen.
 */
static void set_words(const char *key, char *dst, size_t cap, const char *v)
{
	size_t l = 0;
	int full = 0;

	dst[0] = '\0';
	while (*v) {
		size_t wl;

		v += strspn(v, " \t");
		wl = strcspn(v, " \t");
		if (!wl)
			break;
		if (!full && l + (l ? 1 : 0) + wl + 1 <= cap) {
			if (l)
				dst[l++] = ' ';
			memcpy(dst + l, v, wl);
			dst[l += wl] = '\0';
		} else {
			full = 1;
			ki_answer_note("%s: '%.*s' does not fit; dropped",
				       key, (int)wl, v);
		}
		v += wl;
	}
}

/* -1 for a key this installer does not know. */
static int set_kv(const char *k, const char *v)
{
	if (!strcmp(k, "keymap")) {
		kb_strlcpy(cfg.keymap, v, sizeof(cfg.keymap));
		cfg.keymap_set = 1;
	} else if (!strcmp(k, "xkb_layout"))
		kb_strlcpy(cfg.xkb_layout, v, sizeof(cfg.xkb_layout));
	else if (!strcmp(k, "xkb_variant"))
		kb_strlcpy(cfg.xkb_variant, v, sizeof(cfg.xkb_variant));
	else if (!strcmp(k, "autologin"))
		cfg.autologin = yes(v);
	else if (!strcmp(k, "autologin_lock"))
		cfg.autologin_lock = yes(v);
	else if (!strcmp(k, "screen_reader"))
		cfg.screen_reader = yes(v);
	else if (!strcmp(k, "timezone"))
		kb_strlcpy(cfg.tz, v, sizeof(cfg.tz));
	else if (!strcmp(k, "timezone_label"))
		kb_strlcpy(cfg.tz_label, v, sizeof(cfg.tz_label));
	else if (!strcmp(k, "disk")) {
		kb_strlcpy(cfg.disk, v, sizeof(cfg.disk));
		disk_cut = strlen(v) >= sizeof(cfg.disk);
	}
	else if (!strcmp(k, "plan"))
		cfg.plan = !strcmp(v, "reuse") ? PLAN_REUSE
			 : !strcmp(v, "beside") ? PLAN_BESIDE
			 : !strcmp(v, "repair") ? PLAN_REPAIR
			 : !strcmp(v, "manual") ? PLAN_MANUAL
			 : !*v || !strcmp(v, "wipe") ? PLAN_WIPE : PLAN_NONE;
	else if (!strcmp(k, "repair"))
		cfg.repair = (strstr(v, "boot") ? KI_REPAIR_BOOT : 0) |
			     (strstr(v, "check") ? KI_REPAIR_CHECK : 0) |
			     (strstr(v, "password") ? KI_REPAIR_PASSWORD : 0);
	else if (!strcmp(k, "esp"))
		kb_strlcpy(cfg.part_esp, v, sizeof(cfg.part_esp));
	else if (!strcmp(k, "root"))
		kb_strlcpy(cfg.part_root, v, sizeof(cfg.part_root));
	else if (!strcmp(k, "format_esp"))
		cfg.format_esp = atoi(v);
	else if (!strcmp(k, "fstype"))
		/* ki_fs falls back to ext4, so an answer file naming a
		 * filesystem this build cannot create installs a working
		 * machine rather than failing at the mkfs. */
		kb_strlcpy(cfg.fstype, ki_fs(v)->name, sizeof(cfg.fstype));
	else if (!strcmp(k, "swap"))
		cfg.swap = !strcmp(v, "file") ? SWAP_FILE
			 : !strcmp(v, "partition") ? SWAP_PART : SWAP_NONE;
	else if (!strcmp(k, "swap_mb"))
		cfg.swap_mb = atol(v);
	else if (!strcmp(k, "luks"))
		cfg.luks = atoi(v);
	else if (!strcmp(k, "lvm"))
		cfg.lvm = atoi(v);
	else if (!strcmp(k, "luks_console_ack"))
		cfg.luks_console_ack = yes(v);
	else if (!strcmp(k, "luks_passphrase")) {
		/* Accepted for an unattended install, exactly like `password=`,
		 * and written back no more than that one is. A passphrase on the
		 * install medium is the operator's decision to make, not ours to
		 * make for them by refusing. The confirmation is the same value:
		 * an answer file has nobody to mistype it twice. */
		kb_strlcpy(cfg.luks_pass, v, sizeof(cfg.luks_pass));
		kb_strlcpy(cfg.luks_pass2, v, sizeof(cfg.luks_pass2));
	} else if (!strcmp(k, "hostname"))
		kb_strlcpy(cfg.hostname, v, sizeof(cfg.hostname));
	else if (!strcmp(k, "oem"))
		cfg.oem = yes(v);
	else if (!strcmp(k, "username"))
		kb_strlcpy(cfg.username, v, sizeof(cfg.username));
	else if (!strcmp(k, "fullname"))
		kb_strlcpy(cfg.fullname, v, sizeof(cfg.fullname));
	else if (!strcmp(k, "password")) {
		kb_strlcpy(cfg.userpass, v, sizeof(cfg.userpass));
		kb_strlcpy(cfg.userpass2, v, sizeof(cfg.userpass2));
	} else if (!strcmp(k, "admin"))
		cfg.user_wheel = yes(v);
	else if (!strcmp(k, "root_password")) {
		kb_strlcpy(cfg.rootpass, v, sizeof(cfg.rootpass));
		kb_strlcpy(cfg.rootpass2, v, sizeof(cfg.rootpass2));
	} else if (!strcmp(k, "root_locked"))
		cfg.root_locked = atoi(v);
	else if (!strcmp(k, "theme"))
		kb_strlcpy(cfg.theme, v, sizeof(cfg.theme));
	else if (!strcmp(k, "desk"))
		kb_strlcpy(cfg.desk, v, sizeof(cfg.desk));
	else if (!strcmp(k, "alien_apps"))
		cfg.with_appbox = atoi(v);
	/* Space-separated catalogue group and application ids, or `none`. A
	 * name the catalogue does not have is dropped — see ki_apps_enter();
	 * refusing would leave a machine with no operating system over a
	 * misspelling. */
	else if (!strcmp(k, "apps"))
		set_words(k, cfg.apps, sizeof(cfg.apps), v);
	/* Native ports, or `none`; a name the tree has no recipe for is
	 * dropped and named, for the same reason (ki_ports_enter()). */
	else if (!strcmp(k, "ports"))
		set_words(k, cfg.ports, sizeof(cfg.ports), v);
	/* Native group ids, or `none`; an id no group has is dropped and
	 * named (ki_groups_enter()), since a group is something extra and the
	 * system installs without it. */
	else if (!strcmp(k, "groups")) {
		set_words(k, cfg.groups, sizeof(cfg.groups), v);
		cfg.groups_set = 1;
	}
	else if (!strcmp(k, "reboot"))
		cfg.reboot_after = atoi(v);
	else if (!strcmp(k, "services")) {
		cfg.svc_off = 0;
		for (int i = 0; i < ki_nservices; i++) {
			const char *p = strstr(v, ki_services[i].name);
			if (!p)
				cfg.svc_off |= 1u << i;
		}
	} else
		return -1;
	return 0;
}

/* Standard input, whole, into `buf`. An answer longer than the buffer is
 * refused rather than read in part: a cut line is a key with half a value. */
static int read_stdin(char *buf, size_t cap)
{
	size_t n = 0;

	for (;;) {
		ssize_t r;

		if (n + 1 >= cap) {
			errno = EFBIG;
			return -1;
		}
		r = read(0, buf + n, cap - n - 1);
		if (r < 0 && errno == EINTR)
			continue;
		if (r < 0)
			return -1;
		if (r == 0)
			break;
		n += (size_t)r;
	}
	buf[n] = 0;
	return (int)n;
}

/* The most standard input carries: twice conf_save()'s buffer. */
#define CONF_STDIN_CAP 32768

int conf_load(const char *path)
{
	/* A file is read whole, however long: a fixed buffer would stop
	 * inside a line and hand set_kv() a key with half its value. */
	size_t len = 0;
	char *buf;

	if (!strcmp(path, "-")) {
		int rc;

		buf = kb_calloc(1, CONF_STDIN_CAP);
		rc = read_stdin(buf, CONF_STDIN_CAP);
		len = CONF_STDIN_CAP;
		if (rc < 0) {
			free(buf);
			return -1;
		}
	} else if (!(buf = kb_read_all(path, &len))) {
		return -1;
	}

	char *save = NULL;
	for (char *line = strtok_r(buf, "\n", &save); line;
	     line = strtok_r(NULL, "\n", &save)) {
		while (*line == ' ' || *line == '\t')
			line++;
		if (!*line || *line == '#')
			continue;
		char *eq = strchr(line, '=');
		if (!eq)
			continue;
		*eq = 0;
		char *k = line, *v = eq + 1;
		size_t n = strlen(k);
		while (n && (k[n - 1] == ' ' || k[n - 1] == '\t'))
			k[--n] = 0;
		while (*v == ' ' || *v == '\t')
			v++;
		n = strlen(v);
		while (n && (v[n - 1] == ' ' || v[n - 1] == '\r'))
			v[--n] = 0;
		/* Named, not refused: the key still does nothing, but an answer
		 * file whose key was misspelt or renamed otherwise installs the
		 * default for it with no sign that the line was never read. */
		if (set_kv(k, v) < 0)
			ki_answer_note("%s: unknown key '%s' ignored",
				       !strcmp(path, "-") ? "standard input"
							  : path, k);
	}
	/* The secrets leave the read copy: cfg holds the one copy crypt()
	 * and cryptsetup need. */
	explicit_bzero(buf, len);
	free(buf);
	return 0;
}

int conf_save(const char *path)
{
	/* Room for every key at its longest: `apps`, `groups` and `ports`
	 * alone take 10 KiB, and a file cut short loses its last keys. */
	char buf[16384], svc[256] = "";
	for (int i = 0; i < ki_nservices; i++) {
		if (cfg.svc_off & (1u << i))
			continue;
		if (svc[0])
			strncat(svc, " ", sizeof(svc) - strlen(svc) - 1);
		strncat(svc, ki_services[i].name, sizeof(svc) - strlen(svc) - 1);
	}

	snprintf(buf, sizeof(buf),
		 "# KDOS installer answer file\n"
		 "# kinstall --config <this file> [--unattended]\n"
		 "#\n"
		 "# Passwords are deliberately NOT written here — including the\n"
		 "# LUKS passphrase. Set them with password= / root_password= /\n"
		 "# luks_passphrase= yourself if you accept a plaintext credential\n"
		 "# on the medium this file lives on.\n"
		 "\n"
		 "keymap         = %s\n"
		 "xkb_layout     = %s\n"
		 "xkb_variant    = %s\n"
		 "timezone       = %s\n"
		 "timezone_label = %s\n"
		 "\n"
		 "disk           = %s\n"
		 "plan           = %s\n"
		 "esp            = %s\n"
		 "root           = %s\n"
		 "format_esp     = %d\n"
		 "fstype         = %s\n"
		 "swap           = %s\n"
		 "swap_mb        = %ld\n"
		 "luks           = %d\n"
		 "lvm            = %d\n"
		 "\n"
		 "hostname       = %s\n"
		 "oem            = %d\n"
		 "username       = %s\n"
		 "fullname       = %s\n"
		 "admin          = %d\n"
		 "root_locked    = %d\n"
		 "autologin      = %s\n"
		 "autologin_lock = %d\n"
		 "screen_reader  = %s\n"
		 "\n"
		 "theme          = %s\n"
		 "desk           = %s\n"
		 "alien_apps     = %d\n"
		 "apps           = %s\n"
		 "groups         = %s\n"
		 "ports          = %s\n"
		 "services       = %s\n"
		 "reboot         = %d\n",
		 cfg.keymap, cfg.xkb_layout, cfg.xkb_variant, cfg.tz,
		 cfg.tz_label,
		 cfg.disk,
		 cfg.plan == PLAN_REUSE ? "reuse"
		 : cfg.plan == PLAN_BESIDE ? "beside"
		 : cfg.plan == PLAN_REPAIR ? "repair"
		 : cfg.plan == PLAN_NONE ? "none"
					: cfg.plan == PLAN_MANUAL ? "manual" : "wipe",
		 cfg.part_esp, cfg.part_root, cfg.format_esp, cfg.fstype,
		 cfg.swap == SWAP_FILE ? "file"
				       : cfg.swap == SWAP_PART ? "partition" : "none",
		 cfg.swap_mb, cfg.luks, cfg.lvm,
		 cfg.hostname, cfg.oem, cfg.username, cfg.fullname,
		 cfg.user_wheel, cfg.root_locked,
		 cfg.autologin ? "yes" : "no", cfg.autologin_lock,
		 cfg.screen_reader ? "yes" : "no",
		 cfg.theme, cfg.desk, cfg.with_appbox, cfg.apps,
		 cfg.groups[0] ? cfg.groups : "none",
		 cfg.ports[0] ? cfg.ports : "none", svc,
		 cfg.reboot_after);

	return kb_write_file(path, buf);
}

/* ──────────────────────────────────────────────────────────────────────── */

/* A leading '-' is refused as well as a leading digit: useradd would take
 * the name for an option, and so would every tool handed it after that. */
int ki_name_ok(const char *s)
{
	if (!*s || isdigit((unsigned char)*s) || *s == '-' || strlen(s) > 32)
		return 0;
	for (const char *c = s; *c; c++)
		if (!islower((unsigned char)*c) && !isdigit((unsigned char)*c) &&
		    *c != '_' && *c != '-')
			return 0;
	return 1;
}

/* An RFC 1123 label: a dash may neither open nor close it, and the resolver
 * and hostname1 refuse a name where one does. */
int ki_host_ok(const char *s)
{
	size_t l = strlen(s);

	if (!l || *s == '-' || s[l - 1] == '-' || l > 63)
		return 0;
	for (const char *c = s; *c; c++)
		if (!isalnum((unsigned char)*c) && *c != '-')
			return 0;
	return 1;
}

/* One UTF-8 character at `c`: its length, or 0 for a byte that starts
 * none, a sequence cut short, an overlong form or a surrogate. */
static int utf8_char(const unsigned char *c)
{
	int n = *c < 0x80 ? 1 : *c >= 0xc2 && *c <= 0xdf ? 2
		: *c >= 0xe0 && *c <= 0xef ? 3 : *c >= 0xf0 && *c <= 0xf4 ? 4 : 0;

	for (int i = 1; i < n; i++)
		if ((c[i] & 0xc0) != 0x80)
			return 0;
	if ((n == 3 && *c == 0xe0 && c[1] < 0xa0) ||
	    (n == 3 && *c == 0xed && c[1] >= 0xa0) ||
	    (n == 4 && *c == 0xf0 && c[1] < 0x90) ||
	    (n == 4 && *c == 0xf4 && c[1] >= 0x90))
		return 0;
	return n;
}

/* The full name lands in passwd's fifth field, so a ':' would split the line
 * into one field too many and a control character would end it early; either
 * leaves an /etc/passwd that logs nobody in. Bytes that are not UTF-8 are
 * refused too: every program that shows the name reads the file as UTF-8. */
int ki_fullname_ok(const char *s)
{
	for (const unsigned char *c = (const unsigned char *)s; *c;) {
		int n = utf8_char(c);

		if (!n || *c == ':' || *c < 0x20 || *c == 0x7f)
			return 0;
		c += n;
	}
	return 1;
}

static int too_long(char *err, size_t n, const char *what, const char *v,
		    size_t max)
{
	if (strlen(v) <= max)
		return 0;
	snprintf(err, n, "%s is longer than %zu bytes — make it shorter", what,
		 max);
	return 1;
}

int ki_length_check(int which, char *err, size_t n)
{
	if (which & KI_LONG_DISK && cfg.luks &&
	    (too_long(err, n, "the passphrase", cfg.luks_pass, KI_SECRET_MAX) ||
	     too_long(err, n, "the passphrase", cfg.luks_pass2, KI_SECRET_MAX)))
		return 1;
	if (which & KI_LONG_PASSWORD &&
	    (too_long(err, n, "the password", cfg.userpass, KI_SECRET_MAX) ||
	     too_long(err, n, "the password", cfg.userpass2, KI_SECRET_MAX)))
		return 1;
	if (!(which & KI_LONG_ACCOUNT))
		return 0;
	if (too_long(err, n, "the host name", cfg.hostname, KI_HOSTNAME_MAX))
		return 1;
	if (!cfg.root_locked &&
	    (too_long(err, n, "root's password", cfg.rootpass, KI_SECRET_MAX) ||
	     too_long(err, n, "root's password", cfg.rootpass2, KI_SECRET_MAX)))
		return 1;
	if (cfg.oem)
		return 0;
	return too_long(err, n, "the user name", cfg.username,
			KI_USERNAME_MAX) ||
	       too_long(err, n, "the full name", cfg.fullname,
			KI_FULLNAME_MAX) ||
	       too_long(err, n, "the password", cfg.userpass, KI_SECRET_MAX) ||
	       too_long(err, n, "the password", cfg.userpass2, KI_SECRET_MAX);
}

/*
 * THE ZONE IS A PATH AND THE TZ STRING IS SHELL. The label names a file under
 * /usr/share/zoneinfo, so it is a zone name's characters and never `..`; the
 * TZ string is written between single quotes into a profile script every
 * login shell sources, root's included, so a quote or a line break in it
 * would be a command.
 */
static int tz_ok(const char *tz, const char *label)
{
	for (const unsigned char *c = (const unsigned char *)tz; *c; c++)
		if (*c == '\'' || *c < 0x20 || *c == 0x7f)
			return 0;
	if (label[0] == '/' || strstr(label, ".."))
		return 0;
	for (const char *c = label; *c; c++)
		if (!isalnum((unsigned char)*c) && !strchr("/_+-", *c))
			return 0;
	return 1;
}

/*
 * A NAME THE SYSTEM HOLDS IS NO NAME FOR A PERSON. The install renames the
 * live account in place, so a name /etc/passwd or /etc/group already holds
 * would leave two lines of it: musl's getpwnam takes the first, the system
 * account's locked password and nologin shell, and the person never logs in.
 * The set is every user and group of the live root the copy is made from
 * (ki_live_root()), every name the medium's /ports/accounts numbers (a
 * port installed later makes its account with useradd -r, which fails on a
 * name a person holds), and the names below, which tools treat as the
 * system's on any machine; the live account itself is left out, since it is
 * the one renamed.
 * Read once per process and sorted, so `--dump look` lists it in one order.
 */
static const char *const reserved_fixed[] = {
	"root", "bin", "daemon", "sys", "adm", "nobody", "messagebus",
	"sddm", "polkitd", "sshd", "plasma-setup",
};

#define RESERVED_MAX 1024

static char *reserved[RESERVED_MAX + 1];
static int nreserved = -1;

static void reserved_add(const char *name, size_t len)
{
	char n[64];

	if (!len || len >= sizeof(n) || nreserved >= RESERVED_MAX)
		return;
	memcpy(n, name, len);
	n[len] = '\0';
	if (!strcmp(n, KI_LIVE_USER))
		return;
	for (int i = 0; i < nreserved; i++)
		if (!strcmp(reserved[i], n))
			return;
	reserved[nreserved++] = kb_strdup(n);
}

/* The first field of each line of a colon-separated database, or with
 * `table` the second word of each `user` and `group` line of ports/accounts. */
static void reserved_read(const char *root, const char *rel, int table)
{
	char *path = kb_path_join(root, rel);
	char *text = kb_read_whole(path, NULL);
	char *save = NULL;

	free(path);
	if (!text)
		return;
	for (char *l = strtok_r(text, "\n", &save); l;
	     l = strtok_r(NULL, "\n", &save)) {
		if (table) {
			char kind[8], name[64];

			if (sscanf(l, "%7s %63s", kind, name) == 2 &&
			    (!strcmp(kind, "user") || !strcmp(kind, "group")))
				reserved_add(name, strlen(name));
		} else if (l[0] != '#') {
			reserved_add(l, strcspn(l, ":"));
		}
	}
	free(text);
}

static int reserved_cmp(const void *a, const void *b)
{
	return strcmp(*(char *const *)a, *(char *const *)b);
}

const char *ki_live_root(void)
{
	const char *root = getenv("KDOS_LIVE_ROOT");

	return root && *root ? root : "/";
}

const char *const *ki_reserved_names(void)
{
	const char *root = ki_live_root();

	if (nreserved >= 0)
		return (const char *const *)reserved;
	nreserved = 0;
	for (size_t i = 0;
	     i < sizeof(reserved_fixed) / sizeof(reserved_fixed[0]); i++)
		reserved_add(reserved_fixed[i], strlen(reserved_fixed[i]));
	reserved_read(root, "etc/passwd", 0);
	reserved_read(root, "etc/group", 0);
	reserved_read(root, "ports/accounts", 1);
	qsort(reserved, (size_t)nreserved, sizeof(reserved[0]), reserved_cmp);
	reserved[nreserved] = NULL;
	return (const char *const *)reserved;
}

int ki_name_reserved(const char *s)
{
	for (const char *const *r = ki_reserved_names(); *r; r++)
		if (!strcmp(s, *r))
			return 1;
	return 0;
}

int ki_answers_check(char *err, size_t n)
{
	if (cfg.plan == PLAN_REPAIR)
		return ki_repair_check(err, n);
	if (cfg.plan == PLAN_NONE) {
		snprintf(err, n, "the plan is none of wipe, beside, reuse, "
				 "manual and repair");
		return 1;
	}
	if (!cfg.disk[0]) {
		snprintf(err, n, "no target disk was named");
		return 1;
	}
	if (disk_cut) {
		snprintf(err, n, "the target disk's path is longer than %zu "
				 "bytes", sizeof(cfg.disk) - 1);
		return 1;
	}
	if (!kcol_find(cfg.theme)) {
		snprintf(err, n, "'%s' is not an accent", cfg.theme);
		return 1;
	}
	if (!ki_desk_ok(cfg.desk)) {
		snprintf(err, n, "'%s' is not a desk (kdos, dock or tiling)",
			 cfg.desk);
		return 1;
	}
	if ((cfg.xkb_layout[0] && !ki_xkb_word_ok(cfg.xkb_layout)) ||
	    (cfg.xkb_variant[0] && !ki_xkb_word_ok(cfg.xkb_variant))) {
		snprintf(err, n, "the keyboard layout holds a character XKB "
				 "does not name layouts with");
		return 1;
	}
	/* Before any rule that reads the values: a value over its limit was
	 * read short, and a rule passed on the short value says nothing true
	 * about the one the person gave. */
	if (ki_length_check(KI_LONG_ACCOUNT | KI_LONG_DISK, err, n))
		return 1;
	if (!ki_host_ok(cfg.hostname)) {
		snprintf(err, n, "a host name is letters a–z, digits and dashes, "
				 "and does not start or end with a dash");
		return 1;
	}
	if (!tz_ok(cfg.tz, cfg.tz_label)) {
		snprintf(err, n, "'%s' is not a time zone", cfg.tz_label);
		return 1;
	}
	if (cfg.luks && !cfg.luks_pass[0]) {
		snprintf(err, n, "the encrypted root has no passphrase");
		return 1;
	}
	if (cfg.luks && strcmp(cfg.luks_pass, cfg.luks_pass2)) {
		snprintf(err, n, "the two passphrases do not match");
		return 1;
	}
	/* THE PASSPHRASE IS TYPED AGAIN AT EVERY START, on the console map, and
	 * one it cannot type locks the machine for good: no recovery key
	 * exists. Installed only once whoever answers has said it can be.
	 * The refusal names the keymap and the layout and no character of the
	 * passphrase: it reaches the plan dump, the install log and the
	 * --events line, none of which may hold a secret. */
	if (cfg.luks && !cfg.luks_console_ack) {
		int r = ki_console_misses(cfg.luks_pass);

		if (r < 0) {
			snprintf(err, n, "the boot prompt types the passphrase "
					 "with the console keymap %s, which "
					 "cannot be matched to the layout %s; "
					 "set luks_console_ack once it can be "
					 "typed there",
				 ki_console_keymap(), cfg.xkb_layout);
			return 1;
		}
		if (r > 0) {
			snprintf(err, n, "the boot prompt's console keymap %s "
					 "types the passphrase differently from "
					 "the layout %s; choose one it types "
					 "alike, or set luks_console_ack once "
					 "it can be typed there",
				 ki_console_keymap(), cfg.xkb_layout);
			return 1;
		}
	}
	if (!ki_own_layout() && (!cfg.part_root[0] || !cfg.part_esp[0])) {
		snprintf(err, n, "the reuse plan names no %s",
			 cfg.part_root[0] ? "ESP" : "root");
		return 1;
	}
	if (cfg.swap != SWAP_NONE && cfg.swap_mb <= 0) {
		snprintf(err, n, "swap size must be greater than zero");
		return 1;
	}
	/* ROOT BEFORE THE ACCOUNT, OEM OR NOT: an unlocked root with no
	 * password would be hashed from the empty string, and the installed
	 * machine would open a root login to anybody at its console. */
	if (!cfg.root_locked && !cfg.rootpass[0]) {
		snprintf(err, n, "set a root password, or lock the account");
		return 1;
	}
	if (!cfg.root_locked && strcmp(cfg.rootpass, cfg.rootpass2)) {
		snprintf(err, n, "the two root passwords do not match");
		return 1;
	}
	if (cfg.oem) {
		if (cfg.autologin) {
			snprintf(err, n, "an OEM install has no account to "
					 "log in automatically");
			return 1;
		}
		return 0;
	}
	if (!ki_name_ok(cfg.username)) {
		snprintf(err, n, "'%s' cannot be a user name", cfg.username);
		return 1;
	}
	if (ki_name_reserved(cfg.username)) {
		snprintf(err, n, "%s belongs to the system — choose another "
				 "user name", cfg.username);
		return 1;
	}
	if (!ki_fullname_ok(cfg.fullname)) {
		snprintf(err, n, "a full name cannot hold ':', a control "
				 "character or bytes that are not UTF-8");
		return 1;
	}
	if (!cfg.userpass[0]) {
		snprintf(err, n, "set a password for %s", cfg.username);
		return 1;
	}
	if (strcmp(cfg.userpass, cfg.userpass2)) {
		snprintf(err, n, "the two passwords do not match");
		return 1;
	}
	if (!cfg.user_wheel && cfg.root_locked) {
		snprintf(err, n, "root is locked and %s is not an administrator "
				 "— nobody could ever gain privileges",
			 cfg.username);
		return 1;
	}
	/* AUTOLOGIN ONLY WHERE THE BOOT ALREADY ASKED WHO IT IS. The disk's
	 * passphrase is that question on an encrypted root; anywhere else an
	 * automatic login is a machine that opens for whoever switches it
	 * on, and the login screen is shown instead. */
	if (cfg.autologin && !cfg.luks) {
		snprintf(err, n, "automatic login is offered only on an "
				 "encrypted root");
		return 1;
	}
	return 0;
}

/* ──────────────────────────────────────────────────────────────────────── */

int ki_disk_check(const Disk *d, char *err, size_t n)
{
	unsigned long long need = ki_disk_need_bytes();

	if (d->is_boot_media) {
		snprintf(err, n, "%s is the medium this runs from", d->path);
		return 1;
	}
	if (d->is_boot_copy) {
		snprintf(err, n, "%s holds a copy of the medium this runs from",
			 d->path);
		return 1;
	}
	if (d->readonly) {
		snprintf(err, n, "%s is read-only", d->path);
		return 1;
	}
	/* WHOLE MiB, ROUNDED THE WAY THAT KEEPS THE TWO APART: the disk down
	 * and the need up, so a refused disk never reads as holding what it
	 * needs, which one-decimal gigabytes do within 100 MiB of each other. */
	if (ki_disk_bytes(d) < need) {
		snprintf(err, n, "%s holds %llu MiB; the install needs at least "
				 "%llu MiB",
			 d->path, ki_disk_bytes(d) >> 20,
			 (need + (1ULL << 20) - 1) >> 20);
		return 1;
	}
	return 0;
}

/* A partition of any disk the probe saw, by its node. */
static const Part *part_by_path(const char *path)
{
	for (int i = 0; i < ki_ndisk; i++)
		for (int k = 0; k < ki_disk[i].nparts; k++)
			if (!strcmp(ki_disk[i].part[k].path, path))
				return &ki_disk[i].part[k];
	return NULL;
}

/*
 * THE REUSE PLAN'S TWO CHOICES. Each rule is one the install would otherwise
 * break after the point of no return: mkfs on the BIOS boot partition leaves
 * a disk that no longer starts on legacy BIOS, mkfs on a physical volume or
 * on a held device fails (or, on a PV it did not fail on, destroys a volume
 * group), a partition whose node is remapped (Ventoy's boot partition, whose
 * node is the ISO's mapping) is formatted or mounted as the device behind
 * it, and a root smaller than the install fails part way through the copy.
 */
static int reuse_check(char *err, size_t n)
{
	const Part *esp, *rp;
	const Lv *l;
	unsigned long long sectors;
	unsigned long long need;
	const char *fstype;
	int held;

	if (!strcmp(cfg.part_esp, cfg.part_root)) {
		snprintf(err, n, "the ESP and root cannot be the same partition");
		return 1;
	}
	esp = part_by_path(cfg.part_esp);
	if (!esp) {
		snprintf(err, n, "%s is not a partition on this machine",
			 cfg.part_esp);
		return 1;
	}
	if (esp->is_bios_boot) {
		snprintf(err, n, "%s is the BIOS boot partition — pick the EFI "
				 "system partition", esp->path);
		return 1;
	}
	if (esp->held) {
		snprintf(err, n, "%s is in use by an open container or volume "
				 "group — it cannot be the ESP", esp->path);
		return 1;
	}
	if (esp->remap[0]) {
		snprintf(err, n, "%s is mapped to %s — it cannot be written",
			 esp->path, esp->remap);
		return 1;
	}
	if (!cfg.format_esp && strcmp(esp->fstype, "vfat")) {
		snprintf(err, n, "%s holds no FAT filesystem — format it, or "
				 "pick the EFI system partition", esp->path);
		return 1;
	}

	l = lv_by_path(cfg.part_root);
	rp = l ? NULL : part_by_path(cfg.part_root);
	if (l) {
		sectors = l->sectors;
		fstype = l->fstype;
		held = l->held;
	} else if (rp) {
		if (rp->is_bios_boot) {
			snprintf(err, n, "%s is the BIOS boot partition — pick "
					 "another root", rp->path);
			return 1;
		}
		if (rp->is_esp) {
			snprintf(err, n, "%s is an EFI system partition — pick "
					 "another root", rp->path);
			return 1;
		}
		if (rp->remap[0]) {
			snprintf(err, n, "%s is mapped to %s — it cannot be "
					 "written", rp->path, rp->remap);
			return 1;
		}
		sectors = rp->sectors;
		fstype = rp->fstype;
		held = rp->held;
	} else {
		snprintf(err, n, "%s is not a partition or logical volume on "
				 "this machine", cfg.part_root);
		return 1;
	}
	if (!strcmp(fstype, "LVM2_member")) {
		snprintf(err, n, "%s is an LVM physical volume — pick one of its "
				 "logical volumes as the root", cfg.part_root);
		return 1;
	}
	if (held) {
		snprintf(err, n, "%s is in use by an open container or volume "
				 "group — close it first", cfg.part_root);
		return 1;
	}
	/* Partition and volume sizes are in /sys's 512-byte units. The swap
	 * file is made in this root after the copy, so it is counted here or
	 * it is what runs the root out of space, and KI_ROOT_FREE_MB is kept
	 * free beside both. */
	need = ki_root_need_bytes();
	if (cfg.swap == SWAP_FILE && cfg.swap_mb > 0)
		need += (unsigned long long)cfg.swap_mb << 20;
	if (sectors * 512ULL < need) {
		snprintf(err, n, "%s holds %llu MiB, smaller than the %llu MiB "
				 "this install%s needs with %llu MiB left free",
			 cfg.part_root, (sectors * 512ULL) >> 20,
			 (need + (1ULL << 20) - 1) >> 20,
			 cfg.swap == SWAP_FILE && cfg.swap_mb > 0
				 ? " and its swap file"
				 : "",
			 KI_ROOT_FREE_MB);
		return 1;
	}
	/* A disk that could not start on this machine is refused before the
	 * root is formatted. On UEFI it is a note: the disk still starts. */
	if (!ki_sys.uefi && ki_bios_boot_part() < 0) {
		snprintf(err, n, "this machine starts in legacy BIOS mode and %s "
				 "has no BIOS boot partition — add a 1 MiB one, or "
				 "erase the disk",
			 cfg.disk);
		return 1;
	}
	return 0;
}

/*
 * THE SWAP BESIDE ONE ROOT. On the A/B layout ki_ab() has already counted the
 * swap volume; beside one root the swap partition is carved out of the disk
 * and the swap file is made in the root after the copy, so either takes room
 * ki_disk_check() never counted, and a disk that holds the install alone is
 * erased and then runs out of space. The rule is ki_disk_check()'s with the
 * swap added, and the volume metadata when the root is on LVM or inside
 * LUKS. The refusal names the largest multiple of KI_SWAP_MIN_MB that fits,
 * which still leaves the root KI_ROOT_FREE_MB free, so the size it advises is
 * one the graphical field can hold; with less room than KI_SWAP_MIN_MB it
 * says to choose no swap.
 */
static int swap_fit_check(const Disk *d, char *err, size_t n)
{
	unsigned long long disk = layout_bytes(d), swp, need, room;

	if (!ki_own_layout() || ki_ab() || cfg.swap == SWAP_NONE ||
	    cfg.swap_mb <= 0)
		return 0;
	swp = (unsigned long long)cfg.swap_mb << 20;
	need = ki_disk_need_bytes() +
	       (cfg.lvm || cfg.luks ? KI_VOLUME_META_MB << 20 : 0);
	if (disk >= need + swp)
		return 0;
	room = disk > need ? (disk - need) >> 20 : 0;
	room -= room % KI_SWAP_MIN_MB;
	if (room)
		snprintf(err, n, "a %ld MiB swap does not fit beside the install "
				 "on %s: make it at most %llu MiB, or none",
			 cfg.swap_mb, d->path, room);
	else
		snprintf(err, n, "a %ld MiB swap does not fit beside the install "
				 "on %s: choose no swap",
			 cfg.swap_mb, d->path);
	return 1;
}

long long ki_root_free_bytes(void)
{
	unsigned long long size, take = ki_need_bytes();
	const Part *rp;
	const Lv *l;

	if (ki_own_layout()) {
		if (ki_ab() || !disk_by_path(cfg.disk))
			return -1;
		size = ki_wipe_root_bytes();
		if (cfg.lvm || cfg.luks)
			size = size > KI_VOLUME_META_MB << 20
				       ? size - (KI_VOLUME_META_MB << 20)
				       : 0;
	} else {
		l = lv_by_path(cfg.part_root);
		rp = l ? NULL : part_by_path(cfg.part_root);
		if (!l && !rp)
			return -1;
		size = (l ? l->sectors : rp->sectors) * 512ULL;
	}
	if (cfg.swap == SWAP_FILE && cfg.swap_mb > 0)
		take += (unsigned long long)cfg.swap_mb << 20;
	return size > take ? (long long)(size - take) : 0;
}

/* The part of the target the beside plan adds its own rules to. The room is
 * asked last, so a disk that could not take KDOS at any size says that
 * rather than sending the person to shrink something first. */
int ki_beside_check(const Disk *d, char *err, size_t n)
{
	unsigned long long need = ki_disk_need_bytes();

	if (!ki_sys.uefi) {
		snprintf(err, n, "this machine started in legacy BIOS mode, and "
				 "KDOS is added beside another system only on "
				 "UEFI — start the medium in UEFI mode");
		return 1;
	}
	if (d->gap_why[0]) {
		snprintf(err, n, "%s %s", d->path, d->gap_why);
		return 1;
	}
	if (d->gap_sectors * 512ULL < need) {
		snprintf(err, n, "the largest unallocated space on %s is %llu "
				 "MiB; the install needs at least %llu MiB",
			 d->path, d->gap_sectors >> 11,
			 (need + (1ULL << 20) - 1) >> 20);
		return 1;
	}
	return 0;
}

int ki_swap_check(char *err, size_t n)
{
	Disk *d = disk_by_path(cfg.disk);

	return d && swap_fit_check(d, err, n);
}

int ki_target_check(char *err, size_t n)
{
	Disk *d = disk_by_path(cfg.disk);

	if (!d) {
		snprintf(err, n, "%s is not a disk on this machine", cfg.disk);
		return 1;
	}
	if (ki_disk_check(d, err, n))
		return 1;
	/* NO PLAIN SWAP BESIDE AN ENCRYPTED ROOT. Beside one root a swap
	 * partition is a partition of its own, outside the LUKS container,
	 * and the memory paged out to it, the open container's key and every
	 * secret a program held among it, stays on the disk unencrypted. On
	 * the A/B layout the swap is a volume inside the container, and a
	 * swap file sits in the encrypted root. */
	if (cfg.plan == PLAN_BESIDE && ki_beside_check(d, err, n))
		return 1;
	if (ki_own_layout() && cfg.luks && ki_wipe_part_swap()) {
		snprintf(err, n, "an encrypted root cannot have a swap partition "
				 "outside it, where memory is written unencrypted "
				 "— choose a swap file, or none");
		return 1;
	}
	if (cfg.luks && !kb_have_prog("cryptsetup")) {
		snprintf(err, n, "this image has no cryptsetup — it cannot "
				 "create an encrypted root");
		return 1;
	}
	if (cfg.plan == PLAN_REUSE)
		return reuse_check(err, n);
	if (swap_fit_check(d, err, n))
		return 1;
	if (ki_own_layout() && cfg.lvm) {
		if (!kb_have_prog("lvm")) {
			snprintf(err, n, "this image has no lvm — it cannot put "
					 "the root on LVM");
			return 1;
		}
		/* THE GROUP NAME IS FIXED, so one of that name with a physical
		 * volume off the target disk stops vgcreate after this disk
		 * was erased. One wholly on the target is erased with it.
		 * Unticking Two system slots turns LVM off, which ends the
		 * clash on any disk; a disk too small for a second slot still
		 * shows the box, and there the remedy does not promise one. */
		if (cfg.plan == PLAN_BESIDE && ki_vg_off_disk(KI_VG, "")) {
			snprintf(err, n, "a volume group named " KI_VG " is "
					 "already on this machine, from "
					 "another KDOS — rename it with "
					 "vgrename, or untick Two system slots");
			return 1;
		}
		if (cfg.plan == PLAN_WIPE && ki_vg_off_disk(KI_VG, d->name)) {
			snprintf(err, n, "a volume group named " KI_VG " is "
					 "already on another disk — rename it "
					 "with vgrename, or untick Two system "
					 "slots%s",
				 ki_ab() ? "" : ", which puts no volume group "
						"on this disk");
			return 1;
		}
	}
	return 0;
}
