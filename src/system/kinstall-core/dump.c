/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kinstall --dump — what it sees, what it would do, and what it offers
 *
 * The installer is the one program here that CANNOT be tested by running it:
 * a real run repartitions a disk. `--dry-run` exists for that and still needs
 * a front end and a person to click through its pages, which means the two
 * questions worth asking of an installer before trusting it —
 *
 *   what does it think this machine IS?
 *   what would it DO with these answers?
 *
 * — could only be answered by watching it. Both are answered here, headless,
 * before any front end takes the screen and before anything is written. The
 * graphical installer builds its pages from the same dumps: `probe` for the
 * disks, `apps` for the groups, `resolve` for what the picks bring, `look`
 * for the accents and desks, and `plan` for its summary, so it offers
 * exactly what this backend accepts.
 *
 * ONE TRAVERSAL, TWO RENDERINGS. `--json` is a flag on these dumps, not a
 * second walk over the same data: the loops below branch on it per field. A
 * separate JSON writer would be a second description of the machine, and the
 * defect it would hide — a disk the text form lists and the JSON form does not
 * — is exactly the kind of disagreement that makes a dump untrustworthy.
 *
 * `--dump probe` is also the right thing to paste into a bug report, which is why
 * the text form exists at all rather than JSON alone.
 */

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "kinstall-core.h"

/*
 * THE PAYLOAD A FRONT END ALREADY HAS. The walk measures what this user can
 * enter, and on the live medium directories only root may enter (/root among
 * them) are closed to the live account: its payload comes out smaller than
 * root's, and a page that asks as the user offers a swap a mebibyte larger
 * than the root plan accepts. A front end that has root's
 * figures from its first probe hands them on with --payload-kb and
 * --appbox-kb, and every dump then decides on root's numbers. The install
 * never takes them; it measures its own.
 */
static int payload_given;
static unsigned long long given_payload_kb, given_appbox_kb;

void ki_dump_payload_set(unsigned long long payload_kb,
			 unsigned long long appbox_kb)
{
	payload_given = 1;
	given_payload_kb = payload_kb;
	given_appbox_kb = appbox_kb < payload_kb ? appbox_kb : payload_kb;
}

/* probe_payload(), or the figures handed on; after probe_system(), which
 * clears them. */
static void dump_payload(void)
{
	if (!payload_given) {
		probe_payload();
		return;
	}
	ki_sys.payload_kb = given_payload_kb;
	ki_sys.appbox_kb = given_appbox_kb;
}

/* Only a walk knows the links, so a dump given the payload has no figure
 * and a front end keeps root's. */
long long ki_copy_bytes(int store)
{
	unsigned long long kb, links;

	if (payload_given)
		return -1;
	kb = store ? ki_sys.appbox_kb : ki_sys.payload_kb - ki_sys.appbox_kb;
	links = store ? ki_sys.link_extra_appbox_bytes
		      : ki_sys.link_extra_bytes - ki_sys.link_extra_appbox_bytes;
	return kb * 1024 > links ? (long long)(kb * 1024 - links) : 0;
}

/*
 * WHAT AN UNPRIVILEGED PLAN CANNOT SEE. A volume group named KI_VG on another
 * disk stops the install's vgcreate after this disk is erased. As root `pvs`
 * reads every label; as anybody else only the group's active volumes show,
 * in sysfs, so a group that is not active passes the check here and is
 * refused by the install. The plan says so where it would make the group.
 */
static const char *unchecked_note(void)
{
	if (geteuid() == 0 || !ki_own_layout() || !cfg.lvm)
		return NULL;
	return "as this user: volume groups on other disks that are not "
	       "active; the install checks them as root";
}

/* Sectors are what /sys reports and 512 is what it reports them IN, whatever
 * the drive's physical sector size is — the same conversion the pages use. */
static unsigned long long disk_mb(const Disk *d)
{
	return d->sectors / 2048;
}

/* ── probe ─────────────────────────────────────────────────────────────── */

/*
 * WHETHER TWO SLOTS FIT ON A DISK, asked of ki_ab() itself with that disk
 * erased on LVM, or its free space taken (`how`, a plan), so the Disk page can
 * say it beside the disk rather than the Summary saying it last. The swap and
 * the box store are the answers'.
 */
static int disk_ab_fits(const Disk *d, int how)
{
	char disk[sizeof(cfg.disk)];
	int plan = cfg.plan, lvm = cfg.lvm, fits;

	kb_strlcpy(disk, cfg.disk, sizeof(disk));
	kb_strlcpy(cfg.disk, d->path, sizeof(cfg.disk));
	cfg.plan = how;
	cfg.lvm = 1;
	fits = ki_ab();
	kb_strlcpy(cfg.disk, disk, sizeof(cfg.disk));
	cfg.plan = plan;
	cfg.lvm = lvm;
	return fits;
}

/* The bytes an erased disk needs for two slots: the group's own need, and
 * the ESP and BIOS boot partition in front of it. */
static unsigned long long ab_need_bytes(void)
{
	return (ki_ab_need_mb() + KI_ESP_MB + KI_BIOS_BOOT_MB) << 20;
}

void ki_dump_probe_text(void)
{
	printf("firmware      %s%s%s\n", ki_sys.uefi ? "UEFI" : "BIOS",
	       ki_sys.fw_bits == 32 ? " (32-bit)" : "",
	       ki_sys.secure_boot ? " (secure boot on)" : "");
	printf("network       %s\n", ki_sys.network ? "default route up"
						 : "none");
	printf("cpu           %s (%d threads)\n", ki_sys.cpu, ki_sys.cores);
	printf("memory        %llu MB%s\n", ki_sys.mem_kb / 1024,
	       ki_mem_low() ? "  (under the 4 GB KDOS needs)" : "");
	printf("session       %s\n", ki_sys.live ? "live" : "installed");
	printf("payload       %llu MB (appbox %llu MB)\n",
	       ki_sys.payload_kb / 1024, ki_sys.appbox_kb / 1024);
	if (ki_copy_bytes(0) >= 0)
		printf("copies        %lld MiB system, %lld MiB box store\n",
		       ki_copy_bytes(0) >> 20, ki_copy_bytes(1) >> 20);
	printf("disks         %d\n", ki_ndisk);

	printf("install needs %llu MB on a disk, %llu MB for two slots\n",
	       ki_disk_need_bytes() >> 20,
	       ab_need_bytes() >> 20);

	for (int i = 0; i < ki_ndisk; i++) {
		const Disk *d = &ki_disk[i];
		char why[256];

		printf("\n  %-10s %8llu MB  %-6s %-4s %s%s%s%s\n", d->path,
		       disk_mb(d), d->tran, d->table,
		       d->model[0] ? d->model : "-",
		       d->removable ? "  removable" : "",
		       d->readonly ? "  read-only" : "",
		       d->is_boot_media ? "  BOOT MEDIA" :
		       d->is_boot_copy ? "  BOOT MEDIA (copy)" : "");
		if (d->fstype[0])
			printf("    whole disk: %s%s%s%s%s\n", d->fstype,
			       d->label[0] ? " " : "", d->label,
			       d->vg[0] ? ", volume group " : "", d->vg);
		if (ki_disk_check(d, why, sizeof(why)))
			printf("    refused: %s\n", why);
		else if (!disk_ab_fits(d, PLAN_WIPE))
			printf("    one slot: too small for two\n");
		/* The free space an install beside takes, on a disk that holds
		 * something to be beside. */
		if (d->nparts && !d->is_boot_media && !d->is_boot_copy) {
			if (ki_beside_check(d, why, sizeof(why)))
				printf("    beside: %s\n", why);
			else
				printf("    beside: %llu MB free%s\n",
				       d->gap_sectors / 2048,
				       disk_ab_fits(d, PLAN_BESIDE)
					       ? "" : ", one slot");
		}
		for (int k = 0; k < d->nparts; k++) {
			const Part *p = &d->part[k];
			printf("    %-12s %8llu MB  %-8s %-16s%s%s%s%s%s%s%s\n",
			       p->path, p->sectors / 2048,
			       p->fstype[0] ? p->fstype : "-",
			       p->label[0] ? p->label : "",
			       p->remap[0] ? "  remap " : "", p->remap,
			       p->is_esp ? "  ESP" : "",
			       p->is_bios_boot ? "  BIOS boot" : "",
			       p->vg[0] ? "  volume group " : "", p->vg,
			       p->mounted ? "  mounted" : "");
		}
	}

	printf("\nlogical vols  %d\n", ki_nlv);
	for (int i = 0; i < ki_nlv; i++) {
		const Lv *l = &ki_lv[i];
		printf("  %-24s %8llu MB  %-8s %-16s%s%s\n", l->path,
		       l->sectors / 2048, l->fstype[0] ? l->fstype : "-",
		       l->label[0] ? l->label : "", l->held ? "  held" : "",
		       l->mounted ? "  mounted" : "");
	}
}

