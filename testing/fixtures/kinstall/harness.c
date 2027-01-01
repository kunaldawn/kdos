/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kinstall-core under test, with no disk and no root
 *
 *   harness ab <disk-GiB> <payload-KiB> <store-KiB> <swap-MiB> [lvm]
 *       the A/B decision for an erase plan on a disk of that size:
 *       `ab=<0|1> slot=<MiB> swap=<MiB> part_swap=<n> part_root=<n>`
 *   harness write <answers> <root>
 *       the login, look, screen-reader, keyboard and formats writers into
 *       a fixture root
 *   harness zone <zoneinfo> <zone>
 *       the country ki_zone_country gives <zone>, and exit 0; exit 1 with
 *       nothing printed for none
 *   harness seed <answers> <root> <home> <kdos>
 *       the Theme step's account run into <root><home>, with <kdos> as the
 *       program: its output, then `rc=<exit status>`
 *   harness xkb <share> <layout> [<variant>]
 *       the console keymap nearest a layout, out of <share>/keymaps
 *   harness keyname <name>
 *       exit 0 when <name> may go in EFI/kdos/keymap, 1 when it may not
 *   harness check <answers>
 *       ki_answers_check's verdict: `ok`, or the refusal
 *   harness rootcmd <answers> <cmd>
 *       how the Packs and Firmware warnings name <cmd> to the account
 *   harness walk <root>
 *       slot B's walk of an installed tree: `kb=<KiB> links=<bytes>
 *       ok=<profile made>`, or exit 1 when <root> could not be walked
 *   harness target <disk-MiB> <payload-KiB> <answers>
 *       ki_target_check's verdict for the answers on a disk of that size,
 *       which the answers' `disk =` is pointed at: `ok`, or the refusal
 *   harness swap <disk-MiB> <payload-KiB> <answers>
 *       ki_swap_check's verdict alone, as --dump plan's `swap_problem`
 *   harness rootfree <disk-MiB> <payload-KiB> <answers>
 *       what the one root keeps free after the install, in MiB, and
 *       whether the Summary warns of it: `free=<MiB> low=<0|1>`, or
 *       `free=none` on the A/B layout
 *   harness copy <total-bytes> [<link-bytes> [<tree>]] < stream
 *       the Copy step's note for each `<seconds> <rsync progress2 line>`
 *       of the stream, one line each; <link-bytes> of rsync's total are
 *       hard-link names it never copies, and <tree> (live-tree.txt's
 *       format) says where in the list the cost lies; a `# prof` line
 *       in the stream, as KINSTALL_COPY_TRACE writes, says it instead,
 *       and a `# <copy> total=<bytes> links=<bytes>` line starts a new
 *       copy of those figures, printing `# <copy>` before its notes, so a
 *       trace of several copies replays each in turn
 *   harness disksig <path>
 *       the whole-device signature of a disk image with no partitions:
 *       `fstype=<type> vg=<group>`
 *   harness stick <image> [<fstype>]
 *       a written stick's image as the probe lists it, its partitions
 *       out of the image's MBR, the first holding <fstype> when named:
 *       `contents=<what the Summary names>`,
 *       then `--dump probe`'s text
 *   harness remap <image> <root> <node-maj:min> <sys-maj:min> [<answers>]
 *       a stick whose first partition's node is <image> itself, its
 *       device number <node-maj:min> and sysfs's <sys-maj:min>, with
 *       <root> standing for / under ki_part_facts and <image> its
 *       disk: `remap=<remap> fstype=<type> label=<label>`,
 *       `contents=<what the Summary names>`, then `--dump probe`'s text;
 *       with <answers>, a reuse plan's verdict on a disk large enough for
 *       the install instead: `ok`, or the refusal
 *   harness medium <cmdline> <mounted-image> <other-image> [<root>]
 *       two disks, fixture0 the mounted medium and fixture1, after
 *       ki_mark_boot_copies has read <cmdline> with <root> standing for /
 *       under sysfs and udev's records: ki_disk_check's verdict on the
 *       second (`ok`, or the refusal), then `--dump probe`'s text and JSON
 *   harness udevmodel <udev-data-file> <sysfs-model>
 *       the model the probe shows for a disk whose sysfs model is
 *       <sysfs-model> and whose udev record is the file
 *   harness clash <root> <old-name> <new-name>
 *       the database under <root> the Accounts step refuses renaming
 *       <old-name> onto, `/etc/passwd` or `/etc/group`, or `none`
 *   harness repair <root-a> <root-b> <esp> <answers>
 *       what a repair reads of two slots' trees (`-` for a slot with no
 *       volume; their UUIDs are uuid-a and uuid-b) and of an ESP's: which
 *       hold a system, the one repaired, its settings and accounts; whether
 *       the boot state and the menu there start it; the answers' verdict
 *   harness repairesp <fstab-uuid> <E|D><path>:<fstype>:<uuid>...
 *       the partition a repair takes for the ESP, E marking one the table
 *       says is an ESP and `-` a filesystem that is gone: `esp=<path>
 *       format=<0|1>`, or the refusal
 *       An `O` for the first letter puts an ESP on another disk, listed
 *       before the system's own.
 *   harness repairblank <file>
 *       `1` for a device a repair may format, all zeros at its start
 *   harness repairshadow <root> <user> <hash>
 *   harness repairfstab <root> <uuid>
 *       the account's hash in <root>/etc/shadow, or the /boot/efi line in
 *       <root>/etc/fstab: `1` written, `0` not there, `-1` an error
 *   harness repairunsave <esp directory>
 *       drops the hibernated session noted on it: `1`, or `0` for none
 *   harness reserved
 *       the user names the answers check refuses, one per line, read as
 *       kinstall reads them ($KDOS_LIVE_ROOT for /)
 *   harness copyfile <src> <dst>
 *       ki_copy_file, as the Bootloader step places a file on the ESP:
 *       exit 0 for a whole copy, 1 when it reports a failure
 *   harness nvram <by-partuuid-dir> <esp> < listing
 *       the boot numbers the Bootloader step deletes from an efibootmgr
 *       listing before it creates the KDOS entry for <esp>, one per line
 *   harness reinstall
 *       a disk as a two-slot install leaves it (ESP, BIOS boot, an LVM
 *       physical volume of group kdos): its contents as the Summary names
 *       them, then the probe's JSON for it
 *   harness beside <image> <sector-bytes> <payload-KiB> <answers> <verb>
 *       a disk image as the probe lists a disk, its partitions out of its
 *       own GPT, on a UEFI machine (KI_HARNESS_BIOS set: a legacy one):
 *       `plan` prints the free space, what the disk holds, the target
 *       check's verdict and the partitions sfdisk is asked to add; `write`
 *       adds them, `undo` adds them and removes them again as a failed
 *       install does, `retry` adds them twice as Retry does, each `ok`
 *       or the refusal;
 *       `onto:<image>` probes the first image and writes the second, a
 *       disk that changed after it was looked at; `probe` is `--dump
 *       probe`'s JSON for it
 *   harness packs <answers> <root> [<timeout-s>]
 *       the Packs and Firmware steps into <root>, run by whatever `kdos`
 *       is first on PATH: the child's protocol lines (`W…`, `L…`, `D`),
 *       one per line; <timeout-s> is how long a command may print nothing
 *   harness resolve <answers> [text]
 *       `--dump resolve` for the answers, JSON or with `text` the text
 *       form, its dry runs made by whatever `kdos` is first on PATH
 *   harness probe <answers>
 *       `--dump probe --json` for the answers, the payload handed on as
 *       1 GiB so nothing is walked; run as root, the index fetch it starts
 *       is made by whatever `kdos` is first on PATH
 *   harness rsync <program> [<arg>…]
 *       the Copy step's reader over <program>'s output: its `P` and `N`
 *       lines, and the program's exit status as the harness's own
 *
 * The writers are what an install runs against its target, so a fixture
 * directory with the image's files in it stands in for the target here, and
 * a wrong file is caught on the host rather than on a rig install.
 * ---------------------------------
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "kinstall-core.h"