void ki_dump_probe_json(void)
{
	KbBuf b = {0};

	kb_buf_printf(&b, "{\n  \"firmware\": \"%s\", \"firmware_bits\": %d, "
		      "\"secure_boot\": %s,\n",
		      ki_sys.uefi ? "uefi" : "bios", ki_sys.fw_bits,
		      ki_sys.secure_boot ? "true" : "false");
	kb_buf_str(&b, "  \"cpu\": ");
	kb_json_str(&b, ki_sys.cpu);
	/* `cores` counts logical CPUs, which every face calls threads; the
	 * key keeps the name the graphical installer reads. Under
	 * `memory_low_kb` a front end warns that the machine is under the
	 * 4 GB KDOS needs, and keeps no line of its own. */
	kb_buf_printf(&b, ", \"cores\": %d, \"memory_kb\": %llu, "
		      "\"memory_low_kb\": %llu,\n",
		      ki_sys.cores, ki_sys.mem_kb, KI_MEM_LOW_KB);
	kb_buf_printf(&b, "  \"live\": %s, \"payload_kb\": %llu, "
		      "\"appbox_kb\": %llu,\n",
		      ki_sys.live ? "true" : "false", ki_sys.payload_kb,
		      ki_sys.appbox_kb);
	/* What the copy takes, a reused root's least size (the copy and
	 * KI_ROOT_FREE_MB left free), what a disk must hold by
	 * ki_disk_check()'s rule, and what two slots need: a front end shows
	 * the backend's figures and keeps none of its own. */
	kb_buf_printf(&b, "  \"install_bytes\": %llu, \"root_need_bytes\": "
		      "%llu, \"need_bytes\": %llu, \"ab_need_bytes\": %llu,\n",
		      ki_need_bytes(), ki_root_need_bytes(), ki_disk_need_bytes(),
		      ab_need_bytes());
	/* What the copy writes, the system's and the box store's, the totals
	 * its progress line counts to: the install size a front end shows.
	 * null when the payload was given rather than walked. */
	if (ki_copy_bytes(0) >= 0)
		kb_buf_printf(&b, "  \"copy_system_bytes\": %lld, "
			      "\"copy_store_bytes\": %lld,\n",
			      ki_copy_bytes(0), ki_copy_bytes(1));
	else
		kb_buf_str(&b, "  \"copy_system_bytes\": null, "
			       "\"copy_store_bytes\": null,\n");
	kb_buf_str(&b, "  \"disks\": [");

	for (int i = 0; i < ki_ndisk; i++) {
		const Disk *d = &ki_disk[i];
		char why[256];
		int bad = ki_disk_check(d, why, sizeof(why));

		kb_buf_printf(&b, "%s\n    {\"path\": ", i ? "," : "");
		kb_json_str(&b, d->path);
		kb_buf_str(&b, ", \"model\": ");
		kb_json_str(&b, d->model);
		kb_buf_str(&b, ", \"transport\": ");
		kb_json_str(&b, d->tran);
		kb_buf_str(&b, ", \"table\": ");
		kb_json_str(&b, d->table);
		kb_buf_printf(&b, ",\n     \"sectors\": %llu, "
			      "\"sector_size\": %d, \"rotational\": %s, "
			      "\"removable\": %s, \"readonly\": %s, "
			      "\"boot_media\": %s, \"boot_copy\": %s,\n",
			      d->sectors, d->sector_size,
			      d->rotational ? "true" : "false",
			      d->removable ? "true" : "false",
			      d->readonly ? "true" : "false",
			      d->is_boot_media ? "true" : "false",
			      d->is_boot_copy ? "true" : "false");
		/* `fits`: the install can go on this disk; `problem` says why
		 * not. `ab_fits`: erased on LVM, it holds two slots. */
		kb_buf_printf(&b, "     \"bytes\": %llu, \"fits\": %s, "
			      "\"ab_fits\": %s, \"problem\": ",
			      ki_disk_bytes(d), bad ? "false" : "true",
			      disk_ab_fits(d, PLAN_WIPE) ? "true" : "false");
		if (bad)
			kb_json_str(&b, why);
		else
			kb_buf_str(&b, "null");
		/* `free`: the space an install beside what is there takes,
		 * whether the install and two slots fit in it, and why not;
		 * `windows` and `bitlocker`: what the advice on making room
		 * depends on. */
		int none = ki_disk_check(d, why, sizeof(why)) ||
			   ki_beside_check(d, why, sizeof(why));

		kb_buf_printf(&b, ",\n     \"free\": {\"bytes\": %llu, \"fits\": "
			      "%s, \"ab_fits\": %s, \"problem\": ",
			      d->gap_sectors * 512ULL, none ? "false" : "true",
			      !none && disk_ab_fits(d, PLAN_BESIDE) ? "true"
								    : "false");
		if (none)
			kb_json_str(&b, why);
		else
			kb_buf_str(&b, "null");
		kb_buf_printf(&b, "}, \"windows\": %s, \"bitlocker\": %s",
			      ki_disk_windows(d) ? "true" : "false",
			      ki_disk_windows(d) == 2 ? "true" : "false");
		/* `fstype`, `label`, `vg` and `fs_bytes`: the whole-device
		 * signature of a disk, with or without partitions ("" and 0
		 * for none); `fs_bytes` is an ISO 9660 image's size, 0 when
		 * unknown, and `iso_image` says the partitions are all that
		 * image's hybrid windows, so the image is what the disk holds. */
		kb_buf_str(&b, ",\n     \"fstype\": ");
		kb_json_str(&b, d->fstype);
		kb_buf_str(&b, ", \"label\": ");
		kb_json_str(&b, d->label);
		kb_buf_printf(&b, ", \"fs_bytes\": %llu, \"iso_image\": %s",
			      d->fs_bytes, d->iso_image ? "true" : "false");
		kb_buf_str(&b, ", \"vg\": ");
		kb_json_str(&b, d->vg);
		kb_buf_str(&b, ",\n     \"partitions\": [");
		for (int k = 0; k < d->nparts; k++) {
			const Part *p = &d->part[k];
			kb_buf_printf(&b, "%s\n       {\"path\": ",
				      k ? "," : "");
			kb_json_str(&b, p->path);
			kb_buf_printf(&b, ", \"start\": %llu, \"sectors\": %llu",
				      p->start, p->sectors);
			kb_buf_str(&b, ", \"fstype\": ");
			kb_json_str(&b, p->fstype);
			kb_buf_str(&b, ", \"label\": ");
			kb_json_str(&b, p->label);
			kb_buf_str(&b, ", \"uuid\": ");
			kb_json_str(&b, p->uuid);
			/* An LVM2_member partition's volume group, "" when
			 * none can be read. */
			kb_buf_str(&b, ", \"vg\": ");
			kb_json_str(&b, p->vg);
			/* What the partition's node points at when it is not
			 * the partition ("ventoy" for Ventoy's mapping), ""
			 * otherwise; Part.remap. */
			kb_buf_str(&b, ", \"remap\": ");
			kb_json_str(&b, p->remap);
			kb_buf_printf(&b, ", \"esp\": %s, \"bios_boot\": %s, "
				      "\"mounted\": %s",
				      p->is_esp ? "true" : "false",
				      p->is_bios_boot ? "true" : "false",
				      p->mounted ? "true" : "false");
			kb_buf_str(&b, ", \"mountpoint\": ");
			kb_json_str(&b, p->mountpoint);
			kb_buf_str(&b, "}");
		}
		kb_buf_printf(&b, "%s]}", d->nparts ? "\n     " : "");
	}
	kb_buf_printf(&b, "%s],\n  \"logical_volumes\": [",
		      ki_ndisk ? "\n  " : "");
	for (int i = 0; i < ki_nlv; i++) {
		const Lv *l = &ki_lv[i];
		kb_buf_printf(&b, "%s\n    {\"path\": ", i ? "," : "");
		kb_json_str(&b, l->path);
		kb_buf_str(&b, ", \"vg\": ");
		kb_json_str(&b, l->vg);
		kb_buf_str(&b, ", \"lv\": ");
		kb_json_str(&b, l->lv);
		kb_buf_printf(&b, ", \"sectors\": %llu", l->sectors);
		kb_buf_str(&b, ", \"fstype\": ");
		kb_json_str(&b, l->fstype);
		kb_buf_str(&b, ", \"label\": ");
		kb_json_str(&b, l->label);
		kb_buf_str(&b, ", \"uuid\": ");
		kb_json_str(&b, l->uuid);
		kb_buf_printf(&b, ", \"held\": %s, \"mounted\": %s",
			      l->held ? "true" : "false",
			      l->mounted ? "true" : "false");
		kb_buf_str(&b, ", \"mountpoint\": ");
		kb_json_str(&b, l->mountpoint);
		kb_buf_str(&b, "}");
	}
	kb_buf_printf(&b, "%s]\n}\n", ki_nlv ? "\n  " : "");
	fwrite(b.p, 1, b.n, stdout);
	kb_buf_free(&b);
}

/* ── plan ──────────────────────────────────────────────────────────────── */

static const char *plan_name(void)
{
	switch (cfg.plan) {
	case PLAN_WIPE:  return "wipe";
	case PLAN_REUSE: return "reuse";
	case PLAN_MANUAL: return "manual";
	case PLAN_BESIDE: return "beside";
	case PLAN_REPAIR: return "repair";
	case PLAN_NONE: return "none";
	}
	return "?";
}

/* The swap these answers make. A swap partition is carved only by the plans
 * that make the layout, so on the reuse plan that answer makes none, and the
 * plan says so rather than promise one. */
static int swap_kind(void)
{
	return cfg.swap == SWAP_PART && !ki_own_layout() ? SWAP_NONE
							      : cfg.swap;
}

static const char *swap_name(void)
{
	switch (swap_kind()) {
	case SWAP_NONE: return "none";
	case SWAP_FILE: return "file";
	case SWAP_PART: return "partition";
	}
	return "?";
}

/*
 * The services a plan turns OFF, by name. `svc_off` is a bitmask over
 * ki_services and a consumer cannot resolve it without that table, so the bit
 * numbers stay out of the dump entirely.
 */
static void plan_services(KbBuf *b, int json)
{
	int first = 1;
	for (int i = 0; i < ki_nservices; i++) {
		if (!(cfg.svc_off & (1u << i)))
			continue;
		if (json) {
			kb_buf_str(b, first ? "" : ", ");
			kb_json_str(b, ki_services[i].name);
		} else {
			kb_buf_printf(b, "%s%s", first ? "" : " ",
				      ki_services[i].name);
		}
		first = 0;
	}
}

static void steps_text(void)
{
	printf("\nsteps\n");
	for (int i = 0; i < inst.nsteps; i++)
		printf("  %-2d %-24s %-8s %s\n", i + 1, inst.step[i].title,
		       ki_state_name(inst.step[i].state), inst.step[i].detail);
}

static void steps_json(KbBuf *b)
{
	kb_buf_str(b, ",\n  \"steps\": [");
	for (int i = 0; i < inst.nsteps; i++) {
		kb_buf_printf(b, "%s\n    {\"index\": %d, \"title\": ",
			      i ? "," : "", i + 1);
		kb_json_str(b, inst.step[i].title);
		kb_buf_str(b, ", \"detail\": ");
		kb_json_str(b, inst.step[i].detail);
		kb_buf_printf(b, ", \"state\": \"%s\"}",
			      ki_state_name(inst.step[i].state));
	}
	kb_buf_printf(b, "%s]\n}\n", inst.nsteps ? "\n  " : "");
}

/* A repair's plan names the system it found and the steps, and none of the
 * answers an install would read: a filesystem or a host name printed here
 * would read as something the repair changes. */
static void repair_plan_dump(int json)
{
	const char *unchecked = "as this user: the systems on the disks were "
				"not looked for, which needs root";
	char problem[256] = "";
	const KiFound *f = NULL;
	KbBuf b = {0};

	probe_system();
	probe_disks();
	if (geteuid() == 0) {
		unchecked = NULL;
		ki_repair_scan();
		if (!ki_repair_check(problem, sizeof(problem)))
			f = ki_repair_pick(problem, sizeof(problem));
	}
	install_plan();
	if (!json) {
		printf("plan          repair\n");
		if (f) {
			printf("system        %s%s%s\n",
			       f->name[ki_repair_slot(f)],
			       f->host[0] ? ", " : "", f->host);
			printf("root          %s%s on %s\n",
			       f->root[f->ready[0] ? 0 : 1],
			       f->luks[0] ? ", inside LUKS2," : "", f->disk);
			if (cfg.repair & KI_REPAIR_PASSWORD)
				printf("password      a new one for %s\n",
				       cfg.username);
		}
		printf("dry run       %s\n", cfg.dry_run ? "yes" : "no");
		if (problem[0])
			printf("refused       %s\n", problem);
		if (unchecked)
			printf("not checked   %s\n", unchecked);
		steps_text();
		return;
	}
	kb_buf_str(&b, "{\n  \"plan\": \"repair\", \"system\": ");
	if (f)
		kb_json_str(&b, f->name[ki_repair_slot(f)]);
	else
		kb_buf_str(&b, "null");
	kb_buf_str(&b, ", \"root\": ");
	if (f)
		kb_json_str(&b, f->root[f->ready[0] ? 0 : 1]);
	else
		kb_buf_str(&b, "null");
	kb_buf_str(&b, ", \"disk\": ");
	if (f)
		kb_json_str(&b, f->disk);
	else
		kb_buf_str(&b, "null");
	kb_buf_str(&b, ",\n  \"refused\": ");
	if (problem[0])
		kb_json_str(&b, problem);
	else
		kb_buf_str(&b, "null");
	kb_buf_str(&b, ", \"not_checked\": ");
	if (unchecked)
		kb_json_str(&b, unchecked);
	else
		kb_buf_str(&b, "null");
	steps_json(&b);
	fwrite(b.p, 1, b.n, stdout);
	kb_buf_free(&b);
}