static void say(const char *line)
{
	printf("%s\n", line);
}

/* Each run's HOME and output, so a case can see which homes the Theme step
 * wrote; its exit is the program's. */
static int seed_run(const KbArgv *a)
{
	KbBuf out = { 0 };
	int rc;

	printf("run %s\n", a->v[3]);
	rc = kb_run_capture_buf(a, &out);
	if (out.n)
		fwrite(out.p, 1, out.n, stdout);
	printf("\nrc=%d\n", rc);
	kb_buf_free(&out);
	return rc;
}

/* One probed disk of `sectors`, as the probe would leave it. */
static void fixture_disk(unsigned long long sectors)
{
	Disk *d = &ki_disk[0];

	memset(d, 0, sizeof(*d));
	kb_strlcpy(d->path, "/dev/fixture0", sizeof(d->path));
	kb_strlcpy(d->name, "fixture0", sizeof(d->name));
	d->sector_size = 512;
	d->sectors = sectors;
	ki_ndisk = 1;
	kb_strlcpy(cfg.disk, d->path, sizeof(cfg.disk));
}

int main(int argc, char **argv)
{
	char err[256];

	conf_defaults();
	if (argc == 5 && !strcmp(argv[1], "target")) {
		if (conf_load(argv[4]) < 0)
			return 2;
		fixture_disk(strtoull(argv[2], NULL, 10) * 2048);
		ki_sys.payload_kb = strtoull(argv[3], NULL, 10);
		if (ki_target_check(err, sizeof(err))) {
			printf("%s\n", err);
			return 1;
		}
		printf("ok\n");
		return 0;
	}
	if (argc == 5 && !strcmp(argv[1], "swap")) {
		if (conf_load(argv[4]) < 0)
			return 2;
		fixture_disk(strtoull(argv[2], NULL, 10) * 2048);
		ki_sys.payload_kb = strtoull(argv[3], NULL, 10);
		if (ki_swap_check(err, sizeof(err))) {
			printf("%s\n", err);
			return 1;
		}
		printf("ok\n");
		return 0;
	}
	if (argc == 5 && !strcmp(argv[1], "rootfree")) {
		long long f;

		if (conf_load(argv[4]) < 0)
			return 2;
		fixture_disk(strtoull(argv[2], NULL, 10) * 2048);
		ki_sys.payload_kb = strtoull(argv[3], NULL, 10);
		f = ki_root_free_bytes();
		if (f < 0)
			printf("free=none\n");
		else
			printf("free=%lld low=%d\n", f >> 20,
			       (unsigned long long)f < KI_ROOT_LOW_BYTES);
		return 0;
	}
	if (argc >= 6 && !strcmp(argv[1], "ab")) {
		fixture_disk(strtoull(argv[2], NULL, 10) * 1024 * 1024 * 2);
		ki_sys.payload_kb = strtoull(argv[3], NULL, 10);
		ki_sys.appbox_kb = strtoull(argv[4], NULL, 10);
		cfg.swap_mb = atol(argv[5]);
		cfg.swap = cfg.swap_mb ? SWAP_PART : SWAP_NONE;
		cfg.lvm = argc < 7 || atoi(argv[6]);
		printf("ab=%d slot=%llu swap=%llu part_swap=%d part_root=%d\n",
		       ki_ab(), ki_slot_mb(), ki_swap_lv_mb(),
		       ki_wipe_part_swap(), ki_wipe_part_root());
		return 0;
	}
	if (argc == 4 && !strcmp(argv[1], "write")) {
		if (conf_load(argv[2]) < 0) {
			fprintf(stderr, "harness: cannot read %s\n", argv[2]);
			return 2;
		}
		ki_log_hook = say;
		if (ki_write_keyboard(argv[3], err, sizeof(err)) ||
		    ki_write_formats(argv[3], err, sizeof(err)) ||
		    ki_write_login(argv[3], err, sizeof(err)) ||
		    ki_write_look(argv[3], err, sizeof(err)) ||
		    ki_write_screen_reader(argv[3], err, sizeof(err))) {
			fprintf(stderr, "harness: %s\n", err);
			return 1;
		}
		return 0;
	}
	if (argc == 4 && !strcmp(argv[1], "zone")) {
		char cc[3];

		if (!ki_zone_country(argv[2], argv[3], cc))
			return 1;
		printf("%s\n", cc);
		return 0;
	}
	if (argc == 5 && !strcmp(argv[1], "seed")) {
		int bad;

		if (conf_load(argv[2]) < 0) {
			fprintf(stderr, "harness: cannot read %s\n", argv[2]);
			return 2;
		}
		ki_log_hook = say;
		bad = ki_seed_accent(argv[3], argv[4], seed_run);
		printf("failed=%d\n", bad);
		return 0;
	}
	if ((argc == 4 || argc == 5) && !strcmp(argv[1], "xkb")) {
		char out[64];

		ki_xkb_to_vt(argv[2], argv[3], argc == 5 ? argv[4] : "", out,
			     sizeof(out));
		printf("%s\n", out);
		return 0;
	}
	if (argc == 3 && !strcmp(argv[1], "keyname"))
		return ki_keymap_name_ok(argv[2]) ? 0 : 1;
	if (argc >= 3 && argc <= 5 && !strcmp(argv[1], "copy")) {
		/* Room for a `# prof` line's 130 figures. */
		char line[2048], note[128], what[64];
		int traced = 0;
		unsigned long long total = strtoull(argv[2], NULL, 10);
		unsigned long long links =
			argc >= 4 ? strtoull(argv[3], NULL, 10) : 0;
		KiCopyFiles files = { 0 };
		KiCopyProfile prof = { 0 };
		int ticks = getenv("KI_HARNESS_TICKS") != NULL;

		/* Each run's directories, then its files, then its later
		 * names and links, as the selftest's stream lays them out. */
		if (argc == 5) {
			FILE *f = fopen(argv[4], "r");
			unsigned char *kind = NULL;
			size_t nk = 0, cap = 0;
			unsigned long r[4];

			if (!f)
				return 2;
			while (fgets(line, sizeof(line), f)) {
				if (line[0] == '#' ||
				    sscanf(line, "%lu %lu %lu %lu", &r[0], &r[1],
					   &r[2], &r[3]) != 4)
					continue;
				if (nk + r[0] + r[1] + r[2] + r[3] > cap) {
					cap = 2 * cap + r[0] + r[1] + r[2] + r[3];
					kind = realloc(kind, cap);
					if (!kind)
						return 2;
				}
				memset(kind + nk, KI_ENT_OTHER, r[3]);
				nk += r[3];
				memset(kind + nk, KI_ENT_FILE, r[0]);
				nk += r[0];
				memset(kind + nk, KI_ENT_OTHER, r[1] + r[2]);
				nk += r[1] + r[2];
			}
			fclose(f);
			ki_copy_profile(&prof, kind, nk, 1);
			free(kind);
		}

		while (fgets(line, sizeof(line), stdin)) {
			char *rest;
			double el, frac;

			line[strcspn(line, "\n")] = 0;
			/* A KINSTALL_COPY_TRACE copy header: a new copy, of
			 * the figures it names, with nothing carried over
			 * from the one before; the marker it prints splits
			 * the notes by copy. */
			if (sscanf(line, "# %63s total=%llu links=%llu", what,
				   &total, &links) == 3) {
				memset(&files, 0, sizeof(files));
				if (traced) {
					memset(&prof, 0, sizeof(prof));
					argc = 4;
				}
				printf("# %s\n", what);
				continue;
			}
			/* A KINSTALL_COPY_TRACE profile line: the walk's own
			 * profile, which stands in for <tree>. */
			if (!strncmp(line, "# prof ", 7)) {
				char *p = line + 7, *e;

				memset(&prof, 0, sizeof(prof));
				prof.per_entry = strtod(p, &e);
				for (int i = 0; i <= KI_COPY_PROF && e != p; i++)
					prof.at[i] = strtof(p = e, &e);
				prof.ok = e != p;
				argc = 5;
				traced = 1;
				continue;
			}
			el = strtod(line, &rest);
			while (*rest == ' ')
				rest++;
			/* KI_HARNESS_TICKS set: the ticks the installer's
			 * reader gives each KI_COPY_TICK_S with no line, as
			 * `@<seconds> <note>`. */
			for (double tk = files.shown_el + KI_COPY_TICK_S;
			     ticks && files.shown_ok && tk < el;
			     tk += KI_COPY_TICK_S) {
				if (!ki_copy_tick(tk, total, links, &files, &frac,
						  note, sizeof(note)))
					break;
				printf("@%.3f %s\n", tk, note);
				tk = files.shown_el;
			}
			if (ki_copy_note(rest, el, total, links,
					 argc == 5 ? &prof : NULL, &files,
					 &frac, note, sizeof(note)))
				printf("%s\n", note);
		}
		return 0;
	}
	if (argc == 3 && !strcmp(argv[1], "disksig")) {
		Disk d;

		memset(&d, 0, sizeof(d));
		kb_strlcpy(d.path, argv[2], sizeof(d.path));
		kb_strlcpy(d.name, kb_basename(argv[2]), sizeof(d.name));
		ki_disk_signature(&d);
		printf("fstype=%s vg=%s\n", d.fstype, d.vg);
		return 0;
	}
	/* stick <image> [<fstype>]: the image as the probe lists a written
	 * stick, its partitions out of the MBR as sysfs would give them, the
	 * first holding <fstype> when one is named, then what the Summary
	 * names and the probe's text dump. */
	if ((argc == 3 || argc == 4) && !strcmp(argv[1], "stick")) {
		unsigned char mbr[512];
		char what[512];
		FILE *f = fopen(argv[2], "rb");
		Disk *d;

		if (!f || fread(mbr, 1, sizeof(mbr), f) != sizeof(mbr)) {
			fprintf(stderr, "harness: cannot read %s\n", argv[2]);
			return 1;
		}
		fseek(f, 0, SEEK_END);
		fixture_disk((unsigned long long)ftell(f) / 512);
		fclose(f);
		d = &ki_disk[0];
		kb_strlcpy(d->path, argv[2], sizeof(d->path));
		for (int e = 0; e < 4; e++) {
			const unsigned char *m = mbr + 446 + 16 * e;
			Part *p = &d->part[d->nparts];

			if (!m[4])
				continue;
			memset(p, 0, sizeof(*p));
			snprintf(p->path, sizeof(p->path), "/dev/fixture0p%d", e + 1);
			p->start = (unsigned long long)m[8] | (unsigned long long)m[9] << 8 |
				   (unsigned long long)m[10] << 16 | (unsigned long long)m[11] << 24;
			p->sectors = (unsigned long long)m[12] | (unsigned long long)m[13] << 8 |
				     (unsigned long long)m[14] << 16 | (unsigned long long)m[15] << 24;
			if (argc == 4 && !d->nparts)
				kb_strlcpy(p->fstype, argv[3], sizeof(p->fstype));
			d->nparts++;
		}
		ki_disk_table(d);
		ki_disk_signature(d);
		kb_strlcpy(ki_sys.cpu, "Fixture CPU", sizeof(ki_sys.cpu));
		ki_sys.cores = 8;
		ki_disk_contents(d, 0, what, sizeof(what));
		printf("contents=%s\n", what);
		ki_dump_probe_text();
		return 0;
	}
	if ((argc == 6 || argc == 7) && !strcmp(argv[1], "remap")) {
		unsigned char mbr[512];
		char what[512];
		FILE *f = fopen(argv[2], "rb");
		Disk *d;

		if (!f || fread(mbr, 1, sizeof(mbr), f) != sizeof(mbr)) {
			fprintf(stderr, "harness: cannot read %s\n", argv[2]);
			return 1;
		}
		fseek(f, 0, SEEK_END);
		fixture_disk((unsigned long long)ftell(f) / 512);
		fclose(f);
		d = &ki_disk[0];
		kb_strlcpy(d->path, argv[2], sizeof(d->path));
		for (int e = 0; e < 4; e++) {
			const unsigned char *m = mbr + 446 + 16 * e;
			Part *p = &d->part[d->nparts];

			if (!m[4])
				continue;
			memset(p, 0, sizeof(*p));
			snprintf(p->path, sizeof(p->path), "/dev/fixture0p%d", e + 1);
			if (!d->nparts)
				kb_strlcpy(p->path, argv[2], sizeof(p->path));
			p->start = (unsigned long long)m[8] | (unsigned long long)m[9] << 8 |
				   (unsigned long long)m[10] << 16 | (unsigned long long)m[11] << 24;
			p->sectors = (unsigned long long)m[12] | (unsigned long long)m[13] << 8 |
				     (unsigned long long)m[14] << 16 | (unsigned long long)m[15] << 24;
			if (!d->nparts)
				ki_part_facts(p, argv[4], argv[5], argv[3],
					      argv[2]);
			d->nparts++;
		}
		ki_disk_table(d);
		if (argc == 7) {
			if (conf_load(argv[6]) < 0)
				return 2;
			kb_strlcpy(cfg.disk, d->path, sizeof(cfg.disk));
			d->sectors = 64ULL << 21;
			if (ki_target_check(err, sizeof(err))) {
				printf("%s\n", err);
				return 1;
			}
			printf("ok\n");
			return 0;
		}
		printf("remap=%s fstype=%s label=%s\n", d->part[0].remap,
		       d->part[0].fstype, d->part[0].label);
		ki_disk_contents(d, 0, what, sizeof(what));
		printf("contents=%s\n", what);
		ki_dump_probe_text();
		return 0;
	}
	if ((argc == 5 || argc == 6) && !strcmp(argv[1], "medium")) {
		fixture_disk(64ULL << 21);
		ki_disk[1] = ki_disk[0];
		kb_strlcpy(ki_disk[0].path, argv[3], sizeof(ki_disk[0].path));
		kb_strlcpy(ki_disk[1].path, argv[4], sizeof(ki_disk[1].path));
		kb_strlcpy(ki_disk[1].name, "fixture1", sizeof(ki_disk[1].name));
		ki_disk[0].is_boot_media = 1;
		ki_ndisk = 2;
		ki_mark_boot_copies(argv[2], argc == 6 ? argv[5] : "");
		if (ki_disk_check(&ki_disk[1], err, sizeof(err)))
			printf("%s\n", err);
		else
			printf("ok\n");
		ki_dump_probe_text();
		ki_dump_probe_json();
		return 0;
	}
	if (argc == 6 && !strcmp(argv[1], "repair")) {
		KiFound *f = &ki_found[0];
		char why[256];
		int active = -1, ok;

		if (conf_load(argv[5]) < 0)
			return 2;
		for (int i = 0; i < 2; i++) {
			if (!strcmp(argv[2 + i], "-"))
				continue;
			snprintf(f->root[i], sizeof(f->root[i]),
				 "/dev/kdos/root_%c", 'a' + i);
			snprintf(f->uuid[i], sizeof(f->uuid[i]), "uuid-%c",
				 'a' + i);
			ki_found_read(argv[2 + i], f, i);
		}
		ki_nfound = f->ready[0] || f->ready[1];
		printf("ready=%d%d slot=%c host=%s keymap=%s accent=%s esp=%s "
		       "users=", f->ready[0], f->ready[1],
		       'a' + ki_repair_slot(f), f->host, f->keymap, f->accent,
		       f->esp_uuid);
		for (int i = 0; i < f->nuser; i++)
			printf("%s%s", i ? "," : "", f->user[i]);
		ok = ki_repair_state(argv[4], f, &active);
		printf("\nstate=%d active=%c menu=%d\n", ok,
		       ok ? 'a' + active : '-', ki_repair_menu_ok(argv[4], f));
		printf("beside=%d\n", f->beside);
		puts(ki_repair_check(why, sizeof(why)) ? why : "ok");
		return 0;
	}
	if (argc == 3 && !strcmp(argv[1], "repairunsave")) {
		printf("%d\n", ki_repair_unsave(argv[2]));
		return 0;
	}
	if (argc == 3 && !strcmp(argv[1], "repairblank")) {
		printf("%d\n", ki_repair_blank(argv[2]));
		return 0;
	}
	if (argc == 5 && !strcmp(argv[1], "repairshadow")) {
		printf("%d\n", ki_repair_shadow(argv[2], argv[3], argv[4]));
		return 0;
	}
	if (argc == 4 && !strcmp(argv[1], "repairfstab")) {
		printf("%d\n", ki_repair_fstab(argv[2], argv[3]));
		return 0;
	}
	if (argc >= 4 && !strcmp(argv[1], "repairesp")) {
		KiFound f = {0};
		char esp[64], why[256] = "";
		int format, rc;

		fixture_disk(1ULL << 27);
		ki_disk[1] = ki_disk[0];
		kb_strlcpy(ki_disk[1].path, "/dev/fixture1",
			   sizeof(ki_disk[1].path));
		ki_ndisk = 2;
		kb_strlcpy(f.disk, ki_disk[1].path, sizeof(f.disk));
		kb_strlcpy(f.esp_uuid, argv[2], sizeof(f.esp_uuid));
		for (int i = 3; i < argc && i < 3 + MAX_PARTS; i++) {
			Disk *on = &ki_disk[argv[i][0] != 'O'];
			Part *q = &on->part[on->nparts++];

			memset(q, 0, sizeof(*q));
			q->is_esp = argv[i][0] != 'D';
			sscanf(argv[i] + 1, "%31[^:]:%15[^:]:%63s", q->path,
			       q->fstype, q->uuid);
			if (!strcmp(q->fstype, "-"))
				q->fstype[0] = 0;
		}
		rc = ki_repair_esp(&f, esp, sizeof(esp), &format, why,
				   sizeof(why));
		if (rc)
			puts(why);
		else
			printf("esp=%s format=%d\n", esp, format);
		return 0;
	}
	if (argc == 7 && !strcmp(argv[1], "beside")) {
		const char *verb = argv[6];
		KiNewPart np[KI_GAP_PARTS];
		char script[512];
		struct stat st;
		KiGpt g;
		Disk *d;
		int n;

		if (stat(argv[2], &st) || conf_load(argv[5]) < 0)
			return 2;
		fixture_disk((unsigned long long)st.st_size / 512);
		d = &ki_disk[0];
		kb_strlcpy(d->path, argv[2], sizeof(d->path));
		kb_strlcpy(cfg.disk, argv[2], sizeof(cfg.disk));
		d->sector_size = atoi(argv[3]);
		ki_sys.payload_kb = strtoull(argv[4], NULL, 10);
		ki_sys.uefi = getenv("KI_HARNESS_BIOS") == NULL;
		if (ki_gpt_read(argv[2], d->sector_size, &g) == KI_GPT_OK)
			for (unsigned i = 0; i < g.nent && d->nparts < MAX_PARTS;
			     i++) {
				Part *p = &d->part[d->nparts];

				if (!ki_gpt_entry(&g, i, &p->start, &p->sectors))
					continue;
				p->num = (int)i + 1;
				snprintf(p->path, sizeof(p->path),
					 "/dev/fixture0p%u", i + 1);
				/* Two device numbers make it read the image at
				 * the partition's offset, as a remapped node is
				 * read; this one is not remapped. */
				ki_part_facts(p, "7:1", "7:2", "/nonexistent",
					      argv[2]);
				p->remap[0] = 0;
				d->nparts++;
			}
		ki_gpt_free(&g);
		ki_disk_table(d);
		ki_disk_signature(d);
		ki_disk_gap(d);
		if (!strcmp(verb, "probe")) {
			ki_dump_probe_json();
			return 0;
		}
		if (!strcmp(verb, "write") || !strcmp(verb, "undo") ||
		    !strcmp(verb, "retry") || !strncmp(verb, "onto:", 5)) {
			if (verb[0] == 'o') {
				kb_strlcpy(d->path, verb + 5, sizeof(d->path));
				kb_strlcpy(cfg.disk, verb + 5, sizeof(cfg.disk));
			}
			n = ki_beside_write(err, sizeof(err));
			if (!n && !strcmp(verb, "retry"))
				n = ki_beside_write(err, sizeof(err));
			if (!n && !strcmp(verb, "undo"))
				n = ki_beside_undo(err, sizeof(err));
			printf("%s\n", n ? err : "ok");
			return n != 0;
		}
		printf("gap=%llu+%llu windows=%d why=%s\n", d->gap_start,
		       d->gap_sectors, ki_disk_windows(d), d->gap_why);
		n = ki_target_check(err, sizeof(err));
		printf("check=%s\n", n ? err : "ok");
		printf("ab=%d slot=%llu bios=%d\n", ki_ab(), ki_slot_mb(),
		       ki_bios_boot_part());
		n = ki_beside_parts(d, np);
		ki_beside_script(np, n, d->sector_size, script, sizeof(script));
		printf("%s", script);
		return 0;
	}
	if (argc == 4 && !strcmp(argv[1], "udevmodel")) {
		char model[48];

		kb_strlcpy(model, argv[3], sizeof(model));
		ki_udev_model(argv[2], model, sizeof(model));
		printf("%s\n", model);
		return 0;
	}
	/* reinstall [<max> [<cap>]]: ki_disk_contents() naming at most
	 * <max> partitions into <cap> bytes, then the probe's dump. */
	if (argc >= 2 && argc <= 4 && !strcmp(argv[1], "reinstall")) {
		char what[512];
		int max = argc > 2 ? atoi(argv[2]) : 0;
		size_t cap = argc > 3 ? (size_t)atoi(argv[3]) : sizeof(what);
		Disk *d;
		Part *p;

		fixture_disk(30ULL << 21);
		d = &ki_disk[0];
		kb_strlcpy(d->model, "QEMU HARDDISK", sizeof(d->model));
		kb_strlcpy(d->table, "gpt", sizeof(d->table));
		p = &d->part[0];
		kb_strlcpy(p->path, "/dev/fixture0p1", sizeof(p->path));
		kb_strlcpy(p->fstype, "vfat", sizeof(p->fstype));
		kb_strlcpy(p->label, "KDOS_EFI", sizeof(p->label));
		p->start = 2048;
		p->sectors = 512ULL << 11;
		p->is_esp = 1;
		p = &d->part[1];
		kb_strlcpy(p->path, "/dev/fixture0p2", sizeof(p->path));
		p->start = 2048 + (512ULL << 11);
		p->sectors = 2048;
		p->is_bios_boot = 1;
		p = &d->part[2];
		kb_strlcpy(p->path, "/dev/fixture0p3", sizeof(p->path));
		kb_strlcpy(p->fstype, "LVM2_member", sizeof(p->fstype));
		kb_strlcpy(p->vg, "kdos", sizeof(p->vg));
		p->start = 4096 + (512ULL << 11);
		p->sectors = d->sectors - p->start - 34;
		d->nparts = 3;
		if (cap > sizeof(what))
			cap = sizeof(what);
		ki_disk_contents(d, max, what, cap);
		printf("contents=%s\n", what);
		ki_dump_probe_json();
		return 0;
	}
	if (argc == 4 && !strcmp(argv[1], "nvram")) {
		char line[1024], num[5];
		while (fgets(line, sizeof(line), stdin)) {
			line[strcspn(line, "\n")] = 0;
			if (ki_nvram_stale(line, argv[2], argv[3], num))
				printf("%s\n", num);
		}
		return 0;
	}
	if (argc == 5 && !strcmp(argv[1], "clash")) {
		const char *db = ki_account_clash(argv[2], argv[3], argv[4]);

		printf("%s\n", db ? db : "none");
		return 0;
	}
	if (argc == 2 && !strcmp(argv[1], "reserved")) {
		for (const char *const *r = ki_reserved_names(); *r; r++)
			printf("%s\n", *r);
		return 0;
	}
	if (argc == 4 && !strcmp(argv[1], "copyfile"))
		return ki_copy_file(argv[2], argv[3]) < 0;
	if (argc == 3 && !strcmp(argv[1], "check")) {
		if (conf_load(argv[2]) < 0)
			return 2;
		if (ki_answers_check(err, sizeof(err))) {
			printf("%s\n", err);
			return 1;
		}
		printf("ok\n");
		return 0;
	}
	if (argc == 3 && !strcmp(argv[1], "walk")) {
		unsigned long long kb, links;
		KiCopyProfile prof;

		if (probe_payload_at(argv[2], &kb, &links, &prof) != 0)
			return 1;
		printf("kb=%llu links=%llu ok=%d\n", kb, links, prof.ok);
		return 0;
	}
	if (argc == 4 && !strcmp(argv[1], "rootcmd")) {
		if (conf_load(argv[2]) < 0)
			return 2;
		printf("%s\n", ki_root_cmd(argv[3]));
		return 0;
	}
	if ((argc == 4 || argc == 5) && !strcmp(argv[1], "packs")) {
		if (conf_load(argv[2]) < 0)
			return 2;
		if (argc == 5)
			ki_fetch_timeout_s = ki_native_timeout_s =
				atoi(argv[4]);
		ki_apps_enter();
		ki_groups_enter();
		ki_ports_enter();
		fflush(stdout);
		return ki_packs_run(1, argv[3]);
	}
	if ((argc == 3 || argc == 4) && !strcmp(argv[1], "resolve")) {
		if (conf_load(argv[2]) < 0)
			return 2;
		return ki_dump("resolve", argc == 3);
	}
	if (argc == 3 && !strcmp(argv[1], "probe")) {
		if (conf_load(argv[2]) < 0)
			return 2;
		ki_dump_payload_set(1048576, 0);
		return ki_dump("probe", 1);
	}
	if (argc == 5 && !strcmp(argv[1], "copyargv")) {
		KbArgv a = { 0 };

		if (conf_load(argv[2]) < 0)
			return 2;
		ki_copy_argv(&a, argv[3], argv[4]);
		for (int i = 0; i < a.n; i++)
			printf("%s\n", a.v[i]);
		return 0;
	}
	if (argc == 5 && !strcmp(argv[1], "mkfs")) {
		KbArgv a = { 0 };

		ki_mkfs_argv(&a, argv[2], argv[3], argv[4]);
		fflush(stdout);
		execvp(a.v[0], (char *const *)a.v);
		perror(a.v[0]);
		return 127;
	}
	if (argc >= 3 && !strcmp(argv[1], "rsync")) {
		fflush(stdout);
		return ki_copy_run(1, argv + 2);
	}
	fprintf(stderr, "usage: harness ab|beside|write|xkb|check|rootcmd|target|swap|rootfree|copy|copyfile|disksig|remap|medium|udevmodel|reinstall|nvram|packs|resolve|probe|rsync|copyargv|mkfs ...\n");
	return 2;
}