static void plan_dump(int json)
{
	/*
	 * THE MACHINE IS PROBED AS THE INSTALL PROBES IT, or the plan answers
	 * about a disk it never looked at: the firmware decides the BIOS
	 * boot code, the disk's size and the payload decide whether the disk
	 * and a reused root are large enough and how much of the volume group
	 * slot A takes, and a reused disk's partitions decide whether it can
	 * start on legacy BIOS. The payload is the slow probe — a walk of the
	 * whole root filesystem — and is skipped only when the answers name
	 * no disk the probe found, which the refusal already covers.
	 */
	probe_system();
	probe_disks();
	if (disk_by_path(cfg.disk))
		dump_payload();
	char problem[256] = "", swp[256] = "";
	const char *unchecked = unchecked_note();
	int bad = ki_answers_check(problem, sizeof(problem)) ||
		  ki_target_check(problem, sizeof(problem));

	/* The scan FIRST: whether the Packs step runs at all is a question
	 * about the medium, and install_plan() answers it. Planning before
	 * scanning reports the step skipped on a machine that would carry
	 * three gigabytes of applications. */
	ki_apps_enter();
	ki_groups_enter();
	ki_ports_enter();
	/* The same call the wizard makes on its way to the install page, so
	 * the steps listed here are the steps that would run — including which
	 * ones these answers skip. */
	install_plan();

	KbBuf svc = {0};
	plan_services(&svc, json);

	/* The partitions by the names the install will use: the ones it makes
	 * come from its layout, a reuse plan's from the answers. */
	char esp[96], root[192], bbn[96] = "";
	int bb = ki_bios_boot_part();

	int fmt_esp = cfg.format_esp || cfg.plan == PLAN_BESIDE;

	if (ki_own_layout()) {
		ki_part_name(cfg.disk, ki_wipe_part_esp(), esp, sizeof(esp));
		ki_part_name(cfg.disk, ki_wipe_part_root(), root, sizeof(root));
	} else {
		kb_strlcpy(esp, cfg.part_esp, sizeof(esp));
		kb_strlcpy(root, cfg.part_root, sizeof(root));
	}
	if (bb > 0)
		ki_part_name(cfg.disk, bb, bbn, sizeof(bbn));

	if (!json) {
		printf("keymap        %s\n", ki_console_keymap());
		printf("timezone      %s (%s)\n", cfg.tz_label, cfg.tz);
		printf("disk          %s   plan %s   fs %s\n", cfg.disk,
		       plan_name(), cfg.fstype);
		/* What the filesystem choice actually turns into. A dump is
		 * what ends up in a bug report, and "fs btrfs" alone does not
		 * say which mkfs will run or what lands in fstab. */
		printf("mkfs          %s %s %s KDOS\n", ki_fs(cfg.fstype)->mkfs,
		       ki_fs(cfg.fstype)->force, ki_fs(cfg.fstype)->label);
		printf("fstab root    %s %s 0 %d\n", cfg.fstype,
		       ki_fs(cfg.fstype)->opts, ki_fs(cfg.fstype)->passno);
		printf("esp           %s%s\n", esp,
		       fmt_esp ? " (format)" : "");
		if (bb > 0)
			printf("bios boot     %s%s\n", bbn,
			       cfg.plan == PLAN_WIPE ? ", 1 MiB, made by the "
						       "layout"
						     : "");
		else if (bb == 0)
			printf("bios boot     the gap after the MBR\n");
		else if (cfg.plan == PLAN_BESIDE)
			printf("bios boot     none written: the disk's own is "
			       "kept, and KDOS starts on UEFI\n");
		else
			printf("bios boot     none: the disk starts on UEFI "
			       "only\n");
		if (ki_own_layout() && cfg.lvm && ki_ab()) {
			printf("root          lvm %s/%s on %s, %llu MiB%s\n",
			       KI_VG, KI_LV_A, root, ki_slot_mb(),
			       cfg.luks ? ", inside LUKS2" : "");
			printf("slot b        lvm %s/%s, %llu MiB, a copy of "
			       "slot a\n", KI_VG, KI_LV_B, ki_slot_mb());
			if (ki_swap_lv_mb())
				printf("swap volume   lvm %s/%s, %llu MiB\n",
				       KI_VG, KI_LV_SWAP, ki_swap_lv_mb());
			printf("home          lvm %s/%s, the rest, shared by "
			       "both slots\n", KI_VG, KI_LV_HOME);
			printf("pack store    %s on the home volume, bound at "
			       "/var/lib/kdos/packs\n", KI_SHARED_PACKS);
		} else if (ki_own_layout() && cfg.lvm)
			printf("root          lvm %s/%s on %s, all of the group "
			       "(-l 100%%FREE)%s; no room for a second slot\n",
			       KI_VG, KI_LV_A, root,
			       cfg.luks ? ", inside LUKS2" : "");
		else
			printf("root          %s%s\n", root,
			       cfg.luks ? ", inside LUKS2" : "");
		/* The A/B layout makes its swap a volume whatever kind was
		 * asked for, and the line above already names it. */
		if (!(ki_own_layout() && cfg.lvm && ki_ab() &&
		      ki_swap_lv_mb())) {
			printf("swap          %s", swap_name());
			if (swap_kind() != SWAP_NONE)
				printf(" %ld MiB", cfg.swap_mb);
			printf("\n");
		}
		if (ki_root_free_bytes() >= 0)
			printf("root free     %llu MiB after the install%s\n",
			       (unsigned long long)ki_root_free_bytes() >> 20,
			       (unsigned long long)ki_root_free_bytes() <
					       KI_ROOT_LOW_BYTES
				       ? ": too little for application groups "
					 "or boxed apps"
				       : "");
		printf("hostname      %s\n", cfg.hostname);
		if (cfg.oem)
			printf("user          none: the first boot sets one up "
			       "(OEM)\n");
		else
			printf("user          %s%s\n", cfg.username,
			       cfg.user_wheel ? " (wheel)" : "");
		printf("root account  %s\n", cfg.root_locked ? "locked"
							     : "password set");
		printf("login         %s\n",
		       cfg.oem ? "plasma-setup on the first boot"
		       : !cfg.autologin ? "the login screen"
		       : cfg.autologin_lock ? "automatic, into a locked session"
					    : "automatic");
		printf("screen reader %s\n",
		       cfg.screen_reader ? "on, from the login screen" : "off");
		printf("keyboard      %s%s%s%s%s\n", ki_console_keymap(),
		       cfg.xkb_layout[0] ? ", session " : "", cfg.xkb_layout,
		       cfg.xkb_variant[0] ? " " : "", cfg.xkb_variant);
		printf("theme         %s   desk %s   appbox %s\n", cfg.theme,
		       cfg.desk, ki_store_kept() ? "yes" : "no");
		printf("services off  %s\n", svc.n ? svc.p : "-");
		/* THE APPLICATIONS, WHAT THEY COST AND HOW THEY WILL ARRIVE.
		 * `plan` is what somebody pastes into a bug report, and the
		 * ROUTE says that the install records the selection and builds
		 * nothing. */
		if (ki_apps_present) {
			static const char *const ROUTE[] = {
				"nothing chosen",
				"recorded; the first session offers them",
			};

			printf("apps          %s\n",
			       cfg.apps[0] ? cfg.apps : "(none chosen)");
			printf("apps route    %s\n", ROUTE[ki_apps_route()]);
			/* AN ESTIMATE, and it says so: what apt resolves on the
			 * day depends on the snapshot, and shared runtime
			 * layers are stored once however many applications
			 * name them. */
			printf("apps cost     %s (an estimate)\n",
			       kb_human_size(ki_apps_bytes()));
		}
		/* Native groups are downloaded during the install when a
		 * binhost is named and answers, and recorded otherwise. */
		printf("groups        %s\n",
		       ki_groups_chosen() ? cfg.groups : "(none chosen)");
		printf("ports         %s\n",
		       ki_ports_chosen() ? cfg.ports : "(none chosen)");
		printf("dry run       %s\n", cfg.dry_run ? "yes" : "no");
		if (bad)
			printf("refused       %s\n", problem);
		if (unchecked)
			printf("not checked   %s\n", unchecked);
		steps_text();
		kb_buf_free(&svc);
		return;
	}

	KbBuf b = {0};
	kb_buf_str(&b, "{\n  \"keymap\": ");
	kb_json_str(&b, ki_console_keymap());
	kb_buf_str(&b, ", \"timezone\": ");
	kb_json_str(&b, cfg.tz);
	kb_buf_str(&b, ", \"timezone_label\": ");
	kb_json_str(&b, cfg.tz_label);
	kb_buf_str(&b, ",\n  \"disk\": ");
	kb_json_str(&b, cfg.disk);
	kb_buf_printf(&b, ", \"plan\": \"%s\"", plan_name());
	kb_buf_str(&b, ", \"fstype\": ");
	kb_json_str(&b, cfg.fstype);
	kb_buf_str(&b, ", \"mkfs\": ");
	kb_json_str(&b, ki_fs(cfg.fstype)->mkfs);
	kb_buf_str(&b, ", \"fstab_options\": ");
	kb_json_str(&b, ki_fs(cfg.fstype)->opts);
	kb_buf_printf(&b, ", \"fstab_passno\": %d", ki_fs(cfg.fstype)->passno);
	kb_buf_str(&b, ",\n  \"esp\": ");
	kb_json_str(&b, esp);
	kb_buf_printf(&b, ", \"format_esp\": %s",
		      fmt_esp ? "true" : "false");
	/* The partition's node, "mbr" for the gap after a dos table's boot
	 * sector, or null: no BIOS boot code, a disk that starts on UEFI
	 * only. */
	kb_buf_str(&b, ", \"bios_boot\": ");
	if (bb > 0)
		kb_json_str(&b, bbn);
	else
		kb_buf_str(&b, bb == 0 ? "\"mbr\"" : "null");
	kb_buf_str(&b, ", \"root\": ");
	kb_json_str(&b, root);
	kb_buf_printf(&b, ", \"luks\": %s", cfg.luks ? "true" : "false");
	/* The A/B layout's volumes in MiB, or the one root's when the disk
	 * holds only that; null off LVM. `ab` is the answer to "will updates
	 * have a second slot", which a front end must say before the install. */
	if (ki_own_layout() && cfg.lvm)
		kb_buf_printf(&b, ", \"lvm\": {\"vg\": \"%s\", \"lv\": \"%s\", "
			      "\"ab\": %s, \"slot_mb\": %llu, \"swap_mb\": %llu, "
			      "\"home\": %s}", KI_VG, KI_LV_A,
			      ki_ab() ? "true" : "false",
			      ki_ab() ? ki_slot_mb() : 0,
			      ki_ab() ? ki_swap_lv_mb() : 0,
			      ki_ab() ? "\"" KI_VG "/" KI_LV_HOME "\"" : "null");
	else
		kb_buf_str(&b, ", \"lvm\": null");
	kb_buf_printf(&b, ", \"ab\": %s", ki_ab() ? "true" : "false");
	kb_buf_printf(&b, ",\n  \"swap\": \"%s\", \"swap_mb\": %ld",
		      swap_name(), swap_kind() != SWAP_NONE ? cfg.swap_mb : 0);
	/* What the one root keeps free after the copy and a swap file in it,
	 * or null on the A/B layout; under KI_ROOT_LOW_BYTES a front end warns
	 * before the install that groups and boxed apps will not fit. */
	if (ki_root_free_bytes() >= 0)
		kb_buf_printf(&b, ", \"root_free_bytes\": %lld",
			      ki_root_free_bytes());
	else
		kb_buf_str(&b, ", \"root_free_bytes\": null");
	kb_buf_printf(&b, ", \"root_low_bytes\": %llu", KI_ROOT_LOW_BYTES);
	kb_buf_str(&b, ",\n  \"hostname\": ");
	kb_json_str(&b, cfg.hostname);
	kb_buf_printf(&b, ", \"oem\": %s", cfg.oem ? "true" : "false");
	kb_buf_str(&b, ", \"username\": ");
	if (cfg.oem)
		kb_buf_str(&b, "null");
	else
		kb_json_str(&b, cfg.username);
	kb_buf_str(&b, ", \"fullname\": ");
	kb_json_str(&b, cfg.oem ? "" : cfg.fullname);
	kb_buf_printf(&b, ", \"wheel\": %s, \"root_locked\": %s",
		      cfg.user_wheel ? "true" : "false",
		      cfg.root_locked ? "true" : "false");
	kb_buf_printf(&b, ", \"screen_reader\": %s",
		      cfg.screen_reader ? "true" : "false");
	kb_buf_printf(&b, ", \"autologin\": %s, \"autologin_lock\": %s",
		      cfg.autologin && !cfg.oem ? "true" : "false",
		      cfg.autologin_lock ? "true" : "false");
	kb_buf_str(&b, ",\n  \"xkb_layout\": ");
	kb_json_str(&b, cfg.xkb_layout);
	kb_buf_str(&b, ", \"xkb_variant\": ");
	kb_json_str(&b, cfg.xkb_variant);
	kb_buf_str(&b, ",\n  \"theme\": ");
	kb_json_str(&b, cfg.theme);
	kb_buf_str(&b, ", \"desk\": ");
	kb_json_str(&b, cfg.desk);
	kb_buf_printf(&b, ", \"appbox\": %s, \"dry_run\": %s",
		      ki_store_kept() ? "true" : "false",
		      cfg.dry_run ? "true" : "false");
	kb_buf_str(&b, ",\n  \"apps\": [");
	{
		static const char *const ROUTE[] = { "none", "pending" };
		char want[sizeof(cfg.apps)];
		char *tok, *save;
		int first = 1;

		/* What is recorded, in its order: cfg.apps after
		 * ki_apps_collect(), a group ticked whole as its id, its
		 * applications and their estimate, and each application chosen
		 * alone as its id, one application. */
		kb_strlcpy(want, ki_apps_route() == APPS_NONE ? "" : cfg.apps,
			   sizeof(want));
		for (tok = strtok_r(want, " ", &save); tok;
		     tok = strtok_r(NULL, " ", &save)) {
			const KiAppRow *r = ki_app_row(tok);
			int napp = 1;
			unsigned long long bytes = r ? r->bytes : 0;

			for (int i = 0; i < ki_ngroup; i++)
				if (!strcmp(ki_group[i].id, tok)) {
					napp = ki_group[i].napp;
					bytes = ki_group[i].bytes;
					break;
				}
			kb_buf_printf(&b, "%s\n    {\"id\": ", first ? "" : ",");
			first = 0;
			kb_json_str(&b, tok);
			kb_buf_printf(&b, ", \"apps\": %d", napp);
			kb_buf_printf(&b, ", \"bytes\": %llu}", bytes);
		}
		/* ONE TRAVERSAL, TWO RENDERINGS: the same picks the text form
		 * lists, so a disagreement between the two cannot happen. */
		kb_buf_printf(&b, "%s], \"apps_bytes\": %llu, \"apps_count\": %d",
			      first ? "" : "\n  ", ki_apps_bytes(),
			      ki_apps_chosen());
		kb_buf_str(&b, ", \"apps_route\": ");
		kb_json_str(&b, ROUTE[ki_apps_route()]);
	}
	kb_buf_str(&b, ",\n  \"groups\": [");
	{
		int first = 1;

		for (int i = 0; i < ki_nnative; i++) {
			if (!ki_native[i].chosen)
				continue;
			kb_buf_str(&b, first ? "" : ", ");
			first = 0;
			kb_json_str(&b, ki_native[i].id);
		}
	}
	kb_buf_str(&b, "], \"ports\": [");
	for (int i = 0; i < ki_ports_chosen(); i++) {
		kb_buf_str(&b, i ? ", " : "");
		kb_json_str(&b, ki_port_pick(i));
	}
	/* Whether `kdos update` has a binhost to fetch them from, whether
	 * there is a network to fetch over, and whether that binhost is on the
	 * boot medium or a mounted stick, which needs none (probe.c): with no
	 * binhost, or with neither a network nor such a medium, they are
	 * recorded, and a front end says which. */
	kb_buf_printf(&b, "], \"binhost\": %s, \"network\": %s, \"medium\": %s",
		      ki_binhost_named ? "true" : "false",
		      ki_sys.network ? "true" : "false",
		      ki_binhost_medium ? "true" : "false");
	kb_buf_str(&b, ",\n  \"services_off\": [");
	if (svc.n)
		kb_buf_str(&b, svc.p);
	/* The first problem that would refuse these answers, or null: the
	 * same check the install makes before it writes anything. */
	kb_buf_str(&b, "],\n  \"refused\": ");
	if (bad)
		kb_json_str(&b, problem);
	else
		kb_buf_str(&b, "null");
	/* The swap's own refusal, whatever else is refused first: the Disk
	 * page, where the swap is chosen, shows it there. */
	kb_buf_str(&b, ", \"swap_problem\": ");
	if (ki_swap_check(swp, sizeof(swp)))
		kb_json_str(&b, swp);
	else
		kb_buf_str(&b, "null");
	kb_buf_str(&b, ", \"not_checked\": ");
	if (unchecked)
		kb_json_str(&b, unchecked);
	else
		kb_buf_str(&b, "null");
	steps_json(&b);
	fwrite(b.p, 1, b.n, stdout);
	kb_buf_free(&b);
	kb_buf_free(&svc);
}

/* ── apps ──────────────────────────────────────────────────────────────── */

/* A size in bytes, or null where it is not known: never 0 for that. */
static void json_size(KbBuf *b, long long v)
{
	if (v >= 0)
		kb_buf_printf(b, "%lld", v);
	else
		kb_buf_str(b, "null");
}

/* A native group's size: the sum of its members' own packages (the index's
 * `I:`, ki_index_size()), a member the live root holds adding nothing, -1
 * when one is not in the index. What the members need besides is the
 * resolution's to say, and only for what is picked. */
static long long native_bytes(const KiNative *g)
{
	long long t = 0;

	for (int m = 0; m < g->nmembers; m++) {
		long long v = ki_index_size(g->members[m].name);

		if (v < 0)
			return -1;
		if (!g->members[m].present)
			t += v;
	}
	return t;
}

/* Every group the medium's catalogue offers, ticked as these answers tick
 * them, with its members, and the route the ticked ones would take; then
 * the native groups, with theirs, each saying whether the live root holds
 * it already (`present`), and the ports picked alone. A boxed member's size
 * the catalogue does not give is null, never 0; a native row's is from the
 * release's index in the cache (native_bytes()), null with none there. */
static void apps_dump(int json)
{
	static const char *const ROUTE[] = { "none", "pending" };
	KbBuf b = {0};

	ki_apps_enter();
	ki_groups_enter();
	ki_ports_enter();
	if (!json) {
		printf("catalogue     %s\n", ki_apps_present ? "present" : "none");
		for (int i = 0; i < ki_ngroup; i++)
			printf("  [%c] %-16s %3d apps %9s  %s\n",
			       ki_group[i].chosen ? 'x' : ' ', ki_group[i].id,
			       ki_group[i].napp,
			       kb_human_size(ki_group[i].bytes),
			       ki_group[i].desc);
		printf("route         %s\n", ROUTE[ki_apps_route()]);
		printf("native groups %d\n", ki_nnative);
		for (int i = 0; i < ki_nnative; i++)
			printf("  [%c] %-16s %3d port%s  %s%s%s%s\n",
			       ki_native[i].chosen ? 'x' : ' ', ki_native[i].id,
			       ki_native[i].nports,
			       ki_native[i].nports == 1 ? " " : "s",
			       ki_native[i].title,
			       ki_native[i].why[0] ? " (for " : "",
			       ki_native[i].why,
			       ki_native[i].why[0] ? ")" : "");
		printf("ports         %s\n",
		       ki_ports_chosen() ? cfg.ports : "(none chosen)");
		return;
	}
	kb_buf_printf(&b, "{\n  \"present\": %s, \"route\": \"%s\", "
		      "\"groups\": [",
		      ki_apps_present ? "true" : "false", ROUTE[ki_apps_route()]);
	for (int i = 0; i < ki_ngroup; i++) {
		kb_buf_printf(&b, "%s\n    {\"id\": ", i ? "," : "");
		kb_json_str(&b, ki_group[i].id);
		kb_buf_str(&b, ", \"desc\": ");
		kb_json_str(&b, ki_group[i].desc);
		kb_buf_printf(&b, ", \"apps\": %d, \"bytes\": %llu, "
			      "\"chosen\": %s, \"members\": [",
			      ki_group[i].napp, ki_group[i].bytes,
			      ki_group[i].chosen ? "true" : "false");
		for (int m = 0; m < ki_group[i].napps_rows; m++) {
			const KiAppRow *r = &ki_group[i].apps[m];

			kb_buf_str(&b, m ? ", {\"id\": " : "{\"id\": ");
			kb_json_str(&b, r->id);
			kb_buf_str(&b, ", \"name\": ");
			kb_json_str(&b, r->name);
			kb_buf_str(&b, ", \"runtime\": ");
			kb_json_str(&b, r->runtime);
			if (r->bytes)
				kb_buf_printf(&b, ", \"bytes\": %llu", r->bytes);
			else
				kb_buf_str(&b, ", \"bytes\": null");
			kb_buf_printf(&b, ", \"chosen\": %s}",
				      ki_group[i].chosen || r->chosen ? "true"
								      : "false");
		}
		kb_buf_str(&b, "]}");
	}
	/* The native groups, beside the catalogue's: installed during the
	 * install from the release's binhost, never pending unless offline. */
	kb_buf_printf(&b, "%s],\n  \"native\": [", ki_ngroup ? "\n  " : "");
	for (int i = 0; i < ki_nnative; i++) {
		kb_buf_printf(&b, "%s\n    {\"id\": ", i ? "," : "");
		kb_json_str(&b, ki_native[i].id);
		kb_buf_str(&b, ", \"title\": ");
		kb_json_str(&b, ki_native[i].title);
		kb_buf_printf(&b, ", \"ports\": %d, \"chosen\": %s, "
			      "\"why\": ",
			      ki_native[i].nports,
			      ki_native[i].chosen ? "true" : "false");
		kb_json_str(&b, ki_native[i].why);
		kb_buf_str(&b, ", \"bytes\": ");
		json_size(&b, native_bytes(&ki_native[i]));
		kb_buf_str(&b, ", \"members\": [");
		for (int m = 0; m < ki_native[i].nmembers; m++) {
			const char *name = ki_native[i].members[m].name;

			kb_buf_str(&b, m ? ", {\"name\": " : "{\"name\": ");
			kb_json_str(&b, name);
			kb_buf_str(&b, ", \"desc\": ");
			kb_json_str(&b, ki_native[i].members[m].desc);
			kb_buf_str(&b, ", \"bytes\": ");
			json_size(&b, ki_index_size(name));
			kb_buf_printf(&b, ", \"present\": %s}",
				      ki_native[i].members[m].present
					      ? "true"
					      : "false");
		}
		kb_buf_str(&b, "]}");
	}
	kb_buf_printf(&b, "%s],\n  \"ports\": [", ki_nnative ? "\n  " : "");
	for (int i = 0; i < ki_ports_chosen(); i++) {
		kb_buf_str(&b, i ? ", " : "");
		kb_json_str(&b, ki_port_pick(i));
	}
	kb_buf_str(&b, "]\n}\n");
	fwrite(b.p, 1, b.n, stdout);
	kb_buf_free(&b);
}

/* ── resolve ───────────────────────────────────────────────────────────── */

static const char *text_size(long long v)
{
	return v >= 0 ? kb_human_size((unsigned long long)v) : "unknown";
}

/* Row `r` onto out[0..*n), unless it is there already. */
static void boxed_add(const KiAppRow **out, int *n, int max,
		      const KiAppRow *r)
{
	for (int k = 0; k < *n; k++)
		if (!strcmp(out[k]->id, r->id))
			return;
	if (*n < max)
		out[(*n)++] = r;
}

/* The boxed applications chosen, each once: a group ticked whole as its
 * members, then each application chosen alone. Recorded for the first login,
 * so the resolution lists them beside the packages and resolves nothing. */
static int boxed_chosen(const KiAppRow **out, int max)
{
	char want[sizeof(cfg.apps)];
	char *tok, *save;
	int n = 0;

	kb_strlcpy(want, ki_apps_route() == APPS_NONE ? "" : cfg.apps,
		   sizeof(want));
	for (tok = strtok_r(want, " ", &save); tok;
	     tok = strtok_r(NULL, " ", &save)) {
		const KiAppRow *one = ki_app_row(tok);
		const KiGroup *g = NULL;

		for (int i = 0; i < ki_ngroup && !g; i++)
			if (!strcmp(ki_group[i].id, tok))
				g = &ki_group[i];
		if (g)
			for (int m = 0; m < g->napps_rows; m++)
				boxed_add(out, &n, max, &g->apps[m]);
		else if (one)
			boxed_add(out, &n, max, one);
	}
	return n;
}

/*
 * WHAT THE PICKS BRING (ki_resolve()): every package once, with the picks
 * that need it and its sizes, the totals, the room left on the target's
 * root, the picks the release's solver refused, and the boxed applications
 * recorded beside them. The machine is probed as the plan probes it, so the
 * room is the plan's; a front end that already has root's payload hands it
 * on with --payload-kb and the walk is skipped.
 */
static void resolve_dump(int json)
{
	const KiAppRow *box[512];
	KiResolution r;
	KbBuf b = {0};
	int nbox;

	probe_system();
	probe_disks();
	if (disk_by_path(cfg.disk))
		dump_payload();
	ki_apps_enter();
	ki_groups_enter();
	ki_ports_enter();
	ki_resolve(&r);
	nbox = boxed_chosen(box, (int)(sizeof(box) / sizeof(box[0])));

	if (!json) {
		printf("source        %s\n", r.from_index ? "index" : "recipes");
		printf("packages      %d\n", r.npkg);
		for (int i = 0; i < r.npkg; i++) {
			const KiResPkg *p = &r.pkg[i];

			printf("  %-24s %-16s %10s %10s  %s", p->name,
			       p->version[0] ? p->version : "-",
			       text_size(p->download), text_size(p->installed),
			       p->picked ? "picked" : "");
			for (int k = 0; k < p->nneeded; k++)
				printf("%s%s", k ? ", "
					       : p->picked ? "; needed by "
							   : "needed by ",
				       p->needed_by[k]);
			printf("\n");
		}
		printf("download      %s\n", text_size(r.download));
		printf("installed     %s\n", text_size(r.installed));
		if (!r.free_known)
			printf("free after    unknown\n");
		else if (r.free_after < 0)
			printf("free after    none: %s short\n",
			       kb_human_size((unsigned long long)-r.free_after));
		else
			printf("free after    %s\n", text_size(r.free_after));
		for (int i = 0; i < r.nrefused; i++)
			printf("refused       %s: %s\n", r.refused[i].name,
			       r.refused[i].why);
		for (int i = 0; i < nbox; i++)
			printf("boxed         %s (%s, %s)\n", box[i]->id,
			       box[i]->runtime[0] ? box[i]->runtime : "base",
			       box[i]->bytes ? kb_human_size(box[i]->bytes)
					     : "size unknown");
		ki_resolution_free(&r);
		return;
	}
	kb_buf_printf(&b, "{\n  \"source\": \"%s\",\n  \"packages\": [",
		      r.from_index ? "index" : "recipes");
	for (int i = 0; i < r.npkg; i++) {
		const KiResPkg *p = &r.pkg[i];

		kb_buf_printf(&b, "%s\n    {\"name\": ", i ? "," : "");
		kb_json_str(&b, p->name);
		kb_buf_str(&b, ", \"version\": ");
		kb_json_str(&b, p->version);
		kb_buf_printf(&b, ", \"picked\": %s, \"needed_by\": [",
			      p->picked ? "true" : "false");
		for (int k = 0; k < p->nneeded; k++) {
			kb_buf_str(&b, k ? ", " : "");
			kb_json_str(&b, p->needed_by[k]);
		}
		kb_buf_str(&b, "], \"download\": ");
		json_size(&b, p->download);
		kb_buf_str(&b, ", \"installed\": ");
		json_size(&b, p->installed);
		kb_buf_str(&b, "}");
	}
	/* free_after is below 0 by what the packages lack room for. */
	kb_buf_printf(&b, "%s],\n  \"download\": ", r.npkg ? "\n  " : "");
	json_size(&b, r.download);
	kb_buf_str(&b, ", \"installed\": ");
	json_size(&b, r.installed);
	kb_buf_str(&b, ", \"free_after\": ");
	if (!r.free_known)
		kb_buf_str(&b, "null");
	else
		kb_buf_printf(&b, "%lld", r.free_after);
	kb_buf_str(&b, ",\n  \"refused\": [");
	for (int i = 0; i < r.nrefused; i++) {
		kb_buf_str(&b, i ? ", {\"name\": " : "{\"name\": ");
		kb_json_str(&b, r.refused[i].name);
		kb_buf_str(&b, ", \"why\": ");
		kb_json_str(&b, r.refused[i].why);
		kb_buf_str(&b, "}");
	}
	kb_buf_str(&b, "],\n  \"boxed\": [");
	for (int i = 0; i < nbox; i++) {
		kb_buf_str(&b, i ? ", {\"id\": " : "{\"id\": ");
		kb_json_str(&b, box[i]->id);
		kb_buf_str(&b, ", \"runtime\": ");
		kb_json_str(&b, box[i]->runtime);
		kb_buf_str(&b, ", \"bytes\": ");
		json_size(&b, box[i]->bytes ? (long long)box[i]->bytes : -1);
		kb_buf_str(&b, "}");
	}
	kb_buf_str(&b, "]\n}\n");
	fwrite(b.p, 1, b.n, stdout);
	kb_buf_free(&b);
	ki_resolution_free(&r);
}

/* ── look ──────────────────────────────────────────────────────────────── */

/* The accents libkcolor knows, which are the names `theme =` accepts and the
 * global themes org.kdos.<name>.desktop that kdos-plasma-look installs, the
 * desks `desk =` accepts, and the user names the answers check refuses. */
static void look_dump(int json)
{
	KbBuf b = {0};

	if (!json) {
		for (int i = 0; i < kcol_nscheme; i++)
			printf("accent        %-10s %s%s\n", kcol_schemes[i].name,
			       kcol_schemes[i].label,
			       !strcmp(kcol_schemes[i].name, KCOL_DEFAULT_NAME)
				       ? "  (default)"
				       : "");
		for (int i = 0; i < ki_ndesks; i++)
			printf("desk          %s%s\n", ki_desks[i],
			       i ? "" : "  (default)");
		printf("reserved      ");
		for (int i = 0; ki_reserved_names()[i]; i++)
			printf("%s%s", i ? " " : "", ki_reserved_names()[i]);
		printf("\n");
		return;
	}
	kb_buf_str(&b, "{\n  \"accents\": [");
	for (int i = 0; i < kcol_nscheme; i++) {
		kb_buf_printf(&b, "%s\n    {\"name\": ", i ? "," : "");
		kb_json_str(&b, kcol_schemes[i].name);
		kb_buf_str(&b, ", \"label\": ");
		kb_json_str(&b, kcol_schemes[i].label);
		kb_buf_str(&b, ", \"lookandfeel\": ");
		{
			char lnf[96];

			snprintf(lnf, sizeof(lnf), "org.kdos.%s.desktop",
				 kcol_schemes[i].name);
			kb_json_str(&b, lnf);
		}
		kb_buf_printf(&b, ", \"default\": %s}",
			      !strcmp(kcol_schemes[i].name, KCOL_DEFAULT_NAME)
				      ? "true"
				      : "false");
	}
	kb_buf_str(&b, "\n  ],\n  \"desks\": [");
	for (int i = 0; i < ki_ndesks; i++) {
		kb_buf_str(&b, i ? ", " : "");
		kb_json_str(&b, ki_desks[i]);
	}
	kb_buf_str(&b, "],\n  \"reserved_names\": [");
	for (int i = 0; ki_reserved_names()[i]; i++) {
		kb_buf_str(&b, i ? ", " : "");
		kb_json_str(&b, ki_reserved_names()[i]);
	}
	kb_buf_str(&b, "]\n}\n");
	fwrite(b.p, 1, b.n, stdout);
	kb_buf_free(&b);
}

/*
 * THE BOOT PROMPT'S KEYMAP FOR THESE ANSWERS, and what the Encryption page
 * needs to judge a passphrase against it as it is typed: the table row's
 * ASCII characters typed on other keys (`differ`) and non-ASCII characters
 * typed alike (`same`). `judged` is false when ki_console_misses would say
 * -1, and then every passphrase needs the person's word. No passphrase is
 * read or written here.
 */
static void keymap_dump(int json)
{
	char l[64], v[64];
	const KbKeymap *m;
	int judged = ki_console_misses("") == 0;
	KbBuf b = {0};

	snprintf(l, sizeof(l), "%.*s", (int)strcspn(cfg.xkb_layout, ","),
		 cfg.xkb_layout);
	snprintf(v, sizeof(v), "%.*s", (int)strcspn(cfg.xkb_variant, ","),
		 cfg.xkb_variant);
	m = kb_keymap_for(l, v);
	if (!json) {
		printf("keymap        %s\n", ki_console_keymap());
		printf("layout        %s%s%s%s\n", l[0] ? l : "(none)",
		       v[0] ? " (" : "", v, v[0] ? ")" : "");
		printf("judged        %s\n", judged ? "yes" : "no");
		if (judged && m) {
			printf("differ        %s\n", m->differ);
			printf("same          %s\n", m->same);
		}
		return;
	}
	kb_buf_str(&b, "{\n  \"keymap\": ");
	kb_json_str(&b, ki_console_keymap());
	kb_buf_str(&b, ",\n  \"layout\": ");
	kb_json_str(&b, l);
	kb_buf_str(&b, ",\n  \"variant\": ");
	kb_json_str(&b, v);
	kb_buf_printf(&b, ",\n  \"latin\": %s", m && !m->latin ? "false" : "true");
	kb_buf_printf(&b, ",\n  \"judged\": %s", judged ? "true" : "false");
	kb_buf_str(&b, ",\n  \"differ\": ");
	kb_json_str(&b, judged && m ? m->differ : "");
	kb_buf_str(&b, ",\n  \"same\": ");
	kb_json_str(&b, judged && m ? m->same : "");
	kb_buf_str(&b, "\n}\n");
	fwrite(b.p, 1, b.n, stdout);
	kb_buf_free(&b);
}

/*
 * NO PASSWORD REACHES EITHER FORM. cfg carries `userpass` and `rootpass` in
 * the clear — it has to, it is about to call crypt() — and a dump is the kind
 * of output that ends up pasted into a bug report or a CI log. Whether the
 * account HAS a password is the answer to every question the dump exists for.
 */
int ki_dump(const char *what, int json)
{
	if (!strcmp(what, "probe")) {
		probe_system();
		ki_resolve_prefetch();
		dump_payload();
		probe_disks();
		if (json)
			ki_dump_probe_json();
		else
			ki_dump_probe_text();
		return 0;
	}
	if (!strcmp(what, "plan")) {
		if (cfg.plan == PLAN_REPAIR)
			repair_plan_dump(json);
		else
			plan_dump(json);
		return 0;
	}
	if (!strcmp(what, "apps")) {
		apps_dump(json);
		return 0;
	}
	if (!strcmp(what, "look")) {
		look_dump(json);
		return 0;
	}
	if (!strcmp(what, "resolve")) {
		resolve_dump(json);
		return 0;
	}
	if (!strcmp(what, "keymap")) {
		keymap_dump(json);
		return 0;
	}
	if (!strcmp(what, "repair")) {
		if (geteuid() != 0) {
			fprintf(stderr, "kinstall: --dump repair reads the "
					"disks, and needs root\n");
			return 1;
		}
		probe_system();
		probe_disks();
		ki_repair_scan();
		ki_repair_dump(json);
		return 0;
	}
	fprintf(stderr, "kinstall: --dump takes 'probe', 'plan', 'apps', "
			"'resolve', 'look', 'keymap' or 'repair'\n");
	return 2;
}
