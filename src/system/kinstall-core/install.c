/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kinstall-core — the part that writes
 *
 * The work runs in a forked child that speaks one line per event back over a
 * pipe. That keeps the install a plain top-to-bottom program — which is what
 * it is — while the parent stays a single-threaded loop that never blocks on
 * a 4 GB rsync: the terminal wizard's draw loop, or the events stream that the
 * graphical installer reads (events.c). The protocol is deliberately tiny:
 *
 *   S<n>  begin step n        K<n>  skip step n
 *   P<f>  progress 0..1, or -1 for indeterminate
 *   N<s>  one-line note for the current step
 *   L<s>  log line               W<s>  warning: the install carries on
 *   F<s>  fail, with reason      D  all done
 *
 * There is no system() and no shell in this file. Device paths, user names
 * and passwords all reach it from a menu; a shell in the middle would turn
 * every one of them into an injection point.
 * ---------------------------------
 */

#include <crypt.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <limits.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/sysmacros.h>
#include <sys/wait.h>

#include "kinstall-core.h"

Install inst;

/*
 * THE TARGET IS A DIRECTORY OF ITS OWN, never `/mnt` itself. The live
 * session's boot medium is mounted at /mnt/iso and a stick carrying an
 * exported set at /mnt/<name>; a root mounted over /mnt would hide both —
 * the medium's font.bin and the archive the Packs step imports — and the
 * Prepare step's sweep of mounts under the target would unmount them.
 */
#define TARGET "/mnt/kinstall"
/* Slot B's root while it is filled: beside the target and never under it, so
 * the copy of slot A into it cannot meet itself. */
#define TARGET_B "/mnt/kinstall-b"

/* THE WORDS A QUIET BOOT ADDS, on each entry that boots to the desktop: no
 * kernel messages and no console cursor between the boot menu and the login
 * screen, so the splash hands a black screen to the greeter. The verbose and
 * single-user entries leave both out; kdos-bootctl regenerates every entry
 * with the same set. */
#define KI_QUIET "quiet loglevel=3 vt.global_cursor_default=0"

enum {
	S_PREPARE = 0,
	S_PARTITION,
	S_FORMAT,
	S_MOUNT,
	S_COPY,
	S_APPS,
	S_FIRMWARE,
	S_CONFIG,
	S_ACCOUNTS,
	S_THEME,
	S_SLOTB,
	S_BOOT,
	S_FINISH,
	S_COUNT
};

static const struct {
	const char *title;
	const char *detail;
} steps[S_COUNT] = {
	{ "Prepare",     "unmount the target, stop swap" },
	{ "Partition",   "write the GPT layout: ESP, BIOS boot, root" },
	{ "Format",      "encrypt and make the volume group if asked, then the filesystems" },
	{ "Mount",       "attach the target at " TARGET },
	{ "Copy system", "the live system, without the live session" },
	{ "Packs",       "native groups installed, boxed applications recorded for the first login" },
	{ "Firmware",    "what this machine's devices need beyond the medium's firmware" },
	{ "Configure",   "fstab, hostname, keyboard, login screen, services" },
	{ "Accounts",    "users, passwords, sudo, the home" },
	{ "Theme",       "the accent and the desk the first login takes" },
	{ "Slot B",      "the second root, filled for A/B updates" },
	{ "Bootloader",  NULL },
	{ "Finish",      "flush and unmount" },
};

/* A REPAIR'S STEPS, on the plan of that name: the same table, page, log and
 * protocol as an install's, over the system repair.c found. */
enum {
	R_PREPARE = 0,
	R_CHECK,
	R_MOUNT,
	R_BOOT,
	R_PASSWORD,
	R_FINISH,
	R_COUNT
};

static const struct {
	const char *title;
	const char *detail;
	int weight;
} rsteps[R_COUNT] = {
	{ "Prepare",    "find the system and unmount it", 5 },
	{ "Check",      "check its filesystems and mend what can be mended", 60 },
	{ "Mount",      "attach its roots and its EFI system partition", 5 },
	{ "Bootloader", "Limine, the boot menu, the boot state, each slot's kernel", 20 },
	{ "Password",   "a new password for one account", 2 },
	{ "Finish",     "flush and unmount", 5 },
};

static int nsteps(void)
{
	return cfg.plan == PLAN_REPAIR ? R_COUNT : S_COUNT;
}

/* ════════════════════════════════════════════════════════════════════════
 * Parent side
 * ════════════════════════════════════════════════════════════════════════ */

static int step_skipped(int i)
{
	if (cfg.plan == PLAN_REPAIR)
		return (i == R_CHECK && !(cfg.repair & KI_REPAIR_CHECK)) ||
		       (i == R_BOOT && !(cfg.repair & KI_REPAIR_BOOT)) ||
		       (i == R_PASSWORD && !(cfg.repair & KI_REPAIR_PASSWORD));
	if (i == S_PARTITION && !ki_own_layout())
		return 1;
	if (i == S_SLOTB && !ki_ab())
		return 1;
	/* Nothing chosen, or a medium with no catalogue on it — the step says
	 * SKIPPED rather than running and doing nothing, because a step that
	 * always succeeds having done nothing is a step nobody reads. */
	if (i == S_APPS && (!ki_apps_present || ki_apps_route() == APPS_NONE) &&
	    !ki_groups_chosen() && !ki_ports_chosen())
		return 1;
	return 0;
}

/*
 * THE STEPS' WEIGHTS, for a front end's bar over the whole install: each
 * step's expected time in tenths of a second, so the bar moves with the
 * clock. Measured from kinstall.log's timestamps on the live medium's GUI
 * installs onto a virtual disk: Prepare, Partition, Format and Mount take
 * about three seconds between them, the copy of the live tree's 4.8 GiB 50
 * to 56 seconds, slot B's 21 to 28, and the steps after the copy about
 * four. The two copies weigh their bytes at the rates measured,
 * KI_COPY_MIB_S for ki_need_bytes() and KI_SLOTB_MIB_S for the payload less
 * the box store, which slot B's -x copy never enters. Packs weighs its two
 * seconds of recording and, only when a binhost is named and can be reached
 * (ki_packs_reachable: a network, or a binhost on the boot medium or a stick),
 * KI_PACKS_PORT_DS for each port of the chosen native groups and each port
 * picked alone that they do not hold, an allowance no install has measured;
 * otherwise the groups and ports go to groups-pending and
 * nothing downloads. A short step given a share of
 * the copy's time would hold back the bar through the copy and fill a third
 * of it in the last seconds.
 */
#define KI_COPY_MIB_S 90.0
#define KI_SLOTB_MIB_S 190.0
#define KI_PACKS_PORT_DS 10

static int step_weight(int i)
{
	static const int short_ds[S_COUNT] = {
		[S_PREPARE] = 3,  [S_PARTITION] = 10, [S_FORMAT] = 15,
		[S_MOUNT] = 2,	  [S_APPS] = 20,      [S_FIRMWARE] = 3,
		[S_CONFIG] = 3,	  [S_ACCOUNTS] = 3,   [S_THEME] = 2,
		[S_BOOT] = 8,	  [S_FINISH] = 3,
	};
	double mib = 0, rate = 1;
	int w;

	if (i == S_COPY) {
		mib = (double)ki_need_bytes() / (1024.0 * 1024.0);
		rate = KI_COPY_MIB_S;
	} else if (i == S_SLOTB) {
		mib = (double)(ki_sys.payload_kb > ki_sys.appbox_kb
				       ? ki_sys.payload_kb - ki_sys.appbox_kb
				       : 0) /
		      1024.0;
		rate = KI_SLOTB_MIB_S;
	} else if (i == S_APPS) {
		w = short_ds[i];
		for (int k = 0; ki_packs_reachable() && k < ki_nnative; k++)
			if (ki_native[k].chosen)
				w += ki_native[k].nports * KI_PACKS_PORT_DS;
		for (int k = 0; ki_packs_reachable() && k < ki_ports_chosen();
		     k++)
			if (!ki_port_in_chosen_group(ki_port_pick(k)))
				w += KI_PACKS_PORT_DS;
		return w;
	} else {
		return short_ds[i];
	}
	w = (int)(mib / rate * 10 + 0.5);
	return w < 1 ? 1 : w;
}

/* The Partition step's line names what its last partition is: the LVM
 * volume, encrypted when asked, and what it holds, or the root itself; it
 * replaces the table's line, which names the root. At most 80 characters,
 * which the graphical Summary's value column wraps inside itself; a longer
 * line only costs rows, since the column's width is capped. */
static const char *partition_detail(void)
{
	static char d[160];
	const char *swap = ki_wipe_part_swap() ? ", swap" : "";
	const char *head = cfg.plan == PLAN_BESIDE
				   ? "add to the partition table: ESP"
				   : "write the GPT layout: ESP, BIOS boot";

	if (ki_own_layout() && cfg.lvm)
		snprintf(d, sizeof(d), "%s%s, %sLVM volume for %s", head, swap,
			 cfg.luks ? "encrypted " : "",
			 ki_ab() ? "both system slots" : "the root");
	else
		snprintf(d, sizeof(d), "%s%s, %sroot", head, swap,
			 cfg.luks ? "encrypted " : "");
	return d;
}

/* The Packs step's line says what becomes of the native groups chosen: on
 * a medium that names a binary host it can reach, over a network or on the
 * medium itself, they are downloaded and installed, and otherwise they are
 * recorded, as the Summary's rows above the steps say (ki_packs_reachable).
 * The boxed applications are recorded either way, and the first login's
 * notice (kdos-notice) names what each record holds and how it is
 * installed, so the line leaves the command to it. At most 80 characters,
 * as partition_detail's. */
static const char *packs_detail(void)
{
	return ki_packs_reachable()
		? "native groups downloaded and installed, boxed apps recorded "
		  "for the first login"
		: "native groups and boxed apps recorded; the first login says "
		  "how to install each";
}

/* The Bootloader step names only what this firmware gets: a BIOS machine has
 * no NVRAM, so no boot entry is written and the step must not promise one. */
static const char *boot_detail(void)
{
	if (cfg.plan == PLAN_BESIDE)
		return "Limine on KDOS's own ESP and the UEFI boot entry";
	return ki_sys.uefi
		? "Limine on the ESP, the BIOS boot code, the UEFI boot entry"
		: "Limine on the ESP and the BIOS boot code";
}

void install_plan(void)
{
	memset(inst.step, 0, sizeof(inst.step));
	inst.nsteps = nsteps();
	for (int i = 0; i < inst.nsteps; i++) {
		if (cfg.plan == PLAN_REPAIR) {
			inst.step[i].title = rsteps[i].title;
			inst.step[i].detail = rsteps[i].detail;
			inst.step[i].weight = rsteps[i].weight;
			inst.step[i].state = step_skipped(i) ? ST_SKIP
							     : ST_PENDING;
			inst.step[i].frac = -1;
			continue;
		}
		inst.step[i].title = steps[i].title;
		inst.step[i].detail = i == S_PARTITION ? partition_detail()
				      : i == S_APPS ? packs_detail()
				      : i == S_BOOT ? boot_detail()
						    : steps[i].detail;
		inst.step[i].state = step_skipped(i) ? ST_SKIP : ST_PENDING;
		inst.step[i].frac = -1;
		inst.step[i].weight = step_weight(i);
	}
	inst.cur = -1;
	inst.failed = inst.done = inst.running = 0;
	inst.failmsg[0] = 0;
	inst.nwarn = 0;
}

/*
 * A LINE KEPT FOR A SCREEN HOLDS NO CONTROL BYTE: a tab becomes the spaces to
 * the next multiple of 8, as a terminal would set it, and every other C0 byte
 * is dropped. A screen counts a tab as one cell and a VT moves it to the next
 * tab stop, so mke2fs's and efibootmgr's tabbed columns would run past the
 * pane and into the sidebar. The log file keeps the line as it came.
 */
static void screen_line(char *out, size_t n, const char *line)
{
	size_t o = 0, col = 0;

	for (const unsigned char *c = (const unsigned char *)line;
	     *c && o + 1 < n; c++) {
		if (*c == '\t') {
			do {
				out[o++] = ' ';
				col++;
			} while (col % 8 && o + 1 < n);
			continue;
		}
		if (*c < 0x20 || *c == 0x7f)
			continue;
		out[o++] = (char)*c;
		/* A UTF-8 continuation byte is part of the cell before it. */
		if ((*c & 0xc0) != 0x80)
			col++;
	}
	out[o] = 0;
}

void install_log(const char *line)
{
	if (!inst.log)
		inst.log = kb_calloc(LOG_LINES, LOG_COLS);
	screen_line(inst.log[inst.nlog % LOG_LINES], LOG_COLS, line);
	inst.nlog++;
	if (inst.logfd >= 0) {
		char stamp[32];
		time_t t = time(NULL);
		struct tm tm;
		localtime_r(&t, &tm);
		strftime(stamp, sizeof(stamp), "%H:%M:%S", &tm);
		dprintf(inst.logfd, "[%s] %s\n", stamp, line);
	}
}

/*
 * THE INSTALL IS SHIELDED FROM kdos-oomd, the wizard and every process it
 * starts alike: the value is inherited across fork and exec, so the copy's
 * rsync, cryptsetup's key derivation and mkfs carry it too. The copy streams
 * the whole live tree through the page cache, and on a 4 GB machine that
 * stalls memory long enough for the daemon's pressure trigger; it picks the
 * largest process it does not protect, which is rsync, and a killed copy is
 * an install that stops half written. kdos-oomd passes over any process at
 * or below -500. -900 stays above OOM_SCORE_ADJ_MIN, so the kernel's own OOM
 * killer can still end the install when memory is truly gone.
 *
 * Lowering the value needs CAP_SYS_RESOURCE, which root has; without it the
 * write fails, and the Prepare step then refuses the install for not being
 * root.
 */
#define KI_OOM_SCORE_ADJ "-900"

static void shield_from_oomd(void)
{
	int fd = open("/proc/self/oom_score_adj", O_WRONLY | O_CLOEXEC);

	if (fd < 0)
		return;
	if (write(fd, KI_OOM_SCORE_ADJ, sizeof(KI_OOM_SCORE_ADJ) - 1) < 0)
		install_log("could not lower oom_score_adj; kdos-oomd may "
			    "end the install under memory pressure");
	close(fd);
}

/*
 * THE LOG IS READABLE BY `wheel`, mode 0640, so the live session's account,
 * an administrator, can open the file the window's Done page names. It
 * holds commands and their output and never a secret: passwords and the
 * passphrase reach their programs on a pipe, never in argv, and nothing
 * logs them. Set on every open, because O_CREAT's mode reaches only a new
 * file.
 */
static int open_log(void)
{
	int fd = open("/var/log/kinstall.log",
		      O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0640);
	struct group *g;

	if (fd < 0 || geteuid() != 0)
		return fd;
	g = getgrnam("wheel");
	if (g && fchown(fd, 0, g->gr_gid) == 0)
		fchmod(fd, 0640);
	else
		fchmod(fd, 0600);
	return fd;
}

static void handle_line(char *s);

void install_start(int from_step)
{
	int fds[2];
	/* Close-on-exec: the child's end is the event pipe, and every program
	 * the install runs would otherwise inherit it, which lvm names in a
	 * warning on every call. */
	if (pipe2(fds, O_CLOEXEC) < 0) {
		inst.failed = 1;
		inst.t0 = inst.t1 = kb_now_s();
		kb_strlcpy(inst.failmsg, "pipe() failed", sizeof(inst.failmsg));
		return;
	}

	if (!inst.log)
		inst.log = kb_calloc(LOG_LINES, LOG_COLS);
	if (!inst.logfd)
		inst.logfd = open_log();
	if (inst.logfd <= 0)
		inst.logfd = -1;
	/* What the answers lost, before the steps: each once, as a log line
	 * (ki_answer_note()). */
	for (int i = 0; i < ki_answer_notes(); i++) {
		char line[300];

		snprintf(line, sizeof(line), "L%s", ki_answer_note_at(i));
		handle_line(line);
	}
	ki_answer_notes_clear();

	for (int i = from_step; i < nsteps(); i++) {
		inst.step[i].state = step_skipped(i) ? ST_SKIP : ST_PENDING;
		inst.step[i].frac = -1;
		inst.step[i].note[0] = 0;
	}
	inst.failed = 0;
	inst.done = 0;
	inst.failmsg[0] = 0;
	/* A retry keeps the first start: the elapsed time and Done's figure
	 * cover the steps that ran before the failure as well. */
	if (from_step == 0 || inst.t0 == 0)
		inst.t0 = kb_now_s();
	if (!cfg.dry_run)
		shield_from_oomd();

	pid_t pid = fork();
	if (pid < 0) {
		close(fds[0]);
		close(fds[1]);
		inst.failed = 1;
		inst.t1 = kb_now_s();
		kb_strlcpy(inst.failmsg, "fork() failed", sizeof(inst.failmsg));
		return;
	}
	if (pid == 0) {
		close(fds[0]);
		_exit(install_child_main(fds[1], from_step));
	}

	close(fds[1]);
	inst.pid = pid;
	inst.fd = fds[0];
	fcntl(inst.fd, F_SETFL, O_NONBLOCK);
	inst.running = 1;
	inst.cur = from_step;
}

void (*ki_line_hook)(const char *line);

const char *ki_state_name(int st)
{
	switch (st) {
	case ST_PENDING: return "pending";
	case ST_RUNNING: return "running";
	case ST_DONE:    return "done";
	case ST_FAIL:    return "failed";
	case ST_SKIP:    return "skipped";
	}
	return "?";
}

static void handle_line(char *s)
{
	char c = s[0];

	if (ki_line_hook)
		ki_line_hook(s);
	char *arg = s + 1;

	switch (c) {
	case 'S': {
		int n = atoi(arg);
		if (n >= 0 && n < nsteps()) {
			inst.cur = n;
			inst.step[n].state = ST_RUNNING;
			inst.step[n].t0 = kb_now_s();
			inst.step[n].frac = -1;
			/* Close out every earlier step, not just n-1: a skipped
			 * step sits between them often enough (no repartition,
			 * no theme regen) that "the previous one" leaves the
			 * real predecessor spinning for the rest of the run. */
			for (int k = 0; k < n; k++)
				if (inst.step[k].state == ST_RUNNING) {
					inst.step[k].state = ST_DONE;
					inst.step[k].t1 = kb_now_s();
				}
		}
		break;
	}
	case 'K': {
		int n = atoi(arg);
		if (n >= 0 && n < nsteps())
			inst.step[n].state = ST_SKIP;
		break;
	}
	case 'P':
		if (inst.cur >= 0)
			inst.step[inst.cur].frac = atof(arg);
		break;
	case 'N':
		if (inst.cur >= 0)
			kb_strlcpy(inst.step[inst.cur].note, arg,
				 sizeof(inst.step[inst.cur].note));
		break;
	case 'L':
		install_log(arg);
		break;
	case 'W': {
		/* A retried step sends its warning again; it is one warning. */
		int seen = 0;
		char line[LOG_COLS];

		for (int i = 0; i < inst.nwarn; i++)
			if (!strcmp(inst.warn[i], arg))
				seen = 1;
		if (!seen && inst.nwarn < (int)(sizeof(inst.warn) /
						sizeof(inst.warn[0])))
			kb_strlcpy(inst.warn[inst.nwarn++], arg,
				   sizeof(inst.warn[0]));
		snprintf(line, sizeof(line), "warning: %s", arg);
		install_log(line);
		break;
	}
	case 'F':
		inst.failed = 1;
		inst.t1 = kb_now_s();
		kb_strlcpy(inst.failmsg, arg, sizeof(inst.failmsg));
		if (inst.cur >= 0) {
			inst.step[inst.cur].state = ST_FAIL;
			inst.step[inst.cur].t1 = kb_now_s();
		}
		install_log(arg);
		break;
	case 'D':
		for (int i = 0; i < nsteps(); i++)
			if (inst.step[i].state == ST_RUNNING) {
				inst.step[i].state = ST_DONE;
				inst.step[i].t1 = kb_now_s();
			}
		inst.done = 1;
		inst.t1 = kb_now_s();
		break;
	default:
		break;
	}
}

void install_pump(void)
{
	static char buf[8192];
	static size_t len;

	if (!inst.running)
		return;

	for (;;) {
		ssize_t n = read(inst.fd, buf + len, sizeof(buf) - len - 1);
		if (n > 0) {
			len += (size_t)n;
			buf[len] = 0;
			char *start = buf, *nl;
			while ((nl = strchr(start, '\n'))) {
				*nl = 0;
				if (*start)
					handle_line(start);
				start = nl + 1;
			}
			len = strlen(start);
			memmove(buf, start, len + 1);
			if (len + 1 >= sizeof(buf))
				len = 0;
			continue;
		}
		if (n == 0)
			break;		/* EOF                             */
		if (errno == EAGAIN || errno == EWOULDBLOCK)
			return;
		if (errno == EINTR)
			continue;
		break;
	}

	int status = 0;
	waitpid(inst.pid, &status, 0);
	close(inst.fd);
	inst.running = 0;
	inst.fd = -1;

	if (!inst.done && !inst.failed) {
		inst.failed = 1;
		inst.t1 = kb_now_s();
		snprintf(inst.failmsg, sizeof(inst.failmsg),
			 "install process exited unexpectedly (status %d)",
			 WIFEXITED(status) ? WEXITSTATUS(status) : -1);
		if (inst.cur >= 0)
			inst.step[inst.cur].state = ST_FAIL;
	}
}

void install_abort(void)
{
	if (!inst.running)
		return;
	kill(inst.pid, SIGTERM);
	waitpid(inst.pid, NULL, 0);
	close(inst.fd);
	inst.running = 0;
	inst.failed = 1;
	inst.t1 = kb_now_s();
	kb_strlcpy(inst.failmsg, "aborted by user", sizeof(inst.failmsg));
}

/* ════════════════════════════════════════════════════════════════════════
 * Child side
 * ════════════════════════════════════════════════════════════════════════ */

static int wfd = -1;
static char part_esp[96], part_root[192], part_swap[96];
/* The A/B layout's other volumes, empty on any other: slot B's root, the
 * shared home, and the swap volume. */
static char part_b[192], part_home[192], part_swaplv[192];

/* Append into a fixed buffer without the strncat sizing dance. Truncates
 * rather than overflowing; every caller here is building a file we then
 * write, and a silently short file is still better than a smashed stack. */
static void cat(char *dst, size_t cap, const char *src)
{
	size_t n = strlen(dst);
	if (n + 1 >= cap)
		return;
	kb_strlcpy(dst + n, src, cap - n);
}

/*
 * EVERY BYTE THAT STARTS NO WHOLE UTF-8 CHARACTER BECOMES '?'. A command's
 * output may hold any bytes, and a line cut at a buffer's end may stop
 * inside a character; the JSON stream carries the bytes as they are, and a
 * reader that takes JSON as UTF-8 drops a line that is not.
 */
static void utf8_clean(char *s)
{
	unsigned char *p = (unsigned char *)s;

	while (*p) {
		int n = *p < 0x80 ? 0 : *p >= 0xc2 && *p <= 0xdf ? 1 :
			*p >= 0xe0 && *p <= 0xef ? 2 :
			*p >= 0xf0 && *p <= 0xf4 ? 3 : -1;
		/* The second byte's range: no overlong form, no surrogate,
		 * nothing past U+10FFFF. The NUL ends a short one. */
		unsigned char lo = *p == 0xe0 ? 0xa0 : *p == 0xf0 ? 0x90 : 0x80;
		unsigned char hi = *p == 0xed ? 0x9f : *p == 0xf4 ? 0x8f : 0xbf;
		int ok = n >= 0;

		for (int i = 1; ok && i <= n; i++)
			ok = p[i] >= (i == 1 ? lo : 0x80) &&
			     p[i] <= (i == 1 ? hi : 0xbf);
		if (!ok)
			*p++ = '?';
		else
			p += n + 1;
	}
}

static void emit(char kind, const char *fmt, ...)
{
	char buf[1200];
	buf[0] = kind;
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(buf + 1, sizeof(buf) - 2, fmt, ap);
	va_end(ap);
	for (char *p = buf + 1; *p; p++)
		if (*p == '\n' || *p == '\r')
			*p = ' ';
	utf8_clean(buf + 1);
	size_t n = strlen(buf);
	buf[n++] = '\n';
	ssize_t r = write(wfd, buf, n);
	(void)r;
}

/* One static buffer: one call per message. */
const char *ki_root_cmd(const char *cmd)
{
	static char buf[256];

	if (cfg.user_wheel)
		snprintf(buf, sizeof(buf), "`sudo %s`", cmd);
	else
		snprintf(buf, sizeof(buf), "`su -c '%s'` (root's password)",
			 cmd);
	return buf;
}

static void logf_(const char *fmt, ...)
{
	char buf[1024];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	emit('L', "%s", buf);
}

__attribute__((noreturn))
static void fail(const char *fmt, ...)
{
	char buf[512];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	emit('F', "%s", buf);
	_exit(1);
}

/* A BIOS boot path that could not be written: a failure on a machine that
 * booted from legacy BIOS, which has no other way to start the disk, and a
 * warning on UEFI, where the EFI path is complete. */
static void bios_problem(const char *fmt, ...)
{
	char buf[512];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	if (!ki_sys.uefi)
		fail("%s", buf);
	emit('W', "%s", buf);
}

/* ──────────────────────────────────────────────────────────────────────── */

typedef void (*LineParse)(const char *line);

/* How the last program run_limit ran ended, for a message to name: "exit
 * 1", "killed by signal 9, Killed", "not started: fork: …", "printed
 * nothing for 5 minutes and was stopped" or "printed nothing and downloaded
 * nothing for 30 minutes and was stopped". */
static char run_end[160];

/* What run_limit returns for a program it could not start, and for one it
 * stopped, as timeout(1) reports one. */
#define RUN_UNSTARTED (-1)
#define RUN_STOPPED 124
/* How long a stopped program has between SIGTERM and SIGKILL. */
#define RUN_GRACE_S 5

static int run_unstarted(const char *what, int fds[4])
{
	snprintf(run_end, sizeof(run_end), "not started: %s: %s", what,
		 strerror(errno));
	logf_("  (%s)", run_end);
	for (int i = 0; i < 4; i++)
		if (fds[i] >= 0)
			close(fds[i]);
	return RUN_UNSTARTED;
}

/* SIGTERM to the program and everything it started, which share its
 * process group, then SIGKILL to whatever is left after RUN_GRACE_S. */
static void run_stop(pid_t pid, int *status)
{
	kill(-pid, SIGTERM);
	kill(pid, SIGTERM);
	for (int i = 0; i < RUN_GRACE_S * 10; i++) {
		if (waitpid(pid, status, WNOHANG) == pid) {
			kill(-pid, SIGKILL);
			return;
		}
		struct timespec ts = { 0, 100000000 };
		nanosleep(&ts, NULL);
	}
	kill(-pid, SIGKILL);
	kill(pid, SIGKILL);
	waitpid(pid, status, 0);
}

/* ── a line as a terminal draws it (KiTermLine, kinstall-core.h) ─────── */

/* The bytes of the UTF-8 character that starts at s[i], at least 1. */
static size_t term_char_len(const KiTermLine *t, size_t i)
{
	size_t n = 1;

	while (i + n < t->len && ((unsigned char)t->s[i + n] & 0xc0) == 0x80)
		n++;
	return n;
}

void ki_term_end(KiTermLine *t)
{
	while (t->len && (t->s[t->len - 1] == ' ' || t->s[t->len - 1] == '\t'))
		t->len--;
	t->s[t->len] = 0;
	t->cur = 0;
}

int ki_term_feed(KiTermLine *t, unsigned char c, int cr_ends)
{
	if (c == '\n' || (c == '\r' && cr_ends)) {
		ki_term_end(t);
		t->len = 0;
		return 1;
	}
	if (c == '\r') {
		t->cur = 0;
		return 0;
	}
	if (c == '\b') {
		while (t->cur > 0 &&
		       ((unsigned char)t->s[--t->cur] & 0xc0) == 0x80)
			;
		return 0;
	}
	/* A character's first byte drawn over another takes that one's place
	 * whole; its continuation bytes follow it in. */
	if ((c & 0xc0) != 0x80 && t->cur < t->len) {
		size_t old = term_char_len(t, t->cur);

		memmove(t->s + t->cur, t->s + t->cur + old,
			t->len - t->cur - old);
		t->len -= old;
	}
	if (t->len + 1 >= sizeof(t->s))
		return 0;
	memmove(t->s + t->cur + 1, t->s + t->cur, t->len - t->cur);
	t->s[t->cur++] = (char)c;
	t->len++;
	return 0;
}

/* The bytes of the regular files directly in `dir`, -1 when it cannot be
 * read: what a download into it changes while its program prints nothing. */
static long long dir_bytes(const char *dir)
{
	DIR *d = opendir(dir);
	struct dirent *e;
	struct stat st;
	long long n = 0;

	if (!d)
		return -1;
	while ((e = readdir(d)))
		if (fstatat(dirfd(d), e->d_name, &st, AT_SYMLINK_NOFOLLOW) == 0 &&
		    S_ISREG(st.st_mode))
			n += st.st_size;
	closedir(d);
	return n;
}

/* `parse` reads each line the program prints (NULL: each goes to the log),
 * and `tick`, when given, runs each time KI_COPY_TICK_S passes with no
 * output. `quiet_s`, when above 0, is how long the program may print
 * nothing: it then runs in a process group of its own, and the group is
 * stopped (run_stop) and RUN_STOPPED returned once it has been silent that
 * long. `watch`, when not NULL, is a directory the program downloads into:
 * a change in its bytes (dir_bytes) since the last output or the last look
 * counts as output, looked at each time the silence runs out, because curl
 * prints nothing until a file is whole and one file can take longer than
 * `quiet_s` to arrive. A program that could not be started is
 * RUN_UNSTARTED, one a signal ended 128 plus the signal, and either is
 * logged and never a failure here: the caller decides, and run_end says how
 * it ended. */
static int run_limit(char *const argv[], const char *stdin_data,
		     LineParse parse, void (*tick)(void), const int *ok_codes,
		     int nok, int quiet_s, const char *watch)
{
	/* A command longer than a log line goes on, indented, in the next: the
	 * copy's names every path it leaves out. */
	char cmd[1000] = "$ ";
	for (int i = 0; argv[i]; i++) {
		if (i && strlen(cmd) + strlen(argv[i]) + 2 > sizeof(cmd)) {
			logf_("%s", cmd);
			kb_strlcpy(cmd, "    ", sizeof(cmd));
		}
		cat(cmd, sizeof(cmd), argv[i]);
		cat(cmd, sizeof(cmd), " ");
	}
	logf_("%s", cmd);
	kb_strlcpy(run_end, "exit 0", sizeof(run_end));

	if (cfg.dry_run) {
		logf_("  (dry run: not executed)");
		return 0;
	}

	/* Close-on-exec, so only the ends dup2 places on 0, 1 and 2 reach the
	 * program. */
	int fds[4] = { -1, -1, -1, -1 };
	int *out = fds, *in = fds + 2;
	if (pipe2(out, O_CLOEXEC) < 0)
		return run_unstarted("pipe", fds);
	if (stdin_data && pipe2(in, O_CLOEXEC) < 0)
		return run_unstarted("pipe", fds);

	pid_t pid = fork();
	if (pid < 0)
		return run_unstarted("fork", fds);

	if (pid == 0) {
		if (quiet_s > 0)
			setpgid(0, 0);
		dup2(out[1], 1);
		dup2(out[1], 2);
		close(out[0]);
		close(out[1]);
		if (stdin_data) {
			dup2(in[0], 0);
			close(in[0]);
			close(in[1]);
		}
		execvp(argv[0], argv);
		/* Onto the pipe, so the log says which program is missing
		 * rather than an exit 127 its caller reads as the program's
		 * own failure. */
		dprintf(2, "cannot run %s: %s\n", argv[0], strerror(errno));
		_exit(127);
	}
	/* Both sides set the group, so a stop that comes before the child
	 * has run still reaches it. */
	if (quiet_s > 0)
		setpgid(pid, pid);

	close(out[1]);
	if (stdin_data) {
		close(in[0]);
		size_t n = strlen(stdin_data), off = 0;
		while (off < n) {
			ssize_t w = write(in[1], stdin_data + off, n - off);
			if (w <= 0)
				break;
			off += (size_t)w;
		}
		close(in[1]);
	}

	/* Each line as a terminal draws it (KiTermLine): a backspace or a
	 * carriage return draws over what came before, so a counter redrawn in
	 * place is logged as it ends. A program whose lines a parser reads
	 * reports progress with \r (rsync, `kdos update`), and there a \r ends
	 * the line, or the parser sees no update until the copy is done. An
	 * empty line is not logged. */
	char buf[4096];
	KiTermLine line = { .len = 0 };
	ssize_t n;
	struct pollfd pfd = { .fd = out[0], .events = POLLIN };
	double heard = kb_now_s();
	long long seen = quiet_s > 0 && watch ? dir_bytes(watch) : -1;
	int status = 0;
	for (;;) {
		int wait_ms = tick ? (int)(KI_COPY_TICK_S * 1000) : -1;
		if (quiet_s > 0) {
			double left = heard + quiet_s - kb_now_s();
			int left_ms = (int)(left * 1000) + 1;
			if (left <= 0 && watch) {
				long long now = dir_bytes(watch);
				if (now != seen) {
					seen = now;
					heard = kb_now_s();
					continue;
				}
			}
			if (left <= 0) {
				close(out[0]);
				run_stop(pid, &status);
				snprintf(run_end, sizeof(run_end),
					 "printed nothing%s for %d %s and was "
					 "stopped",
					 watch ? " and downloaded nothing" : "",
					 quiet_s % 60 ? quiet_s : quiet_s / 60,
					 quiet_s % 60 ? "seconds" : "minutes");
				logf_("  (%s)", run_end);
				return RUN_STOPPED;
			}
			if (wait_ms < 0 || left_ms < wait_ms)
				wait_ms = left_ms;
		}
		int r = poll(&pfd, 1, wait_ms);

		if (r < 0 && errno == EINTR)
			continue;
		if (r == 0) {
			if (tick)
				tick();
			continue;
		}
		if ((n = read(out[0], buf, sizeof(buf))) < 0 && errno == EINTR)
			continue;
		if (n <= 0)
			break;
		heard = kb_now_s();
		if (quiet_s > 0 && watch)
			seen = dir_bytes(watch);
		for (ssize_t i = 0; i < n; i++) {
			if (!ki_term_feed(&line, (unsigned char)buf[i],
					  parse != NULL) || !line.s[0])
				continue;
			if (parse)
				parse(line.s);
			else
				logf_("%s", line.s);
		}
	}
	ki_term_end(&line);
	if (line.s[0]) {
		if (parse)
			parse(line.s);
		else
			logf_("%s", line.s);
	}
	close(out[0]);

	waitpid(pid, &status, 0);
	int rc;
	if (WIFSIGNALED(status)) {
		rc = 128 + WTERMSIG(status);
		snprintf(run_end, sizeof(run_end), "killed by signal %d, %s",
			 WTERMSIG(status), strsignal(WTERMSIG(status)));
		logf_("  (%s)", run_end);
	} else {
		rc = WIFEXITED(status) ? WEXITSTATUS(status) : 128;
		snprintf(run_end, sizeof(run_end), "exit %d", rc);
	}

	for (int i = 0; i < nok; i++)
		if (rc == ok_codes[i])
			return 0;
	return rc;
}

static int run_full(char *const argv[], const char *stdin_data,
		    LineParse parse, void (*tick)(void), const int *ok_codes,
		    int nok)
{
	return run_limit(argv, stdin_data, parse, tick, ok_codes, nok, 0,
			 NULL);
}

static int run(char *const argv[])
{
	static const int ok[] = { 0 };
	return run_full(argv, NULL, NULL, NULL, ok, 1);
}

/* Same, with a secret on the child's stdin. cryptsetup's `--key-file=-` reads
 * from there, which keeps the passphrase out of argv and therefore out of
 * /proc/<pid>/cmdline. */
static int run_stdin(char *const argv[], const char *secret)
{
	static const int ok[] = { 0 };
	return run_full(argv, secret, NULL, NULL, ok, 1);
}

static void must(char *const argv[])
{
	if (run(argv))
		fail("%s failed (%s)", argv[0], run_end);
}

static void try_(char *const argv[])
{
	int rc = run(argv);
	if (rc)
		logf_("  (ignored: exit %d)", rc);
}

/* ──────────────────────────────────────────────────────────────────────── */

/* The index of a partition within its disk, read from the kernel, or -1 when
 * the node is not a partition. The kernel's own attribute is what makes sdaN,
 * nvme0n1pN and mmcblk0pN one case rather than three naming rules to parse —
 * and the reason the number is measured and never derived from the name. */
static int part_index(const char *part)
{
	/* sysfs is keyed by the kernel's node name, so a link is followed
	 * first: an answer file may name the ESP as /dev/disk/by-id/… or
	 * /dev/disk/by-partuuid/…, which mount and mkfs take and which has no
	 * directory of its own under /sys/class/block. */
	char real[PATH_MAX];
	if (realpath(part, real))
		part = real;

	const char *base = strrchr(part, '/');
	base = base ? base + 1 : part;

	char path[256], buf[32];
	int n = snprintf(path, sizeof(path), "/sys/class/block/%.64s/partition",
			 base);
	if (n < 0 || (size_t)n >= sizeof(path))
		return -1;
	if (kb_read_line_file(path, buf, sizeof(buf)) < 0)
		return -1;

	long idx = strtol(buf, NULL, 10);
	/* DISK_MAX_PARTS is the kernel's own ceiling; anything outside it is a
	 * value this attribute cannot hold and is read as unusable. */
	if (idx < 1 || idx > 256)
		return -1;
	return (int)idx;
}

static void mkpath(const char *fmt, ...)
{
	char path[512];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(path, sizeof(path), fmt, ap);
	va_end(ap);
	if (cfg.dry_run)
		return;
	for (char *p = path + 1; *p; p++) {
		if (*p != '/')
			continue;
		*p = 0;
		mkdir(path, 0755);
		*p = '/';
	}
	mkdir(path, 0755);
}

static void wr(const char *path, const char *fmt, ...)
{
	char full[512];
	snprintf(full, sizeof(full), "%s%s", TARGET, path);
	char body[8192];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(body, sizeof(body), fmt, ap);
	va_end(ap);
	logf_("write %s", full);
	if (cfg.dry_run)
		return;
	if (kb_write_file(full, body) < 0)
		fail("cannot write %s: %s", full, strerror(errno));
}

static int slurp(const char *path, char *buf, size_t cap)
{
	return kb_read_file(path, buf, cap);
}

/* ──────────────────────────────────────────────────────────────────────── */

static void unmount_below(const char *prefix)
{
	for (int pass = 0; pass < 4; pass++) {
		char buf[16384];
		if (slurp("/proc/mounts", buf, sizeof(buf)) < 0)
			return;
		char *save = NULL;
		char victims[16][192];
		int nv = 0;
		for (char *l = strtok_r(buf, "\n", &save); l && nv < 16;
		     l = strtok_r(NULL, "\n", &save)) {
			char dev[128], mnt[192];
			if (sscanf(l, "%127s %191s", dev, mnt) != 2)
				continue;
			if (!strncmp(mnt, prefix, strlen(prefix)))
				kb_strlcpy(victims[nv++], mnt, sizeof(victims[0]));
		}
		if (!nv)
			return;
		/* Deepest first, or the parent umount fails with EBUSY. */
		for (int i = nv - 1; i >= 0; i--) {
			char *a[] = { "umount", "-R", victims[i], NULL };
			try_(a);
		}
	}
}

/*
 * EVERY SWAP AREA BUT ZRAM. A swap partition or file on the disk holds it
 * busy through partitioning and formatting. The compressed swap in RAM
 * holds no disk; turned off, its pages have to come back into a live
 * system's memory and the copy then runs with no swap at all.
 */
static void swapoff_disks(void)
{
	char buf[8192];
	if (slurp("/proc/swaps", buf, sizeof(buf)) < 0)
		return;
	char *save = NULL;
	/* The first line is the column header. */
	char *l = strtok_r(buf, "\n", &save);
	while (l && (l = strtok_r(NULL, "\n", &save))) {
		char dev[192];
		if (sscanf(l, "%191s", dev) != 1 ||
		    !strncmp(dev, "/dev/zram", 9))
			continue;
		char *a[] = { "swapoff", dev, NULL };
		logf_("turning off swap on %s", dev);
		try_(a);
	}
}

static void unmount_disk(const char *disk)
{
	char buf[16384];
	if (slurp("/proc/mounts", buf, sizeof(buf)) < 0)
		return;
	char *save = NULL;
	for (char *l = strtok_r(buf, "\n", &save); l;
	     l = strtok_r(NULL, "\n", &save)) {
		char dev[128], mnt[192];
		if (sscanf(l, "%127s %191s", dev, mnt) != 2)
			continue;
		if (strncmp(dev, disk, strlen(disk)))
			continue;
		char *a[] = { "umount", "-l", mnt, NULL };
		logf_("unmounting %s (%s)", mnt, dev);
		try_(a);
	}
}

/*
 * EVERY MOUNT OF ONE DEVICE, by its device number. A logical volume is
 * mounted under /dev/mapper/<vg>-<lv> and chosen as /dev/<vg>/<lv>, so no
 * comparison of names finds it; the number is the one thing both share.
 */
static void unmount_rdev(dev_t want)
{
	char buf[16384];
	if (slurp("/proc/mounts", buf, sizeof(buf)) < 0)
		return;
	char *save = NULL;
	for (char *l = strtok_r(buf, "\n", &save); l;
	     l = strtok_r(NULL, "\n", &save)) {
		char dev[192], mnt[192];
		struct stat st;
		if (sscanf(l, "%191s %191s", dev, mnt) != 2 ||
		    stat(dev, &st) != 0 || !S_ISBLK(st.st_mode) ||
		    st.st_rdev != want)
			continue;
		char *a[] = { "umount", "-l", mnt, NULL };
		logf_("unmounting %s (%s)", mnt, dev);
		try_(a);
	}
}

static void unmount_dev(const char *path)
{
	struct stat st;
	if (stat(path, &st) == 0 && S_ISBLK(st.st_mode))
		unmount_rdev(st.st_rdev);
}

/*
 * TAKE DOWN EVERYTHING STACKED ON ONE BLOCK DEVICE, top first. The prober
 * activates every volume group, so a disk that carried LVM — a previous
 * install on it is the usual case — arrives at the erase plan with its
 * volumes live, and the kernel will not re-read a partition table under a
 * partition something holds: sfdisk's new table would be written and not
 * seen. A volume's whole group is deactivated, because it is losing a
 * physical volume; a container is closed; any other dm device is removed.
 * An array is named and left, and the partitioning that follows says why.
 */
static void release_holders(const char *name, int depth)
{
	char path[256];
	char **ents;

	if (depth > 8)
		return;
	snprintf(path, sizeof(path), "/sys/class/block/%.64s/holders", name);
	ents = kb_listdir(path, NULL);
	for (char **e = ents; e && *e; e++) {
		char uuid[160] = "", dmname[160] = "", vg[128], lv[128];
		char dev[96], sys[256];
		unsigned ma, mi;

		release_holders(*e, depth + 1);
		if (strncmp(*e, "dm-", 3)) {
			logf_("%s is held by %s — stop it before erasing this "
			      "disk", name, *e);
			continue;
		}
		/* By the number sysfs gives, not by a stat of /dev/dm-N: the
		 * node is devtmpfs's, and a /dev without it still has the
		 * mount to find. */
		snprintf(sys, sizeof(sys), "/sys/block/%.64s/dev", *e);
		if (kb_read_line_file(sys, dev, sizeof(dev)) >= 0 &&
		    sscanf(dev, "%u:%u", &ma, &mi) == 2)
			unmount_rdev(makedev(ma, mi));
		snprintf(sys, sizeof(sys), "/sys/block/%.64s/dm/uuid", *e);
		kb_read_line_file(sys, uuid, sizeof(uuid));
		snprintf(sys, sizeof(sys), "/sys/block/%.64s/dm/name", *e);
		kb_read_line_file(sys, dmname, sizeof(dmname));
		if (!dmname[0])
			continue;
		if (!strncmp(uuid, "LVM-", 4) &&
		    ki_dm_split(dmname, vg, sizeof(vg), lv, sizeof(lv)) == 0) {
			char *a[] = { "lvm", "vgchange", "-an", vg, NULL };
			try_(a);
		} else if (!strncmp(uuid, "CRYPT-", 6)) {
			char *a[] = { "cryptsetup", "close", dmname, NULL };
			try_(a);
		} else {
			char *a[] = { "dmsetup", "remove", dmname, NULL };
			try_(a);
		}
	}
	kb_strv_free(ents);
}

/* The disk itself, then each of its partitions. */
static void release_disk(const char *disk)
{
	char real[PATH_MAX], dir[300];
	const char *base;
	char **ents;

	base = kb_basename(realpath(disk, real) ? real : disk);
	release_holders(base, 0);
	snprintf(dir, sizeof(dir), "/sys/block/%.64s", base);
	ents = kb_listdir(dir, NULL);
	for (char **e = ents; e && *e; e++) {
		char chk[400];
		if (strncmp(*e, base, strlen(base)))
			continue;
		snprintf(chk, sizeof(chk), "%s/%.64s/partition", dir, *e);
		if (kb_path_exists(chk))
			release_holders(*e, 0);
	}
	kb_strv_free(ents);
}

/* ──────────────────────────────────────────────────────────────────────── */

static double rsync_total_pct;
/* What the running copy will carry in all, every name of a hard-linked file
 * counted; 0 when it was not measured. */
static unsigned long long rsync_total_bytes;
/* Of rsync's total, the bytes of the names it makes links and never copies:
 * see THE BYTES LEFT ARE THE BYTES RSYNC COPIES. */
static unsigned long long rsync_link_bytes;
/* Where the running copy's cost lies: see THE FILES ARE COUNTED BY WHAT
 * THEY COST. */
static const KiCopyProfile *rsync_prof;
/* When the running copy started, on the monotonic clock. */
static double rsync_t0;
/* The running copy's last file counts, which every copy resets. */
static KiCopyFiles rsync_files;

/* rsync's progress2 byte count, which it prints with thousands separators
 * when run without -h: 10,544,196,181. */
static unsigned long long rsync_bytes(const char *s)
{
	unsigned long long v = 0;

	for (; *s; s++) {
		if (*s == ',')
			continue;
		if (!isdigit((unsigned char)*s))
			break;
		v = v * 10 + (unsigned long long)(*s - '0');
	}
	return v;
}

/* A size in the binary units every page of the installer writes: KiB
 * under a mebibyte, whole MiB under a gibibyte, GiB to one decimal. */
static void iec_size(unsigned long long b, char *out, size_t n)
{
	if (b >= 1ULL << 30)
		snprintf(out, n, "%.1f GiB", (double)b / (1ULL << 30));
	else if (b >= 1ULL << 20)
		snprintf(out, n, "%llu MiB", b >> 20);
	else
		snprintf(out, n, "%llu KiB", b >> 10);
}

void ki_copy_profile(KiCopyProfile *p, const unsigned char *kind, size_t n,
		     int store)
{
	double units = 0, u = 0;
	size_t m = 0, k = 0;
	int b = 1;

	memset(p, 0, sizeof(*p));
	for (size_t i = 0; i < n; i++) {
		if (!store && (kind[i] & KI_ENT_STORE))
			continue;
		m++;
		units += kind[i] & KI_ENT_FILE ? 1 : KI_COPY_OTHER_W;
	}
	if (!m)
		return;
	for (size_t i = 0; i < n && b <= KI_COPY_PROF; i++) {
		if (!store && (kind[i] & KI_ENT_STORE))
			continue;
		u += kind[i] & KI_ENT_FILE ? 1 : KI_COPY_OTHER_W;
		k++;
		while (b <= KI_COPY_PROF && k * KI_COPY_PROF >= (size_t)b * m)
			p->at[b++] = (float)(u / units);
	}
	p->per_entry = units / (double)m;
	p->ok = 1;
}

/* The fraction of a profile's cost done after fraction `x` of its
 * entries. */
static double copy_prof_at(const KiCopyProfile *p, double x)
{
	double k;
	int i;

	if (x <= 0)
		return 0;
	if (x >= 1)
		return 1;
	k = x * KI_COPY_PROF;
	i = (int)k;
	return p->at[i] + (p->at[i + 1] - p->at[i]) * (k - i);
}

/* Keep one sample of the copy's progress, at most one per `step` seconds;
 * a full set drops every other sample and doubles the step, so the samples
 * stay spread over the whole copy in fixed room. */
static void copy_sample(KiCopyFiles *c, double el, double bytes, double files)
{
	if (c->step <= 0)
		c->step = 0.25;
	if (c->n && el - c->el[c->n - 1] < c->step)
		return;
	if (c->n == KI_COPY_SAMPLES) {
		int k = 0;

		for (int i = 0; i < c->n; i += 2, k++) {
			c->el[k] = c->el[i];
			c->bytes[k] = c->bytes[i];
			c->files[k] = c->files[i];
		}
		c->n = k;
		c->step *= 2;
		if (el - c->el[c->n - 1] < c->step)
			return;
	}
	c->el[c->n] = el;
	c->bytes[c->n] = bytes;
	c->files[c->n] = files;
	c->n++;
}

/* A sample's weight in a fit, `age` seconds older than the newest: half
 * for every `half` seconds, in straight lines between, and none once it
 * is below a millionth. Past that the remainder of the age would be more
 * than `half` and the straight line negative, and a negative weight turns
 * the sums of squares negative and the fit's slopes to nothing. */
static double copy_weight(double age, double half)
{
	double w = 1;

	while (age >= half) {
		w /= 2;
		age -= half;
		if (w < 1e-6)
			return 0;
	}
	return w * (1 - 0.5 * age / half);
}

/* The slope of the seconds on one quantity, with an intercept; 0 when the
 * quantity did not move or the slope comes out negative. */
static double copy_slope(double sxx, double sxt)
{
	return sxx > 0 && sxt > 0 ? sxt / sxx : 0;
}

/* The weighted sums of squares and products about the weighted means of
 * the bytes (b), files (f) and seconds (t) of the samples, each weighed by
 * its age with half-life `half`. */
typedef struct {
	double bb, ff, bf, bt, ft;
} CopySums;

static void copy_sums(const KiCopyFiles *c, double half, CopySums *s)
{
	double mb = 0, mf = 0, mt = 0, sw = 0, w[KI_COPY_SAMPLES];

	memset(s, 0, sizeof(*s));
	for (int i = 0; i < c->n; i++) {
		w[i] = copy_weight(c->el[c->n - 1] - c->el[i], half);
		sw += w[i];
		mb += w[i] * c->bytes[i];
		mf += w[i] * c->files[i];
		mt += w[i] * c->el[i];
	}
	mb /= sw;
	mf /= sw;
	mt /= sw;
	for (int i = 0; i < c->n; i++) {
		double db = c->bytes[i] - mb, df = c->files[i] - mf;
		double dt = c->el[i] - mt;

		s->bb += w[i] * db * db;
		s->ff += w[i] * df * df;
		s->bf += w[i] * db * df;
		s->bt += w[i] * db * dt;
		s->ft += w[i] * df * dt;
	}
}

/* The time left with one cost fitted and the other held at `fc` seconds a
 * file: the cost per byte, or with no file counts (`fleft` < 0) the bytes'
 * alone. -1 when the bytes did not move in the samples' weight, so there
 * is no cost per byte to fit ... */
static double copy_by_bytes(const CopySums *s, double bleft, double fleft,
			    double fc)
{
	double a;

	if (fleft < 0)
		fc = fleft = 0;
	a = copy_slope(s->bb, s->bt - fc * s->bf);
	return a > 0 ? a * bleft + fc * fleft : -1;
}

/* ... and the cost per file with each byte held at `bc` seconds. */
static double copy_by_files(const CopySums *s, double bleft, double fleft,
			    double bc)
{
	double b = copy_slope(s->ff, s->ft - bc * s->bf);

	return b > 0 ? b * fleft + bc * bleft : -1;
}

/* The seconds the rest of the copy takes, from the samples: el = c +
 * a·bytes + b·files fitted by least squares, each sample weighed by its
 * age (copy_weight, half-life KI_COPY_HALF_S), and a·bytes_left +
 * b·files_left, of `btot` bytes and `ftot` files in all. -1 when the
 * samples span less than KI_COPY_SPAN_S seconds, or neither quantity has
 * moved enough, to fit.
 *
 * Both costs are fitted only when the samples can tell them apart: each
 * quantity has moved by a two-hundredth of its total, and the two have not
 * moved in step (r² of one on the other at most 0.99). Otherwise one cost
 * is fitted with the other held at its floor, KI_COPY_FILE_S a file or
 * KI_COPY_BYTE_S a byte, and of the two ways round the lower estimate is
 * taken. A cost fitted on a quantity that has barely moved, or on one that
 * moves in step with the other, takes the whole time as its own: through a
 * run of large files the time per file is the time per large file, which
 * times the small files still to go reads as many minutes when the tail is
 * one. The floor keeps the files left from counting for nothing; the
 * estimate is low by the rest of their cost until the samples show it.
 * The time shown starts from this estimate and counts down toward it
 * (copy_hold). */
static double copy_fit(const KiCopyFiles *c, double bleft, double btot,
		       double fleft, double ftot)
{
	CopySums s;
	double det, a, b, tb, tf, t;
	int bmoved, fmoved;

	if (c->n < 2 || c->el[c->n - 1] - c->el[0] < KI_COPY_SPAN_S)
		return -1;
	bmoved = c->bytes[c->n - 1] - c->bytes[0] >= btot / 200;
	fmoved = fleft >= 0 && c->files[c->n - 1] - c->files[0] >= ftot / 200;
	if (!bmoved && !fmoved)
		return -1;
	copy_sums(c, KI_COPY_HALF_S, &s);
	if (fleft < 0) {
		t = copy_by_bytes(&s, bleft, fleft, 0);
		return t < 0 ? 0 : t;
	}
	tb = copy_by_bytes(&s, bleft, fleft, KI_COPY_FILE_S);
	tf = copy_by_files(&s, bleft, fleft, KI_COPY_BYTE_S);
	if (tb < 0)
		tb = KI_COPY_FILE_S * fleft;
	if (tf < 0)
		tf = KI_COPY_BYTE_S * bleft;
	if (!fmoved || s.ff <= 0) {
		t = tb;
	} else if (!bmoved || s.bb <= 0) {
		t = tf;
	} else if ((det = s.bb * s.ff - s.bf * s.bf) <= 0.01 * s.bb * s.ff) {
		t = tb < tf ? tb : tf;
	} else {
		a = (s.ff * s.bt - s.bf * s.ft) / det;
		b = (s.bb * s.ft - s.bf * s.bt) / det;
		if (a < 0)
			t = copy_slope(s.ff, s.ft) * fleft;
		else if (b < 0)
			t = copy_slope(s.bb, s.bt) * bleft;
		else
			t = a * bleft + b * fleft;
	}
	return t;
}

/* Estimate `t`, made `el` seconds in, into the copy's history: one slot
 * each KI_COPY_HIST_S, holding the lowest and highest made in it. */
static void copy_hist_add(KiCopyFiles *c, double t, double el)
{
	int k = (c->hn + KI_COPY_HIST - 1) % KI_COPY_HIST;

	if (c->hn && el - c->h_el[k] < KI_COPY_HIST_S) {
		if (t < c->h_lo[k])
			c->h_lo[k] = t;
		if (t > c->h_hi[k])
			c->h_hi[k] = t;
		return;
	}
	k = c->hn++ % KI_COPY_HIST;
	c->h_el[k] = el;
	c->h_lo[k] = c->h_hi[k] = t;
}

/* The lowest and highest of the estimates that stood over the `span`
 * seconds before `el`: those made in them and the one standing as they
 * began. 0 when the history does not reach back that far. */
static int copy_hist(const KiCopyFiles *c, double el, double span,
		     double *lo, double *hi)
{
	int n = c->hn < KI_COPY_HIST ? c->hn : KI_COPY_HIST;

	*lo = *hi = c->est;
	for (int i = 0; i < n; i++) {
		int k = (c->hn - 1 - i) % KI_COPY_HIST;

		if (c->h_lo[k] < *lo)
			*lo = c->h_lo[k];
		if (c->h_hi[k] > *hi)
			*hi = c->h_hi[k];
		if (el - c->h_el[k] >= span)
			return 1;
	}
	return 0;
}

/* The time left to show for estimate `t`, `el` seconds in with `done`
 * bytes and `fdone` files copied, `last` on the copy's last line, or -1
 * while the estimate has not settled: see THE TIME SHOWN below. A line
 * (`line` 1) adds its estimate to the history; a tick (ki_copy_tick)
 * passes the last line's estimate and progress again. */
static double copy_hold(KiCopyFiles *c, double t, double el, double done,
			double fdone, int last, int line)
{
	double lo, hi, frac, below, rate, dt = el - c->shown_el;
	int covered;

	if (!c->shown_ok || done > c->shown_bytes || fdone > c->shown_files)
		c->moved_el = el;
	if (line)
		copy_hist_add(c, t, el);
	c->shown_ok = 1;
	c->shown_bytes = done;
	c->shown_files = fdone;
	if (last) {
		c->counting = 1;
		t = 0;
	} else if (!c->counting) {
		covered = copy_hist(c, el, KI_COPY_SETTLE_S, &lo, &hi);
		frac = el / (el + t);
		if (frac < KI_COPY_SETTLED &&
		    (frac < KI_COPY_START || !covered ||
		     hi > lo * (1 + KI_COPY_SPREAD))) {
			c->shown_el = el;
			return -1;
		}
		/* The first figure is the settled estimate. */
		c->counting = 1;
	} else if (el - c->moved_el >= KI_COPY_QUIET_S) {
		t = c->shown;
	} else {
		copy_hist(c, el, KI_COPY_EST_S, &lo, &hi);
		if (c->shown > hi) {
			t = c->shown - dt < hi ? c->shown - dt : hi;
			if (t < c->shown - KI_COPY_FAST * dt)
				t = c->shown - KI_COPY_FAST * dt;
		} else {
			below = hi > 0 ? 1 - c->shown / hi : 0;
			rate = 1 - (1 - KI_COPY_SLOW) * (below - KI_COPY_NEAR) /
					   (KI_COPY_FAR - KI_COPY_NEAR);
			if (rate > 1)
				rate = 1;
			if (rate < KI_COPY_SLOW)
				rate = KI_COPY_SLOW;
			t = c->shown - rate * dt;
		}
	}
	if (!last && t < 1)
		t = c->shown > 0 && c->shown < 1 ? c->shown : 1;
	c->shown = t;
	c->shown_el = el;
	return t;
}

/* The copy line's text for `done` bytes `el` seconds in, `t` seconds
 * left (below 0: "estimating time left") and a payload of `total` less
 * `links` bytes (none when 0). */
static void copy_text(double done, double el, unsigned long long total,
		      unsigned long long links, double t, char *note, size_t n)
{
	char had[24], all[24], rate[40] = "--", left[40] = "estimating time left";

	if (el >= 1) {
		char r[24];

		iec_size((unsigned long long)(done / el), r, sizeof(r));
		snprintf(rate, sizeof(rate), "%s/s", r);
	}
	if (t >= 0) {
		unsigned long long r2 = (unsigned long long)(t + 0.5);
		snprintf(left, sizeof(left), "about %llu:%02llu:%02llu left",
			 r2 / 3600, r2 / 60 % 60, r2 % 60);
	}
	iec_size((unsigned long long)done, had, sizeof(had));
	if (total) {
		iec_size(total > links ? total - links : total, all,
			 sizeof(all));
		snprintf(note, n, "%s of %s, %s, %s", had, all, rate, left);
	} else {
		snprintf(note, n, "%s copied, %s, %s", had, rate, left);
	}
}

/*
 * THE RATE AND THE TIME LEFT ARE KINSTALL'S OWN. rsync's progress2 time
 * field is the time left on its running lines and the time taken on the
 * line it prints as each file ends, which is most of them, and its rate is
 * in its own decimal units. Both are worked out here: the rate is the
 * bytes copied over the seconds since rsync started.
 *
 * THE TIME LEFT IS TWO COSTS: the bytes still to go at a cost per byte, and
 * the files still to go at a cost per file, the two fitted by least squares,
 * with an intercept, on samples of the seconds, bytes and files done
 * (copy_fit). A sample weighs half as much for every KI_COPY_HALF_S seconds
 * it is older than the newest, so the costs are those of the part of the
 * tree being copied now and not an average over the whole copy so far. A
 * live tree copies its large files at the disk's speed and
 * ends in tens of thousands of small ones, where the per-file cost is what
 * takes the time: scaled from bytes alone that tail reads as seconds when
 * it is a minute, and scaled from files alone, at a rate that counts the
 * large files' time as the files', the copy reads two or three times as
 * long as it is. The intercept takes up the seconds rsync spends listing
 * the tree before its first progress line, which an average from the
 * start would spread over every byte and file.
 *
 * A COST THE COPY HAS NOT SHOWN YET IS NOT KNOWN. While the samples cannot
 * tell the two costs apart — a run of large files, or of small ones, so
 * far — the unknown one is held at its floor (copy_fit), and the time left
 * is low by the rest of it: through a tree whose large files all come
 * before its small ones, the small ones' cost shows only when they start,
 * and the estimate takes it in a few seconds later, but a figure once
 * shown does not rise to it (THE TIME SHOWN): it slows, and reads low
 * through the tail. The live tree mixes the two from its first seconds,
 * and its time left is close from early on.
 *
 * Until the samples span KI_COPY_SPAN_S seconds there is nothing to fit,
 * and the note reads "estimating time left". The first time shown is a
 * fitted one: an estimate from the first lines alone, of bytes or of files
 * with the other cost left out, is low, and it would take a rise to
 * correct.
 * With no `files` to fit on, the time left is that estimate from the first
 * progress line on: the bytes', or the files' when that is lower, since
 * the one of the two that has barely moved gives hours.
 *
 * The files left are read from `to-chk=<left>/<total>` only. `ir-chk=` is
 * a list still growing, whose "left" is the part found so far; the copy
 * runs --no-inc-recursive, so rsync prints `to-chk=` from its first line.
 *
 * THE FILES ARE COUNTED BY WHAT THEY COST. `to-chk` counts every entry of
 * rsync's list, and a directory, a symbolic link or a later name of a file
 * costs a fraction of a regular file (KiCopyProfile). The walk's profile
 * turns the entries done into the cost done, read at the same fraction of
 * the list, so the files done and left that the fit sees are in the
 * profile's units: through the live tree's icon themes, where the links
 * outnumber the files, the files left shrink by what they cost and not by
 * their count, and the time left does not charge the links a file's cost.
 *
 * THE BYTES LEFT ARE THE BYTES RSYNC COPIES, which are not the bytes its
 * percentage is of. With -H its total counts every name of a hard-linked
 * file, and it copies the first and makes the others links, at no cost:
 * on the live tree those names are about 15% of its total, so the
 * percentage stops near 85% as the copy ends, and bytes left that cost
 * nothing read as a third more time than there is. The total is rsync's,
 * worked out from its percentage once that is ten or more, less `links`,
 * the bytes of every name after a file's first (probe_payload); before
 * that, `total` less `links`. It is never less than the bytes done, so the
 * bytes shown reach the total as the copy ends. The
 * note's "of" is `total` less `links`, the walk's own figure: one worked
 * out from a whole-number percentage moves by a tenth of a GiB from line to
 * line.
 *
 * rsync prints the file counts only on the line that ends a file; the
 * lines it prints once a second while one large file copies carry none.
 * The files done stand at the last reading through them, and a sample is
 * taken only on a line with counts, where bytes and files are of one
 * moment.
 *
 * THE FRACTION DONE IS OF THE TIME: the seconds so far over those and the
 * time left shown, or the estimate while no figure is shown, once there is
 * an estimate, and of the bytes before that, never less than the last one. A front end's bars follow it, and the live
 * tree's bytes are not spread like its time: two thirds of them go in the
 * first third of the copy, and a bar of bytes would stand near the end for
 * the half minute of small files and links. The time shown reaches 0 as
 * the copy ends, so the fraction reaches 1.
 *
 * THE TIME SHOWN COUNTS DOWN WHILE THE COPY MOVES, AND ONCE SHOWN IT NEVER
 * RISES (copy_hold). Each refit moves the estimate, and a clock that
 * climbs while bytes and files go by reads as a copy going backwards, one
 * that stands still as a copy that has stopped.
 *
 * NO FIGURE IS SHOWN UNTIL THE ESTIMATE SETTLES, and the note reads
 * "estimating time left". The first fits are low on a slower disk and on
 * a tree whose small files have not started, and high behind a slow
 * start, and a figure shown from them would have to rise, or stand, to
 * meet the copy. The estimate has settled once the note's own fraction,
 * the seconds so far over those and the estimate, is KI_COPY_START, and
 * the estimates that stood over the last KI_COPY_SETTLE_S seconds lie
 * within KI_COPY_SPREAD above the lowest of them; or once that fraction
 * is KI_COPY_SETTLED whatever they do. That fraction is of the estimate:
 * the forced settle comes before a fifth of the copy while the estimate
 * is at most 1.31 times the real time left (0.16r/(0.84 + 0.16r) of the
 * copy for an estimate r times it), and an estimate higher than that
 * which still spreads by more than KI_COPY_SPREAD leaves no figure shown
 * past a fifth. The first figure is the estimate then, and from it
 * on only the countdown moves it. While no figure is shown the fraction
 * done is of the estimate, so the bar moves with the copy.
 *
 * THE COUNTDOWN IS SET AGAINST THE ESTIMATE, the highest of those that
 * stood over the last KI_COPY_EST_S seconds. Above it, the time shown
 * falls to it, at least as fast as the clock and at most KI_COPY_FAST
 * times as fast, so a high first figure, or one an estimate has fallen
 * below, is corrected within a second or two wherever it came from.
 * Below it, the time shown counts at the clock while it is within
 * KI_COPY_NEAR of it, and slower the further below, down to KI_COPY_SLOW
 * of the clock from KI_COPY_FAR below it on, which lets the copy catch up
 * with a figure that is low. An estimate a little above the time shown is
 * as often a slow stretch of the copy as a copy slower than shown, and
 * the clock keeps the figure from following it up; one well above is the
 * copy's own pace. The time shown never rises.
 *
 * NO WHOLE SECOND STANDS FOR TWO SECONDS WHILE THE COPY MOVES, which a
 * front end framing once a second would show as three equal frames. rsync
 * prints a line as each file ends and once a second through a large file,
 * so the reader (run_full) ticks each KI_COPY_TICK_S without a line, and
 * a tick (ki_copy_tick) counts the time shown down from the last line's
 * estimate as a line would. A whole second then stands for at most
 * 1/KI_COPY_SLOW + KI_COPY_TICK_S seconds, under two. A copy whose bytes
 * and files have not advanced for KI_COPY_QUIET_S, longer than rsync's
 * second between running lines, is not moving, and keeps its time shown.
 *
 * The time shown is never below one second until the copy's last line
 * (`to-chk=0/N`, or no bytes and no files left), which shows 0:00:00: an
 * estimate that reaches 0 before rsync has finished would show 0:00:00 on
 * a copy still running, and the end of the copy would not be told apart
 * from a stall.
 */
int ki_copy_note(const char *line, double el, unsigned long long total,
		 unsigned long long links, const KiCopyProfile *prof,
		 KiCopyFiles *files, double *frac, char *note, size_t n)
{
	/* 10,544,196,181  45%  45.67MB/s    0:00:12 (xfr#123, to-chk=456/789) */
	char size[32], pct[16];
	const char *chk;
	long fleft = -1, ftotal = 0;
	unsigned long long done;
	double t = -1, btot = 0, bleft = -1, fdone = -1, fl = -1, ft = 0;
	int p;

	if (sscanf(line, "%31s %15s", size, pct) != 2 || !strchr(pct, '%') ||
	    !isdigit((unsigned char)size[0]))
		return 0;
	done = rsync_bytes(size);
	p = atoi(pct);
	chk = strstr(line, "to-chk=");
	if (chk && sscanf(chk + 7, "%ld/%ld", &fleft, &ftotal) != 2)
		fleft = -1;
	if (fleft >= 0 && ftotal >= fleft) {
		if (files) {
			files->left = fleft;
			files->total = ftotal;
		}
	} else if (files && files->total > 0) {
		fleft = files->left;
		ftotal = files->total;
	} else {
		fleft = -1;
	}
	if (fleft >= 0 && prof && prof->ok && ftotal > 0) {
		ft = (double)ftotal * prof->per_entry;
		fdone = ft * copy_prof_at(prof, (double)(ftotal - fleft) /
							(double)ftotal);
		fl = ft - fdone;
	} else if (fleft >= 0) {
		ft = (double)ftotal;
		fdone = (double)(ftotal - fleft);
		fl = (double)fleft;
	}

	if (p >= 10 && p < 100)
		btot = done * 100.0 / (p + 0.5) - (double)links;
	else if (total)
		btot = total > links ? (double)(total - links) : (double)total;
	else if (p > 0)
		btot = done * 100.0 / (p + 0.5) - (double)links;
	if (btot > 0 && btot < done)
		btot = (double)done;
	if (btot > 0)
		bleft = btot - done;
	*frac = btot > 0 ? done / btot : p / 100.0;
	if (*frac > 1)
		*frac = 1;
	if (files && el >= 0 && (chk || fleft < 0))
		copy_sample(files, el, (double)done, fdone >= 0 ? fdone : 0);

	if (el >= 1) {
		/* The first sample is the first progress line. */
		int first = files && files->n;
		double run = first ? el - files->el[0] : el;
		double b0 = first ? files->bytes[0] : 0;
		double f0 = first ? files->files[0] : 0;

		if (files && bleft >= 0)
			t = copy_fit(files, bleft, btot, fl, ft);
		if (!files && run >= 1 && bleft >= 0 && done > b0) {
			t = run * bleft / (done - b0);
			if (fl >= 0 && fdone > f0 && run * fl / (fdone - f0) < t)
				t = run * fl / (fdone - f0);
		}
		if (files && t >= 0) {
			double e = t;

			files->est = e;
			t = copy_hold(files, e, el, (double)done, fdone,
				      fleft == 0 || (bleft <= 0 && fl <= 0), 1);
			*frac = el / (el + (t >= 0 ? t : e));
		}
	}
	if (files) {
		if (*frac < files->frac)
			*frac = files->frac;
		files->frac = *frac;
	}
	copy_text((double)done, el, total, links, t, note, n);
	return 1;
}

int ki_copy_tick(double el, unsigned long long total,
		 unsigned long long links, KiCopyFiles *files, double *frac,
		 char *note, size_t n)
{
	double t;

	if (!files->shown_ok || !files->counting || files->shown <= 0 ||
	    el - files->moved_el >= KI_COPY_QUIET_S)
		return 0;
	t = copy_hold(files, files->est, el, files->shown_bytes,
		      files->shown_files, 0, 0);
	*frac = el / (el + t);
	if (*frac < files->frac)
		*frac = files->frac;
	files->frac = *frac;
	copy_text(files->shown_bytes, el, total, links, t, note, n);
	return 1;
}

/* KINSTALL_COPY_TRACE=<file>: every line a copy's rsync prints is appended
 * to the file as `<seconds since the copy started> <line>`, after a
 * `# <copy> total=<bytes> links=<bytes>` line naming the copy and the
 * figures its time left is given, and a `# prof <per_entry> <at[0]>…`
 * line holding the walk's profile. That is the stream `harness copy`
 * reads, so a copy on real hardware replays in the selftest as it ran. */
static FILE *rsync_trace;

static void copy_trace_start(const char *what)
{
	const char *path = getenv("KINSTALL_COPY_TRACE");

	if (rsync_trace)
		fclose(rsync_trace);
	rsync_trace = path && *path ? fopen(path, "ae") : NULL;
	if (!rsync_trace)
		return;
	fprintf(rsync_trace, "# %s total=%llu links=%llu\n", what,
		rsync_total_bytes, rsync_link_bytes);
	if (rsync_prof && rsync_prof->ok) {
		fprintf(rsync_trace, "# prof %.6f", rsync_prof->per_entry);
		for (int i = 0; i <= KI_COPY_PROF; i++)
			fprintf(rsync_trace, " %.6f", (double)rsync_prof->at[i]);
		fputc('\n', rsync_trace);
	}
}

static void copy_trace_end(void)
{
	if (rsync_trace)
		fclose(rsync_trace);
	rsync_trace = NULL;
}

/*
 * RSYNC'S PROGRESS IS SENT AT MOST EVERY RSYNC_SEND_S, and its last line
 * always. rsync prints a line per file, and a P and N pair for each would
 * be nearly all of an install's stream: hundreds of thousands of lines a
 * front end reads, parses and keeps, which slows the copy behind the pipe.
 * Every line still goes through ki_copy_note; one that comes sooner than
 * RSYNC_SEND_S after the last pair sent is held, and sent when the next is
 * due, on a tick, or when the copy ends (rsync_run).
 */
#define RSYNC_SEND_S 0.1
static double rsync_sent;
static int rsync_held;
static char rsync_note[128];

static void rsync_flush(void)
{
	if (!rsync_held)
		return;
	emit('P', "%.4f", rsync_total_pct);
	emit('N', "%s", rsync_note);
	rsync_held = 0;
	rsync_sent = kb_now_s();
}

static void rsync_parse(const char *line)
{
	char note[128];

	if (rsync_trace)
		fprintf(rsync_trace, "%.3f %s\n", kb_now_s() - rsync_t0, line);
	if (ki_copy_note(line, kb_now_s() - rsync_t0, rsync_total_bytes,
			 rsync_link_bytes, rsync_prof, &rsync_files,
			 &rsync_total_pct, note, sizeof(note))) {
		kb_strlcpy(rsync_note, note, sizeof(rsync_note));
		rsync_held = 1;
		if (kb_now_s() - rsync_sent >= RSYNC_SEND_S)
			rsync_flush();
		return;
	}
	if (line[0] && line[0] != ' ')
		logf_("%s", line);
}

static void rsync_tick(void)
{
	char note[128];

	rsync_flush();
	if (ki_copy_tick(kb_now_s() - rsync_t0, rsync_total_bytes,
			 rsync_link_bytes, &rsync_files, &rsync_total_pct, note,
			 sizeof(note))) {
		emit('P', "%.4f", rsync_total_pct);
		emit('N', "%s", note);
		rsync_sent = kb_now_s();
	}
}

/* One copy through rsync_parse, from a fraction of 0 and no file counts,
 * its clock started now; rsync_total_bytes, rsync_link_bytes and rsync_prof
 * are the caller's. The last line held is sent before it returns. */
static int rsync_run(char *const argv[], const int *ok, int nok)
{
	int rc;

	rsync_total_pct = 0;
	memset(&rsync_files, 0, sizeof(rsync_files));
	rsync_held = 0;
	rsync_sent = 0;
	rsync_t0 = kb_now_s();
	rc = run_full(argv, NULL, rsync_parse, rsync_tick, ok, nok);
	rsync_flush();
	return rc;
}

/* ──────────────────────────────────────────────────────────────────────── */

static const char *hash_password(const char *plain)
{
	static char salt[24];
	unsigned char rnd[12];
	static const char b64[] =
		"./0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

	int fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
	if (fd < 0 || read(fd, rnd, sizeof(rnd)) != (ssize_t)sizeof(rnd)) {
		struct timespec ts;
		clock_gettime(CLOCK_REALTIME, &ts);
		for (size_t i = 0; i < sizeof(rnd); i++)
			rnd[i] = (unsigned char)(ts.tv_nsec >> (i % 4 * 8)) ^
				 (unsigned char)(i * 37 + getpid());
	}
	if (fd >= 0)
		close(fd);

	strcpy(salt, "$6$");
	for (size_t i = 0; i < sizeof(rnd); i++)
		salt[3 + i] = b64[rnd[i] & 63];
	salt[3 + sizeof(rnd)] = '$';
	salt[4 + sizeof(rnd)] = 0;

	char *h = crypt(plain, salt);
	if (!h || h[0] != '$')
		fail("crypt() refused to hash the password");
	return h;
}

/* Rename the owner field of a subordinate-ID file (`/etc/subuid`,
 * `/etc/subgid`). newuidmap and containers/storage look the range up by the
 * user's NAME, so a range left keyed on the live account's name gives the
 * renamed one no mapping and every rootless container — every box — exits
 * before it starts. */
static void rewrite_subid(const char *file, const char *oldu, const char *newu)
{
	char buf[16384], out[16384], path[256];
	size_t ol = strlen(oldu);

	snprintf(path, sizeof(path), "%s%s", TARGET, file);
	if (slurp(path, buf, sizeof(buf)) <= 0)
		return;
	out[0] = 0;
	char *save = NULL;
	for (char *l = strtok_r(buf, "\n", &save); l;
	     l = strtok_r(NULL, "\n", &save)) {
		if (!strncmp(l, oldu, ol) && l[ol] == ':') {
			cat(out, sizeof(out), newu);
			cat(out, sizeof(out), l + ol);
		} else {
			cat(out, sizeof(out), l);
		}
		cat(out, sizeof(out), "\n");
	}
	if (!cfg.dry_run && kb_write_file(path, out) < 0)
		fail("cannot write %s", path);
	logf_("updated %s", path);
}

/* Stop the install when newu is not oldu and the target's passwd or group
 * already holds a line of that name: renaming oldu would leave two entries of
 * one name, and every lookup finds the system's first. */
static void refuse_clash(const char *oldu, const char *newu)
{
	const char *db = ki_account_clash(TARGET, oldu, newu);

	if (db)
		fail("%s already names an account of the system in %s — "
		     "choose another user name", newu, db);
}

/* Rewrite one colon-separated database in place, field by field. Renaming
 * the live user touches passwd, shadow, group (as a member AND as the
 * primary group name) and the subordinate-ID ranges — miss any one of them
 * and the installed system logs nobody in or starts no box. SDDM's
 * `[Autologin] User=` names the same account and is NOT touched here:
 * ki_write_login is its single writer, runs before this step and already
 * writes cfg.username.
 *
 * `admin` is the whole of the Administrator choice. The sudo port's
 * `%wheel ALL=(ALL) ALL`, the polkit admin rules and every root daemon's
 * configuration verbs grant on membership of `wheel`, and the live image ships
 * the account in it — so a non-administrator is taken OUT of `wheel` here, or
 * unticking the box would leave full root through sudo.
 *
 * ONLY `wheel` IS FILTERED. Every other membership is kept and renamed:
 * the devices and the power actions a desktop needs are granted to the active
 * login session by elogind and polkit, not by a group, so what the image put
 * the live account in is what the person's account keeps. */
static void rewrite_accounts(const char *oldu, const char *newu,
			     const char *fullname, const char *userhash,
			     const char *roothash, int admin)
{
	char buf[65536], out[65536];
	char path[256];

	/* A NAME THE TARGET ALREADY HOLDS STOPS THE RENAME before any
	 * database is written: the account would be a second line of that
	 * name, and the first, the system's, is the one every login finds.
	 * The answers check refuses the same names from the live root; this
	 * reads the files the installed system logs in with. */
	refuse_clash(oldu, newu);

	/* passwd */
	snprintf(path, sizeof(path), "%s/etc/passwd", TARGET);
	if (slurp(path, buf, sizeof(buf)) > 0) {
		out[0] = 0;
		char *save = NULL;
		for (char *l = strtok_r(buf, "\n", &save); l;
		     l = strtok_r(NULL, "\n", &save)) {
			char f[7][256], line[1200];
			if (sscanf(l, "%255[^:]:%255[^:]:%255[^:]:%255[^:]:%255[^:]:%255[^:]:%255s",
				   f[0], f[1], f[2], f[3], f[4], f[5], f[6]) == 7 &&
			    !strcmp(f[0], oldu)) {
				snprintf(line, sizeof(line),
					 "%s:%s:%s:%s:%s:/home/%s:%s",
					 newu, f[1], f[2], f[3], fullname, newu,
					 f[6]);
				l = line;
			}
			cat(out, sizeof(out), l);
			cat(out, sizeof(out), "\n");
		}
		if (!cfg.dry_run && kb_write_file(path, out) < 0)
			fail("cannot write %s", path);
		logf_("updated %s", path);
	}

	/* group: both the membership lists and the primary group's own name */
	snprintf(path, sizeof(path), "%s/etc/group", TARGET);
	if (slurp(path, buf, sizeof(buf)) > 0) {
		out[0] = 0;
		char *save = NULL;
		for (char *l = strtok_r(buf, "\n", &save); l;
		     l = strtok_r(NULL, "\n", &save)) {
			char name[128], pw[64], gid[32], mem[512];
			mem[0] = 0;
			int n = sscanf(l, "%127[^:]:%63[^:]:%31[^:]:%511s",
				       name, pw, gid, mem);
			if (n < 3) {
				cat(out, sizeof(out), l);
				cat(out, sizeof(out), "\n");
				continue;
			}
			if (!strcmp(name, oldu))
				kb_strlcpy(name, newu, sizeof(name));

			char newmem[512] = "";
			char *ms = NULL;
			for (char *m = strtok_r(mem, ",", &ms); m;
			     m = strtok_r(NULL, ",", &ms)) {
				if (!admin && !strcmp(name, "wheel") &&
				    (!strcmp(m, oldu) || !strcmp(m, newu)))
					continue;
				if (newmem[0])
					cat(newmem, sizeof(newmem), ",");
				cat(newmem, sizeof(newmem),
				    !strcmp(m, oldu) ? newu : m);
			}
			char line[900];
			snprintf(line, sizeof(line), "%s:%s:%s:%s", name, pw, gid,
				 newmem);
			cat(out, sizeof(out), line);
			cat(out, sizeof(out), "\n");
		}
		if (!cfg.dry_run && kb_write_file(path, out) < 0)
			fail("cannot write %s", path);
		logf_("updated %s", path);
	}

	/* shadow */
	snprintf(path, sizeof(path), "%s/etc/shadow", TARGET);
	if (slurp(path, buf, sizeof(buf)) > 0) {
		out[0] = 0;
		char *save = NULL;
		long days = (long)(time(NULL) / 86400);
		for (char *l = strtok_r(buf, "\n", &save); l;
		     l = strtok_r(NULL, "\n", &save)) {
			char name[128];
			char line[1024];
			if (sscanf(l, "%127[^:]", name) == 1) {
				if (!strcmp(name, oldu) && userhash) {
					snprintf(line, sizeof(line),
						 "%s:%s:%ld:0:99999:7:::",
						 newu, userhash, days);
					l = line;
				} else if (!strcmp(name, "root")) {
					snprintf(line, sizeof(line),
						 "root:%s:%ld:0:99999:7:::",
						 roothash ? roothash : "!", days);
					l = line;
				}
			}
			cat(out, sizeof(out), l);
			cat(out, sizeof(out), "\n");
		}
		if (!cfg.dry_run && kb_write_file(path, out) < 0)
			fail("cannot write %s", path);
		if (!cfg.dry_run)
			chmod(path, 0600);
		logf_("updated %s", path);
	}

	if (strcmp(oldu, newu)) {
		rewrite_subid("/etc/subuid", oldu, newu);
		rewrite_subid("/etc/subgid", oldu, newu);
	}
}

/*
 * ONE ACCOUNT TAKEN OUT OF EVERY DATABASE, for the OEM install: its passwd and
 * shadow lines, its own group, its memberships of every other group and its
 * subordinate-ID ranges. plasma-setup makes the first account on the first
 * boot; a live account left behind would be a second login with the image's
 * published password, and plasma-setup skips its account page on a machine
 * that already has a user.
 */
static void drop_from(const char *file, const char *user, int members)
{
	char buf[65536], out[65536], path[256];
	size_t ul = strlen(user);

	snprintf(path, sizeof(path), "%s%s", TARGET, file);
	if (slurp(path, buf, sizeof(buf)) <= 0)
		return;
	out[0] = 0;
	char *save = NULL;
	for (char *l = strtok_r(buf, "\n", &save); l;
	     l = strtok_r(NULL, "\n", &save)) {
		if (!strncmp(l, user, ul) && l[ul] == ':')
			continue;
		if (members) {
			/* name:pw:gid:a,b,c — the list rebuilt without it. */
			char *c3 = l;
			for (int i = 0; i < 3 && c3; i++) {
				c3 = strchr(c3, ':');
				if (c3)
					c3++;
			}
			if (c3) {
				char mem[1024], kept[1024] = "";
				char *ms = NULL;

				kb_strlcpy(mem, c3, sizeof(mem));
				for (char *m = strtok_r(mem, ",", &ms); m;
				     m = strtok_r(NULL, ",", &ms)) {
					if (!strcmp(m, user))
						continue;
					if (kept[0])
						cat(kept, sizeof(kept), ",");
					cat(kept, sizeof(kept), m);
				}
				*c3 = 0;
				cat(out, sizeof(out), l);
				cat(out, sizeof(out), kept);
				cat(out, sizeof(out), "\n");
				continue;
			}
		}
		cat(out, sizeof(out), l);
		cat(out, sizeof(out), "\n");
	}
	if (!cfg.dry_run && kb_write_file(path, out) < 0)
		fail("cannot write %s", path);
	logf_("removed %s from %s", user, path);
}

static void drop_account(const char *user)
{
	char home[256];

	drop_from("/etc/passwd", user, 0);
	drop_from("/etc/shadow", user, 0);
	if (!cfg.dry_run)
		chmod(TARGET "/etc/shadow", 0600);
	drop_from("/etc/group", user, 1);
	drop_from("/etc/subuid", user, 0);
	drop_from("/etc/subgid", user, 0);
	snprintf(home, sizeof(home), "%s/home/%s", TARGET, user);
	if (kb_path_exists(home)) {
		char *rm[] = { "rm", "-rf", home, NULL };
		try_(rm);
	}
}

/* ══════════════════════════════════════════════════════════════════════ */

/*
 * WHAT THE INSTALL MAY TAKE DOWN: the whole disk on the erase plan, and on the
 * beside plan only what stands on the partitions the install itself added,
 * which are there on a retry and at the end. They are known by the table and
 * not by their numbers alone: with one of them missing, that number may be
 * another system's.
 */
static void release_layout(void)
{
	KiNewPart np[KI_GAP_PARTS];
	const Disk *d = disk_by_path(cfg.disk);
	KiGpt g;
	int n;

	if (cfg.plan == PLAN_WIPE) {
		release_disk(cfg.disk);
		return;
	}
	if (cfg.dry_run || !d || !(n = ki_beside_parts(d, np)))
		return;
	if (ki_gpt_read(cfg.disk, d->sector_size, &g) == KI_GPT_OK &&
	    ki_beside_present(&g, np, n))
		for (int i = 0; i < n; i++) {
			char dev[96], real[PATH_MAX];

			ki_part_name(d->path, np[i].num, dev, sizeof(dev));
			release_holders(kb_basename(realpath(dev, real) ? real
									: dev),
					0);
		}
	ki_gpt_free(&g);
}

static void do_prepare(void)
{
	char why[256];

	emit('N', "checking the target");

	if (!cfg.disk[0])
		fail("no target disk selected");
	/* The front end's own checks ran or did not; these are the rules every
	 * front end shares, asked again before anything is written. */
	if (ki_answers_check(why, sizeof(why)))
		fail("%s", why);
	if (!kb_path_exists(cfg.disk))
		fail("%s has gone away", cfg.disk);
	if (geteuid() != 0)
		fail("kinstall must run as root");
	if (ki_target_check(why, sizeof(why)))
		fail("%s", why);

	if (cfg.luks && !kb_have_prog("cryptsetup"))
		fail("cryptsetup is not installed — cannot create an encrypted "
		     "root");
	if (ki_own_layout() && cfg.lvm && !kb_have_prog("lvm"))
		fail("lvm is not installed — cannot put the root on LVM");
	for (const char **p = (const char *[]){ "mount", "umount",
						"mkfs.vfat", "rsync", NULL };
	     *p; p++)
		if (!kb_have_prog(*p))
			fail("required tool missing: %s", *p);
	if (!kb_have_prog(ki_fs(cfg.fstype)->mkfs))
		fail("required tool missing: %s", ki_fs(cfg.fstype)->mkfs);
	/* The copy's source is this root, so the Bootloader step finds the
	 * payload here or nowhere; asked after the erase, a missing one leaves
	 * a wiped disk that does not start. The two files, not the directory:
	 * an empty /usr/share/limine starts nothing either. A rehearsal places
	 * nothing. */
	if (!cfg.dry_run &&
	    (!kb_path_exists("/usr/share/limine/BOOTX64.EFI") ||
	     !kb_path_exists("/usr/share/limine/limine-bios.sys")))
		fail("no Limine payload (BOOTX64.EFI, limine-bios.sys) in "
		     "/usr/share/limine — the disk would not start");
	/* The Layout page refuses this too; an unattended install never
	 * shows it, and this is before anything is written. */
	if (!ki_sys.uefi && ki_bios_boot_part() < 0)
		fail("this machine starts in legacy BIOS mode and %s has no "
		     "BIOS boot partition — the installed system could not "
		     "start here", cfg.disk);
	if (!ki_sys.uefi && !kb_have_prog("limine"))
		fail("required tool missing: limine — this machine starts in "
		     "legacy BIOS mode and needs its BIOS boot code");

	swapoff_disks();
	unmount_below(TARGET "/");
	unmount_below(TARGET_B "/");
	char *um[] = { "umount", "-R", TARGET, NULL };
	try_(um);
	char *umb[] = { "umount", "-R", TARGET_B, NULL };
	try_(umb);
	/* The beside plan writes only where nothing is mounted: the other
	 * system's filesystems stay as this session has them. */
	if (cfg.plan != PLAN_BESIDE)
		unmount_disk(cfg.disk);
	if (ki_own_layout())
		release_layout();
	else if (cfg.part_root[0])
		/* A logical volume is not under the disk's name. */
		unmount_dev(cfg.part_root);
	mkpath(TARGET);
	emit('P', "1");
}

/* ── the beside plan's table ───────────────────────────────────────────── */

static FILE *table_out;

/* The dump's own lines alone: a warning sfdisk prints beside them would make
 * the copy a script sfdisk refuses to read back. */
static void table_line(const char *line)
{
	static const char *const keys[] = {
		"label:", "label-id:", "device:", "unit:", "first-lba:",
		"last-lba:", "table-length:", "grain:", "sector-size:",
	};
	int ours = !strncmp(line, cfg.disk, strlen(cfg.disk));

	for (size_t i = 0; !ours && i < sizeof(keys) / sizeof(keys[0]); i++)
		ours = !strncmp(line, keys[i], strlen(keys[i]));
	if (ours)
		fprintf(table_out, "%s\n", line);
	else
		logf_("%s", line);
}

/* KI_TABLE_BACKUP, or $KINSTALL_TABLE_BACKUP for a test, which writes no
 * /run. */
static const char *table_path(void)
{
	const char *e = getenv("KINSTALL_TABLE_BACKUP");

	return e && *e ? e : KI_TABLE_BACKUP;
}

/* `sfdisk --dump` of the disk into KI_TABLE_BACKUP, the form `sfdisk <disk>
 * <` restores, so the table that was there outlives anything after this. */
static int table_backup(char *err, size_t n)
{
	static const int ok[] = { 0 };
	char *dump[] = { "sfdisk", "--dump", cfg.disk, NULL };
	const char *path = table_path();
	char dir[PATH_MAX];
	int rc;

	kb_strlcpy(dir, path, sizeof(dir));
	*strrchr(dir, '/') = 0;
	kb_mkdir_p(dir);
	table_out = fopen(path, "we");
	if (!table_out) {
		snprintf(err, n, "cannot keep a copy of the partition table in "
				 "%s: %s", path, strerror(errno));
		return -1;
	}
	rc = run_full(dump, NULL, table_line, NULL, ok, 1);
	if (fclose(table_out) || rc) {
		snprintf(err, n, "cannot keep a copy of %s's partition table",
			 cfg.disk);
		return -1;
	}
	return 0;
}

int ki_beside_write(char *err, size_t n)
{
	KiNewPart np[KI_GAP_PARTS];
	const Disk *d = disk_by_path(cfg.disk);
	char script[512];
	KiGpt was, now;
	Disk again;
	int np_n, rc = -1;

	if (!d || !(np_n = ki_beside_parts(d, np))) {
		snprintf(err, n, "%s has no free space to install into",
			 cfg.disk);
		return -1;
	}
	ki_beside_script(np, np_n, d->sector_size, script, sizeof(script));
	if (!script[0]) {
		snprintf(err, n, "the new partitions' script does not fit");
		return -1;
	}
	logf_("partitions added to %s:", cfg.disk);
	for (char *p = script, *nl; (nl = strchr(p, '\n')); p = nl + 1) {
		*nl = 0;
		logf_("  %s", p);
		*nl = '\n';
	}
	if (ki_gpt_read(cfg.disk, d->sector_size, &was) != KI_GPT_OK) {
		snprintf(err, n, "cannot read %s's partition table", cfg.disk);
		ki_gpt_free(&was);
		return -1;
	}
	if (ki_beside_present(&was, np, np_n)) {
		logf_("%s already holds them", cfg.disk);
		ki_gpt_free(&was);
		return 0;
	}
	/* The free space as the table gives it now, and not as the probe saw
	 * it: another program may have written a partition there since. */
	again = *d;
	ki_disk_gap(&again);
	if (again.gap_start != d->gap_start ||
	    again.gap_sectors != d->gap_sectors ||
	    memcmp(again.gap_num, d->gap_num, sizeof(d->gap_num))) {
		snprintf(err, n, "the partitions on %s changed since it was "
				 "looked at; nothing was written — start the "
				 "installer again", cfg.disk);
		ki_gpt_free(&was);
		return -1;
	}
	if (cfg.dry_run) {
		char *sf[] = { "sfdisk", "--append", cfg.disk, NULL };

		run(sf);
		ki_gpt_free(&was);
		return 0;
	}
	if (table_backup(err, n)) {
		ki_gpt_free(&was);
		return -1;
	}

	/*
	 * --append KEEPS THE TABLE, and the script names no label, start or
	 * number sfdisk would have to choose. --no-reread because the other
	 * system's partitions may be mounted; the kernel is told of the added
	 * ones alone. Never wiped: what sits at the new offsets is cleared
	 * partition by partition in Format, on nodes that end where the free
	 * space does.
	 */
	char *sf[] = { "sfdisk", "--append", "--no-reread", "--wipe", "never",
		       "--wipe-partitions", "never", cfg.disk, NULL };
	static const int ok0[] = { 0 };
	int sf_rc = run_full(sf, script, NULL, NULL, ok0, 1);
	int read = ki_gpt_read(cfg.disk, d->sector_size, &now);

	if (sf_rc)
		snprintf(err, n, "sfdisk could not add the partitions (exit "
				 "%d); the table as it was is in %s", sf_rc,
			 table_path());
	else if (read != KI_GPT_OK || !ki_beside_present(&now, np, np_n) ||
		 !ki_beside_kept(&was, &now, np, np_n))
		snprintf(err, n, "%s's partition table did not come out as "
				 "planned; the table as it was is in %s",
			 cfg.disk, table_path());
	else
		rc = 0;
	ki_gpt_free(&was);
	ki_gpt_free(&now);
	return rc;
}

int ki_beside_undo(char *err, size_t n)
{
	KiNewPart np[KI_GAP_PARTS];
	const Disk *d = disk_by_path(cfg.disk);
	char num[KI_GAP_PARTS][12];
	KiGpt was, now;
	int np_n, rc = -1;

	if (cfg.dry_run || !d || !(np_n = ki_beside_parts(d, np)))
		return 0;
	if (ki_gpt_read(cfg.disk, d->sector_size, &was) != KI_GPT_OK) {
		snprintf(err, n, "cannot read %s's partition table", cfg.disk);
		ki_gpt_free(&was);
		return -1;
	}
	if (!ki_beside_present(&was, np, np_n)) {
		ki_gpt_free(&was);
		return 0;
	}
	/* What the failed install left standing on them comes down first. */
	unmount_below(TARGET_B "/");
	unmount_below(TARGET "/");
	char *umb[] = { "umount", TARGET_B, NULL };
	char *um[] = { "umount", TARGET, NULL };
	if (kb_path_exists(TARGET_B))
		try_(umb);
	if (kb_path_exists(TARGET))
		try_(um);
	release_layout();
	char *sf[8 + KI_GAP_PARTS] = { "sfdisk", "--no-reread", "--wipe",
				       "never", "--delete", cfg.disk };
	for (int i = 0; i < np_n; i++) {
		snprintf(num[i], sizeof(num[i]), "%d", np[i].num);
		sf[6 + i] = num[i];
	}
	static const int ok0[] = { 0 };
	int sf_rc = run_full(sf, NULL, NULL, NULL, ok0, 1);

	if (!sf_rc && ki_gpt_read(cfg.disk, d->sector_size, &now) == KI_GPT_OK) {
		rc = ki_beside_kept(&was, &now, np, np_n) ? 0 : -1;
		ki_gpt_free(&now);
	}
	if (rc)
		snprintf(err, n, "the partitions added to %s could not be "
				 "removed again; the table as it was is in %s",
			 cfg.disk, table_path());
	ki_gpt_free(&was);
	return rc;
}

/* The kernel's nodes for a table just written. udev can be a beat behind
 * sfdisk; the node has to exist before mkfs, and the root is the last
 * partition, so its node is the last to appear. */
static void settle_nodes(void)
{
	char *pp[] = { "partprobe", cfg.disk, NULL };
	try_(pp);
	char *us[] = { "udevadm", "settle", NULL };
	try_(us);

	for (int i = 0; i < 50; i++) {
		char p2[96];	/* same width as part_esp/part_root */
		ki_part_name(cfg.disk, ki_wipe_part_root(), p2, sizeof(p2));
		if (kb_path_exists(p2) || cfg.dry_run)
			break;
		struct timespec ts = { 0, 100000000 };
		nanosleep(&ts, NULL);
	}
}

static void partition_beside(void)
{
	KiNewPart np[KI_GAP_PARTS];
	const Disk *d = disk_by_path(cfg.disk);
	char why[256];
	int n = d ? ki_beside_parts(d, np) : 0;

	emit('N', "adding partitions to the free space of %s", cfg.disk);
	if (ki_beside_write(why, sizeof(why)))
		fail("%s", why);
	settle_nodes();
	/* THE NODE IS THE PARTITION JUST ADDED OR NOTHING IS FORMATTED: a
	 * kernel that kept an older table would give the number to another
	 * extent, and mkfs would run on it. */
	for (int i = 0; i < n && !cfg.dry_run; i++) {
		char dev[96], real[PATH_MAX], sys[PATH_MAX], v[32] = "";
		unsigned long long st;

		ki_part_name(cfg.disk, np[i].num, dev, sizeof(dev));
		if (!realpath(dev, real))
			fail("%s did not appear after it was added", dev);
		snprintf(sys, sizeof(sys), "/sys/class/block/%.64s/start",
			 kb_basename(real));
		kb_read_line_file(sys, v, sizeof(v));
		st = strtoull(v, NULL, 10);
		snprintf(sys, sizeof(sys), "/sys/class/block/%.64s/size",
			 kb_basename(real));
		kb_read_line_file(sys, v, sizeof(v));
		if (st != np[i].start ||
		    strtoull(v, NULL, 10) != np[i].sectors)
			fail("%s is not the partition just added to %s; nothing "
			     "was formatted — restart and install again", dev,
			     cfg.disk);
	}
	emit('P', "1");
}

static void do_partition(void)
{
	char layout[512];

	if (cfg.plan == PLAN_BESIDE) {
		partition_beside();
		return;
	}
	emit('N', "wiping %s", cfg.disk);
	char *wipe[] = { "wipefs", "-a", cfg.disk, NULL };
	must(wipe);

	/*
	 * ONE LINE PER PARTITION, numbered in order, so the order here IS
	 * KI_PART_ESP, KI_PART_BIOS_BOOT, ki_wipe_part_swap() and
	 * ki_wipe_part_root(). sfdisk has no shortcut for the BIOS boot type
	 * and takes its GUID. `V` is sfdisk's name for the Linux LVM type,
	 * which is what a physical volume's partition is marked as.
	 */
	char rtype = cfg.lvm ? 'V' : 'L';
	if (ki_wipe_part_swap())
		snprintf(layout, sizeof(layout),
			 "label: gpt\n,%dM,U\n,%dM,%s\n,%ldM,S\n,,%c\n",
			 KI_ESP_MB, KI_BIOS_BOOT_MB, KI_GUID_BIOS_BOOT,
			 cfg.swap_mb, rtype);
	else
		snprintf(layout, sizeof(layout),
			 "label: gpt\n,%dM,U\n,%dM,%s\n,,%c\n", KI_ESP_MB,
			 KI_BIOS_BOOT_MB, KI_GUID_BIOS_BOOT, rtype);

	logf_("sfdisk layout:");
	for (char *p = layout, *nl; (nl = strchr(p, '\n')); p = nl + 1) {
		*nl = 0;
		logf_("  %s", p);
		*nl = '\n';
	}

	emit('N', "writing the partition table");
	char *sf[] = { "sfdisk", "--wipe", "always", cfg.disk, NULL };
	static const int ok0[] = { 0 };
	int rc = run_full(sf, layout, NULL, NULL, ok0, 1);
	if (rc)
		fail("sfdisk failed (exit %d)", rc);

	settle_nodes();

	/*
	 * THE BIOS BOOT PARTITION STARTS ZEROED. It is raw space, at an offset
	 * an earlier layout of this disk may have given a filesystem, and
	 * `limine bios-install` refuses a partition whose first sector still
	 * reads as FAT or NTFS.
	 */
	char bb[96];
	ki_part_name(cfg.disk, KI_PART_BIOS_BOOT, bb, sizeof(bb));
	logf_("zeroing %s", bb);
	if (!cfg.dry_run) {
		static const char zero[65536];
		int fd = open(bb, O_WRONLY | O_CLOEXEC);
		size_t left = (size_t)KI_BIOS_BOOT_MB << 20;

		if (fd < 0)
			fail("cannot open %s: %s", bb, strerror(errno));
		while (left) {
			ssize_t w = write(fd, zero, left < sizeof(zero)
							     ? left
							     : sizeof(zero));
			if (w <= 0) {
				close(fd);
				fail("cannot zero %s: %s", bb, strerror(errno));
			}
			left -= (size_t)w;
		}
		if (fsync(fd) < 0 || close(fd) < 0)
			fail("cannot zero %s: %s", bb, strerror(errno));
	}
	emit('P', "1");
}

/* The name the container is opened under, on the kernel command line and in
 * /dev/mapper. Fixed rather than configurable: the initramfs has to be told it
 * anyway, and a second knob buys nothing. */
#define LUKS_NAME KI_LUKS_NAME

/* The raw partition holding the LUKS header, once part_root has been redirected
 * at the mapper device. Empty when the install is not encrypted. */
static char luks_part[192];

/* The physical volume of an erase plan on LVM: the root partition, or the
 * container opened on it. Empty when the root is not on LVM. */
static char pv_dev[192];

/* The system a repair works on, in the child: a copy, its partitions as the
 * install's own names for them are set from it. */
static KiFound rep;
static int rep_active;		/* the slot the boot state starts          */
static void repair_load(void);

static void resolve_parts(void)
{
	if (cfg.plan == PLAN_REPAIR) {
		char esp[64], why[256];
		int format;

		repair_load();
		if (!part_esp[0] &&
		    !ki_repair_esp(&rep, esp, sizeof(esp), &format, why,
				   sizeof(why)))
			kb_strlcpy(part_esp, esp, sizeof(part_esp));
		return;
	}
	if (ki_own_layout()) {
		ki_part_name(cfg.disk, ki_wipe_part_esp(), part_esp,
			     sizeof(part_esp));
		if (ki_wipe_part_swap())
			ki_part_name(cfg.disk, ki_wipe_part_swap(), part_swap,
				     sizeof(part_swap));
		ki_part_name(cfg.disk, ki_wipe_part_root(), part_root,
			     sizeof(part_root));
	} else {
		kb_strlcpy(part_esp, cfg.part_esp, sizeof(part_esp));
		kb_strlcpy(part_root, cfg.part_root, sizeof(part_root));
	}
	/*
	 * With LUKS, `part_root` becomes the MAPPER device from here on: the
	 * filesystem, the mount, the fstab UUID and the rsync all belong to what
	 * is inside the container, and only do_format and the boot options ever
	 * need the container itself. Keeping one name for "where the root
	 * filesystem is" is what stops half the installer writing to the wrong
	 * device.
	 */
	if (cfg.luks) {
		kb_strlcpy(luks_part, part_root, sizeof(luks_part));
		snprintf(part_root, sizeof(part_root), "/dev/mapper/%s",
			 LUKS_NAME);
	}
	/*
	 * AND WITH LVM, what was the root becomes the physical volume and the
	 * root moves once more, to the volume. Under LUKS the group is inside
	 * the container, which is the order that asks for one passphrase for
	 * both slots; the initramfs activates on each side of the unlock, so
	 * it finds the group either way.
	 */
	if (ki_own_layout() && cfg.lvm) {
		kb_strlcpy(pv_dev, part_root, sizeof(pv_dev));
		snprintf(part_root, sizeof(part_root), "/dev/%s/%s", KI_VG,
			 KI_LV_A);
	}
	/* The A/B layout's three other volumes, in the same group. */
	if (ki_ab()) {
		snprintf(part_b, sizeof(part_b), "/dev/%s/%s", KI_VG, KI_LV_B);
		snprintf(part_home, sizeof(part_home), "/dev/%s/%s", KI_VG,
			 KI_LV_HOME);
		if (ki_swap_lv_mb())
			snprintf(part_swaplv, sizeof(part_swaplv), "/dev/%s/%s",
				 KI_VG, KI_LV_SWAP);
	}

	logf_("ESP  = %s", part_esp);
	logf_("root = %s", part_root);
	if (luks_part[0])
		logf_("LUKS = %s", luks_part);
	if (pv_dev[0])
		logf_("PV   = %s, group %s", pv_dev, KI_VG);
	if (part_swap[0])
		logf_("swap = %s", part_swap);
	if (part_b[0])
		logf_("B    = %s", part_b);
	if (part_home[0])
		logf_("home = %s", part_home);
	if (part_swaplv[0])
		logf_("swap = %s", part_swaplv);
}

/*
 * THE GROUP AND ITS VOLUMES, on a physical volume that was a partition a
 * moment ago. Every call goes through `lvm <command>` rather than the
 * pvcreate/vgcreate names, which are symlinks an image may not carry.
 *
 * On the A/B layout the slots are made first and at a fixed size, then the
 * swap, and the home takes whatever is left: a home sized by subtraction
 * could come out smaller than the floor ki_ab() promised if LVM rounded the
 * others up. Anywhere else slot A takes the whole group.
 *
 * THE OLD SIGNATURES GO FIRST. The erase plan writes the same layout at the
 * same offsets, so a disk that held an earlier install still has that
 * install's PV label where the new partition starts: pvcreate refuses it, and
 * vgcreate refuses the group name it still carries. A container has just been
 * formatted over its partition and has none.
 */
static void lv_create(const char *name, const char *how, const char *size)
{
	char *lv[] = { "lvm", "lvcreate", "-y", "-W", "y", "-n", (char *)name,
		       (char *)how, (char *)size, (char *)KI_VG, NULL };
	char dev[192];

	emit('N', "%s/%s (%s %s)", KI_VG, name, how, size);
	must(lv);
	snprintf(dev, sizeof(dev), "/dev/%s/%s", KI_VG, name);
	for (int i = 0; i < 50 && !cfg.dry_run && !kb_path_exists(dev); i++) {
		struct timespec ts = { 0, 100000000 };
		nanosleep(&ts, NULL);
	}
	if (!cfg.dry_run && !kb_path_exists(dev))
		fail("%s did not appear after lvcreate", dev);
}

static void make_volume_group(void)
{
	char *pv[] = { "lvm", "pvcreate", "-y", pv_dev, NULL };
	char *vg[] = { "lvm", "vgcreate", "-y", (char *)KI_VG, pv_dev, NULL };
	char *us[] = { "udevadm", "settle", NULL };

	if (!cfg.luks) {
		char *wf[] = { "wipefs", "-a", pv_dev, NULL };
		must(wf);
	}
	emit('N', "volume group %s on %s", KI_VG, pv_dev);
	must(pv);
	must(vg);
	if (ki_ab()) {
		char slot[32], swp[32];

		snprintf(slot, sizeof(slot), "%llum", ki_slot_mb());
		lv_create(KI_LV_A, "-L", slot);
		lv_create(KI_LV_B, "-L", slot);
		if (ki_swap_lv_mb()) {
			snprintf(swp, sizeof(swp), "%llum", ki_swap_lv_mb());
			lv_create(KI_LV_SWAP, "-L", swp);
		}
		lv_create(KI_LV_HOME, "-l", "100%FREE");
	} else {
		lv_create(KI_LV_A, "-l", "100%FREE");
	}
	try_(us);
	emit('P', "0.5");
}

void ki_mkfs_argv(KbArgv *a, const char *fstype, const char *label,
		  const char *dev)
{
	const Filesystem *fs = ki_fs(fstype);

	kb_argv_add(a, fs->mkfs);
	kb_argv_add(a, fs->force);
	kb_argv_add(a, fs->label);
	kb_argv_add(a, label);
	kb_argv_add(a, dev);
	kb_argv_end(a);
}

static void do_format(void)
{
	resolve_parts();

	if (!part_root[0])
		fail("no root partition resolved");
	/* A retried Format meets whatever the failed one opened on this
	 * disk, and luksFormat and pvcreate both refuse a held partition. */
	if (ki_own_layout())
		release_layout();
	/* The device that has to exist now is the one the first command
	 * writes: the container's partition, the physical volume's, or the
	 * root itself. The mapper device and the volume appear later. */
	const char *raw = luks_part[0] ? luks_part
			  : pv_dev[0]  ? pv_dev
				       : part_root;
	if (!cfg.dry_run && !kb_path_exists(raw))
		fail("%s does not exist", raw);

	/*
	 * LUKS2 first, because everything after this point talks to the mapper
	 * device. The passphrase goes in on STDIN both times: an argument would
	 * be readable through /proc/<pid>/cmdline by every process on the
	 * machine for as long as cryptsetup runs.
	 */
	if (cfg.luks) {
		if (!luks_part[0])
			fail("no partition to encrypt");
		emit('N', "luksFormat %s", luks_part);
		char *lf[] = { "cryptsetup", "luksFormat", "--type", "luks2",
			       "--batch-mode", "--key-file=-", luks_part, NULL };
		if (run_stdin(lf, cfg.luks_pass))
			fail("cryptsetup luksFormat failed");

		emit('N', "opening %s as %s", luks_part, LUKS_NAME);
		char *lo[] = { "cryptsetup", "open", "--key-file=-", luks_part,
			       (char *)LUKS_NAME, NULL };
		if (run_stdin(lo, cfg.luks_pass))
			fail("cryptsetup open failed");
		if (!cfg.dry_run && !kb_path_exists(pv_dev[0] ? pv_dev
							       : part_root))
			fail("%s did not appear after unlocking",
			     pv_dev[0] ? pv_dev : part_root);
		emit('P', "0.4");
	}

	if (pv_dev[0])
		make_volume_group();

	emit('N', "mkfs %s on %s", cfg.fstype, part_root);
	KbArgv mk = { 0 };
	ki_mkfs_argv(&mk, cfg.fstype, "KDOS", part_root);
	must((char *const *)mk.v);
	emit('P', "0.6");

	/* An ESP the layout has just made holds nothing to keep, whatever the
	 * answers say of an existing one. */
	if ((cfg.format_esp || cfg.plan == PLAN_BESIDE) && part_esp[0]) {
		emit('N', "mkfs vfat on %s", part_esp);
		char *mv[] = { "mkfs.vfat", "-F", "32", "-n", "KDOS_EFI",
			       part_esp, NULL };
		must(mv);
	} else {
		logf_("keeping the existing ESP filesystem on %s", part_esp);
	}
	emit('P', "0.85");

	if (part_swap[0]) {
		emit('N', "mkswap %s", part_swap);
		char *ms[] = { "mkswap", part_swap, NULL };
		try_(ms);
	}

	/* The A/B layout's other filesystems, made here with the first so every
	 * UUID the boot state and fstab name exists before either is written. */
	if (part_b[0]) {
		emit('N', "mkfs %s on %s", cfg.fstype, part_b);
		KbArgv mb = { 0 };
		ki_mkfs_argv(&mb, cfg.fstype, "KDOS_B", part_b);
		must((char *const *)mb.v);
	}
	if (part_home[0]) {
		emit('N', "mkfs %s on %s", cfg.fstype, part_home);
		KbArgv mh = { 0 };
		ki_mkfs_argv(&mh, cfg.fstype, "KDOS_HOME", part_home);
		must((char *const *)mh.v);
	}
	if (part_swaplv[0]) {
		emit('N', "mkswap %s", part_swaplv);
		char *ms[] = { "mkswap", "-L", "KDOS_SWAP", part_swaplv, NULL };
		must(ms);
	}
	emit('P', "1");
}

static void do_mount(void)
{
	resolve_parts();
	mkpath(TARGET);
	emit('N', "mounting %s at %s", part_root, TARGET);
	char *m[] = { "mount", part_root, TARGET, NULL };
	must(m);

	mkpath(TARGET "/boot/efi");
	if (part_esp[0]) {
		emit('N', "mounting %s at %s/boot/efi", part_esp, TARGET);
		char *me[] = { "mount", part_esp, TARGET "/boot/efi", NULL };
		must(me);
	}
	/* The shared home under the target before the copy, so the box store
	 * the copy carries lands on the volume both slots mount. */
	if (part_home[0]) {
		mkpath(TARGET "/home");
		emit('N', "mounting %s at %s/home", part_home, TARGET);
		char *mh[] = { "mount", part_home, TARGET "/home", NULL };
		must(mh);
		/* And the pack store, bound from it the way fstab binds it
		 * at every boot, so the packs the copy carries land there. */
		mkpath(TARGET KI_SHARED_PACKS);
		mkpath(TARGET "/var/lib/kdos/packs");
		emit('N', "binding %s%s at %s/var/lib/kdos/packs", TARGET,
		     KI_SHARED_PACKS, TARGET);
		char *mb[] = { "mount", "--bind", TARGET KI_SHARED_PACKS,
			       TARGET "/var/lib/kdos/packs", NULL };
		must(mb);
	}
	emit('P', "1");
}

void ki_copy_argv(KbArgv *a, const char *src, const char *dst)
{
	kb_argv_add(a, "rsync");
	kb_argv_add(a, "-aHAX");
	kb_argv_add(a, "-x");		/* never cross into /proc or /sys   */
	kb_argv_add(a, "--numeric-ids");
	kb_argv_add(a, "--info=progress2");
	kb_argv_add(a, "--no-inc-recursive");
	kb_argv_add(a, "--exclude=/dev/*");
	kb_argv_add(a, "--exclude=/proc/*");
	kb_argv_add(a, "--exclude=/sys/*");
	kb_argv_add(a, "--exclude=/tmp/*");
	kb_argv_add(a, "--exclude=/run/*");
	kb_argv_add(a, "--exclude=/mnt/*");
	kb_argv_add(a, "--exclude=/media/*");
	kb_argv_add(a, "--exclude=/lost+found");
	/*
	 * THE LIVE SESSION'S RECORD STAYS ON THE MEDIUM. Every file under
	 * /var/log and /var/cache was written by the live boot — the image
	 * ships those trees as directories alone — so copied, the installed
	 * system's syslog and `last` open with a session it never ran, and
	 * this run's own kinstall.log among them. The directories are kept:
	 * packages own them, and `kpkg check` reports a missing one. Rules
	 * match in order, so the directory include comes before the exclude.
	 */
	kb_argv_add(a, "--include=/var/log/**/");
	kb_argv_add(a, "--exclude=/var/log/**");
	kb_argv_add(a, "--include=/var/cache/**/");
	kb_argv_add(a, "--exclude=/var/cache/**");
	/*
	 * NOR ROOT'S HISTORY. Shell and atuin history, and root's caches, are
	 * what was typed and run before the install — a password passed on a
	 * command line among it.
	 */
	kb_argv_add(a, "--exclude=/root/.bash_history");
	kb_argv_add(a, "--exclude=/root/.cache/***");
	kb_argv_add(a, "--exclude=/root/.local/share/atuin/***");
	/*
	 * NOR THE LIVE SESSION. The live account's home is the desktop that ran
	 * this install: its panel layout, its wallet, its file index, the
	 * welcome tour marked as seen, its recent files and history. Carried
	 * over, the installed account's first login would find a layout already
	 * laid out — the desk chosen here never applied — and the tour already
	 * shown. Two things are kept: bat's syntax cache, which the image
	 * built, and the box store (ki_store_paths) when ki_store_kept(). The
	 * Accounts step fills the rest of the home from /etc/skel, as a new
	 * account's is.
	 *
	 * Rules match in order and a directory must be included for anything
	 * under it to be reached, so each kept path's parents come first. A
	 * kept path is named bare, which matches it as a file or a directory,
	 * and followed by a slash and three stars, which match everything
	 * under a directory.
	 */
	kb_argv_add(a, "--include=/home/" KI_LIVE_USER "/");
	kb_argv_add(a, "--include=/home/" KI_LIVE_USER "/.cache/");
	kb_argv_add(a, "--include=/home/" KI_LIVE_USER "/.cache/bat/***");
	for (int i = 0; ki_store_kept() && ki_store_paths[i]; i++) {
		const char *p = ki_store_paths[i];

		for (const char *c = strchr(p, '/'); c; c = strchr(c + 1, '/'))
			kb_argv_addf(a, "--include=/home/" KI_LIVE_USER "/%.*s/",
				     (int)(c - p), p);
		kb_argv_addf(a, "--include=/home/" KI_LIVE_USER "/%s", p);
		kb_argv_addf(a, "--include=/home/" KI_LIVE_USER "/%s/***", p);
	}
	kb_argv_add(a, "--exclude=/home/" KI_LIVE_USER "/**");
	/*
	 * NOR WHAT THE LIVE BOOT STEP ADDED. The "Install KDOS" entry and the
	 * polkit rule that lets the live session start an install without a
	 * password are written onto the medium's overlay at every live boot
	 * (63_live-installer.sh); on an installed system the entry would offer
	 * to rerun the installer over the disk the machine boots from, and the
	 * rule would let any session do it unasked.
	 */
	kb_argv_add(a, "--exclude=/usr/share/applications/kdos-installer.desktop");
	kb_argv_add(a, "--exclude=/etc/polkit-1/rules.d/49-kdos-installer-live.rules");
	/*
	 * PER-MACHINE IDENTITY IS NOT COPIED. Both of these are generated on
	 * first boot only when absent (fs/etc/init.d/40_dbus.sh,
	 * fs/etc/init.d/70_sshd.sh), so a copy from the live session would be
	 * adopted by the installed system and never regenerated: every machine
	 * installed from one medium would answer GetMachineId with the same
	 * UUID and present the same SSH host keys.
	 */
	kb_argv_add(a, "--exclude=/var/lib/dbus/machine-id");
	kb_argv_add(a, "--exclude=/etc/ssh/ssh_host_*");
	/*
	 * NOR ARE THE LIVE ACCOUNTS' BACKUP FILES. shadow's tools write
	 * passwd-, group-, shadow- and gshadow- beside each file they change,
	 * and a password set in the live session lands in them; the installer
	 * writes the accounts themselves, never these copies.
	 */
	kb_argv_add(a, "--exclude=/etc/passwd-");
	kb_argv_add(a, "--exclude=/etc/group-");
	kb_argv_add(a, "--exclude=/etc/shadow-");
	kb_argv_add(a, "--exclude=/etc/gshadow-");
	kb_argv_add(a, src);
	kb_argv_add(a, dst);
	kb_argv_end(a);
}

static void do_copy(void)
{
	KbArgv argv = { 0 };

	ki_copy_argv(&argv, "/", TARGET "/");

	emit('N', "copying the live tree");
	emit('P', "0");
	rsync_total_bytes = ki_need_bytes();
	rsync_link_bytes = ki_store_kept() ? ki_sys.link_extra_bytes
					   : ki_sys.link_extra_bytes -
						     ki_sys.link_extra_appbox_bytes;
	rsync_prof = ki_store_kept() ? &ki_sys.copy_prof : &ki_sys.copy_prof_sys;
	copy_trace_start("root");

	/* 24 is "some files vanished before transfer" — on a live system with
	 * a running session that is the normal case, not a failure. */
	static const int ok[] = { 0, 24 };
	int rc = rsync_run((char *const *)argv.v, ok, 2);
	copy_trace_end();
	if (rc)
		fail("rsync failed (exit %d)", rc);

	/* The excluded pseudo-directories still have to exist in the target. */
	static const char *dirs[] = { "dev", "proc", "sys", "run", "tmp", "mnt",
				      "media", NULL };
	for (int i = 0; dirs[i]; i++)
		mkpath("%s/%s", TARGET, dirs[i]);
	if (!cfg.dry_run)
		chmod(TARGET "/tmp", 01777);

	emit('P', "1");
}

/* The root the Packs and Firmware steps install into: the target, or the
 * selftest's own directory (ki_packs_run). */
static const char *packs_root = TARGET;

int ki_fetch_timeout_s = KI_FETCH_TIMEOUT_S;
int ki_native_timeout_s = KI_NATIVE_TIMEOUT_S;

/* Whether the release's binhost index is in the target's cache: fetched once,
 * by the first step that needs it, and read by the next. -1 is not yet asked. */
static int index_state = -1;
/* Set when the fetch found no binhost named at all — an image built from a
 * tree that names no release, with no `binhost =` in update.conf — which is
 * no network failure, and the warnings must not read as one. */
static int index_unnamed;
/* Set when `kdos update fetch` found no network at all (its "the network
 * could not be reached" line): the warning then says so, rather than sending
 * the account to the log for the one fact it needs. */
static int index_offline;

static void index_parse(const char *line)
{
	logf_("%s", line);
	if (strstr(line, "no binhost is named"))
		index_unnamed = 1;
	if (strstr(line, "the network could not be reached"))
		index_offline = 1;
}

/* Why there is no index, as the head of a warning. */
static const char *index_why(void)
{
	if (index_unnamed)
		return "this image names no package server";
	if (index_offline)
		return "no network was found, so the list of the release's "
		       "packages could not be fetched";
	return "the list of the release's packages could not be fetched "
	       "(/var/log/kinstall.log says why)";
}

/* THE CACHE IS THE TARGET'S OWN: the live system's is in RAM, and a group of a
 * few gigabytes downloaded there would fill it. The installed machine then
 * starts with its release's index in place. The fetch's outcome goes into the
 * target's update.state beside it: on the live root's, a `binhost ok` with no
 * index under it stops kdos-sysupdated fetching one for its --refresh-after,
 * and Make It Yours in the same live session finds no package list. KDOS_UPDATE_CACHE and
 * KDOS_UPDATE_STATE stay set until the Firmware step ends, so every `kdos`
 * between reads and writes there. */
static const char *cache_path(void)
{
	static char cache[512];

	snprintf(cache, sizeof(cache), "%s/var/lib/kdos/binhost", packs_root);
	return cache;
}

static int fetch_index(void)
{
	const char *cache = cache_path();
	char state[512];

	snprintf(state, sizeof(state), "%s/var/lib/kdos/update.state",
		 packs_root);
	setenv("KDOS_UPDATE_CACHE", cache, 1);
	setenv("KDOS_UPDATE_STATE", state, 1);
	if (index_state < 0) {
		char *fetch[] = { "kdos", "update", "fetch", "--binhost-only",
				  NULL };

		static const int ok[] = { 0 };

		mkpath("%s", cache);
		index_state = run_limit(fetch, NULL, index_parse, NULL, ok, 1,
					ki_fetch_timeout_s, NULL) == 0;
	}
	return index_state;
}

/*
 * THE PACKS STEP'S NOTE AND FRACTION, from what `kdos update install` prints
 * for a group: `==> <group>: <port> (<k> of <n>)` as each member starts,
 * `==> downloading <file> (<size>)` and `==> installing <pkg> (…)` within it.
 * Without them the step sits on an empty note and a still bar for the whole
 * download, which on a slow network reads as a hang. The fraction is the
 * groups done plus the members done of the one going in; every line still
 * goes to the log.
 */
static int native_at, native_of;
static char native_id[64];

static void native_parse(const char *line)
{
	char grp[64], port[128], what[256];
	int k, m;

	logf_("%s", line);
	if (strncmp(line, "==> ", 4))
		return;
	line += 4;
	if (sscanf(line, "%63[^:]: %127s (%d of %d)", grp, port, &k, &m) == 4 &&
	    !strcmp(grp, native_id) && k >= 1 && m >= k) {
		emit('N', "%s: %s (%d of %d)", native_id, port, k, m);
		if (native_of > 0)
			emit('P', "%.4f", ((double)native_at +
					   (double)(k - 1) / m) / native_of);
		return;
	}
	if (!strncmp(line, "downloading ", 12) ||
	    !strncmp(line, "installing ", 11)) {
		kb_strlcpy(what, line, sizeof(what));
		emit('N', "%s: %s", native_id, what);
	}
}

/*
 * WHAT THE TARGET KEEPS FREE PAST THE GROUPS, in MiB: `kdos update
 * install`'s own 128 MiB floor (ROOT_KEEP in update.c), and the swap file
 * when the plan makes one, which Configure makes after this step. A group
 * that took that room would leave the machine with no swap. Passed to
 * `kdos update install` as --keep, which measures each group whole against
 * the target's free space less this before its first member.
 */
#define PACKS_FLOOR_MB 128

static long packs_keep_mb(void)
{
	long mb = PACKS_FLOOR_MB;

	if (cfg.swap == SWAP_FILE && cfg.swap_mb > 0 && !ki_ab())
		mb += cfg.swap_mb;
	return mb;
}

/* 0 when the target has more free than it keeps (packs_keep_mb), so a
 * group may be measured against the rest; -1 with the warning's reason in
 * `why` when it has not, and the group is not run at all. A target that
 * cannot be measured is left to `kdos update install`'s own check. */
static int packs_room(long keep_mb, char *why, size_t n)
{
	struct statvfs sv;
	unsigned long long avail, keep = (unsigned long long)keep_mb << 20;
	char f[32];

	if (cfg.dry_run || statvfs(packs_root, &sv) != 0)
		return 0;
	avail = (unsigned long long)sv.f_bavail * sv.f_frsize;
	if (avail > keep)
		return 0;
	kb_strlcpy(f, kb_human_size(avail), sizeof(f));
	if (keep_mb > PACKS_FLOOR_MB)
		snprintf(why, n, "the new system has %s free, and keeps %s of "
			 "it for its %ld MiB swap file and the system", f,
			 kb_human_size(keep), cfg.swap_mb);
	else
		snprintf(why, n, "the new system has %s free, and keeps %s of "
			 "it free", f, kb_human_size(keep));
	return -1;
}

/*
 * THE NATIVE GROUPS AND PORTS GO IN NOW, when the network answers. The live
 * system takes its own release's binhost index (`kdos update fetch
 * --binhost-only`: a newer release's packages are built against a newer base
 * than the one being installed), and `kdos update install --keep <MiB> --root
 * <target> <name>` puts each chosen group's packages, then each picked port
 * no chosen group holds, into the new system, prebuilt, with its world set
 * and origin file under the target, so the installed machine updates them
 * like anything else installed on purpose. One call a name: a port two picks
 * name, a group's member picked again, goes in once.
 *
 * NOTHING A PICK DOES STOPS THE INSTALL: the system is installed and boots
 * without it. A group or port that does not go in (a refusal, a failed
 * download, a full target, a crash or a kill, KI_NATIVE_TIMEOUT_S of
 * silence, no `kdos` at all), one the target has no room left for
 * (packs_room), and every pick when the index cannot be had, is a warning
 * naming it and a line of the target's /var/lib/kdos/groups-pending for
 * `kdos update install --pending` (as ki_root_cmd names it to the account),
 * which takes a port's name there as it takes a group's id.
 */
typedef struct {
	const char *name;	/* the group id or port `kdos update` takes  */
	const char *title;	/* what the step's note calls it             */
	int group;
} NativePick;

static int native_picks(NativePick *p, int max)
{
	int n = 0;

	for (int i = 0; i < ki_nnative && n < max; i++)
		if (ki_native[i].chosen)
			p[n++] = (NativePick){ ki_native[i].id,
					       ki_native[i].title, 1 };
	for (int i = 0; i < ki_ports_chosen() && n < max; i++)
		if (!ki_port_in_chosen_group(ki_port_pick(i)))
			p[n++] = (NativePick){ ki_port_pick(i),
					       ki_port_pick(i), 0 };
	return n;
}

static void do_native(void)
{
	KbBuf b = {0};
	NativePick pick[MAX_NATIVE + MAX_PORT_PICKS];
	char path[512], keep[32], why[256];
	char ids[sizeof(cfg.groups) + sizeof(cfg.ports)] = "";
	int n = native_picks(pick, (int)(sizeof(pick) / sizeof(pick[0])));
	int pend = 0, online, rc, nports = 0;
	long keep_mb = packs_keep_mb();

	native_at = 0;
	if (!n) {
		emit('L', "no native groups or ports chosen");
		return;
	}
	/* A PICKED PORT THE LIVE ROOT HOLDS IS NO PICK: the copy has put it in
	 * the new system already. Online `kdos update install` would find it
	 * installed and do nothing; offline it would be recorded pending, and
	 * the first login would offer as waiting a program that is there. */
	for (int i = 0, k = 0, m = n; i < m; i++) {
		if (!pick[i].group && ki_port_installed(pick[i].name)) {
			emit('L', "port %s is in the system already",
			     pick[i].name);
			n--;
			continue;
		}
		pick[k++] = pick[i];
	}
	if (!n)
		return;
	for (int i = 0; i < n; i++) {
		if (ids[0])
			cat(ids, sizeof(ids), " ");
		cat(ids, sizeof(ids), pick[i].name);
		nports += !pick[i].group;
	}
	online = fetch_index();
	if (!online)
		emit('W', "%s; the chosen %s (%s) are recorded and install "
			  "later with %s", index_why(),
		     nports == n ? "ports" : nports ? "groups and ports"
						    : "groups",
		     ids, ki_root_cmd("kdos update install --pending"));
	snprintf(keep, sizeof(keep), "%ld", keep_mb);
	kb_buf_printf(&b, "# Native groups and ports chosen during the install "
			  "and not yet installed.\n# %s installs them.\n",
		      ki_root_cmd("kdos update install --pending"));
	for (int i = 0; i < n; i++) {
		const char *kind = pick[i].group ? "group " : "";

		if (online && packs_room(keep_mb, why, sizeof(why)) != 0) {
			emit('W', "%s%s was not installed: %s; it is recorded "
				  "for %s", kind, pick[i].name, why,
			     ki_root_cmd("kdos update install --pending"));
			native_at++;
			emit('P', "%.4f", (double)native_at / n);
		} else if (online) {
			char *inst[] = { "kdos", "update", "install", "--prebuilt",
					 "--keep", keep, "--root",
					 (char *)packs_root,
					 (char *)pick[i].name, NULL };
			static const int ok[] = { 0 };

			emit('L', "%s %s%s (%s)",
			     cfg.dry_run ? "would install" : "installing",
			     pick[i].group ? "group " : "port ", pick[i].name,
			     pick[i].title);
			kb_strlcpy(native_id, pick[i].name, sizeof(native_id));
			native_of = n;
			emit('N', "%s (%d of %d)", pick[i].title,
			     native_at + 1, n);
			emit('P', "%.4f", (double)native_at / n);
			rc = run_limit(inst, NULL, native_parse, NULL, ok, 1,
				       ki_native_timeout_s, cache_path());
			native_at++;
			emit('P', "%.4f", (double)native_at / n);
			if (rc == 0)
				continue;
			emit('W', "%s%s did not install (%s); it is recorded "
				  "for %s", kind, pick[i].name, run_end,
			     ki_root_cmd("kdos update install --pending"));
		}
		kb_buf_printf(&b, "%s\n", pick[i].name);
		pend++;
	}
	if (pend) {
		snprintf(path, sizeof(path), "%s/var/lib/kdos/groups-pending",
			 packs_root);
		mkpath("%s/var/lib/kdos", packs_root);
		if (!cfg.dry_run && kb_write_all(path, b.p, b.n) < 0)
			emit('W', "the pending groups and ports could not be "
				  "recorded in %s — install them from Discover "
				  "after the first login", path);
	}
	kb_buf_free(&b);
}

/*
 * The chosen applications.
 *
 * NOTHING IS BAKED ONTO THE MEDIUM, and nothing is built here: `kdos-appbox`
 * has no target root, so an import or a build run now would land in the live
 * session's pack store and container storage and end with the medium. The
 * selection is recorded in the target's /var/lib/kdos/apps-pending, and the
 * first login offers to build it; `kdos app install --pending` does the same
 * from a terminal. The native groups follow, in do_native().
 *
 * EITHER WAY THE STORE'S DIRECTORIES ARE MADE. kdos-packd sets the staging
 * mode at startup, but a first boot that inherited 0755 would refuse an import
 * until the daemon had run once — which reads as the feature not working.
 */
static void do_apps(void)
{
	KbBuf b = {0};
	char path[512], want[sizeof(cfg.apps)];
	char *tok, *save;
	int n = 0;

	mkpath("%s/var/lib/kdos/packs", packs_root);
	mkpath("%s/var/lib/kdos/packs/staging", packs_root);
	mkpath("%s/var/lib/kdos/packs/mnt", packs_root);
	snprintf(path, sizeof(path), "%s/var/lib/kdos/packs/staging",
		 packs_root);
	if (!cfg.dry_run)
		chmod(path, 01777);

	if (ki_apps_route() == APPS_NONE) {
		emit('L', "no applications chosen");
		do_native();
		emit('P', "1");
		return;
	}

	/* What is recorded is cfg.apps as ki_apps_collect() made it: the
	 * groups ticked whole by id, then each application chosen alone by
	 * its own, both of which `kdos app install --pending` takes. */
	kb_buf_printf(&b, "# Chosen during the install and not yet "
			  "built.\n# `kdos app install --pending` "
			  "builds them.\n");
	kb_strlcpy(want, cfg.apps, sizeof(want));
	for (tok = strtok_r(want, " ", &save); tok;
	     tok = strtok_r(NULL, " ", &save), n++)
		kb_buf_printf(&b, "%s\n", tok);
	snprintf(path, sizeof(path), "%s/var/lib/kdos/apps-pending",
		 packs_root);
	mkpath("%s/var/lib/kdos", packs_root);
	if (!cfg.dry_run && kb_write_all(path, b.p, b.n) < 0)
		emit('W', "the chosen applications could not be recorded in %s "
			  "— install them from Discover after the first login",
		     path);
	else
		emit('L', "%s %d group(s) and application(s) for the first "
			  "login: %s",
		     cfg.dry_run ? "would record" : "recorded", n, cfg.apps);
	kb_buf_free(&b);
	do_native();
	emit('P', "1");
}

/*
 * THE FIRMWARE THIS MACHINE NEEDS AND THE MEDIUM DOES NOT CARRY. The base
 * image holds the common vendors' firmware; `kdos firmware sync --root
 * <target>` reads this machine's devices (the live system runs on the same
 * hardware) and installs the firmware packages they name into the target,
 * prebuilt, from the index the Packs step fetched or this step fetches now.
 * Each line it prints is logged, so the log says what went in. Offline, a
 * failure, a crash, KI_NATIVE_TIMEOUT_S of silence, or a `kdos` without the
 * command is a warning and never a failure: the system boots on the
 * medium's firmware, and `kdos firmware sync` as root after the first boot
 * does the rest (ki_root_cmd names it).
 */
static void do_firmware(void)
{
	char *sync[] = { "kdos", "firmware", "sync", "--root",
			 (char *)packs_root, NULL };
	static const int ok[] = { 0 };

	if (!fetch_index()) {
		emit('W', "%s, so no firmware beyond the medium's was "
			  "installed; run %s after the first boot",
		     index_why(), ki_root_cmd("kdos firmware sync"));
	} else if (run_limit(sync, NULL, NULL, NULL, ok, 1,
			     ki_native_timeout_s, cache_path()) != 0) {
		emit('W', "`kdos firmware sync` did not finish (%s); run %s "
			  "after the first boot", run_end,
		     ki_root_cmd("kdos firmware sync"));
	} else {
		emit('L', "%s the firmware this machine's devices name",
		     cfg.dry_run ? "would install" : "installed");
	}
	unsetenv("KDOS_UPDATE_CACHE");
	unsetenv("KDOS_UPDATE_STATE");
	emit('P', "1");
}

/*
 * THE SWAP FILE, made before fstab names it, and named only once it is whole.
 * How a swapfile is made depends on the filesystem under it, and getting it
 * wrong does not fail here — it fails at the next boot's `swapon -a`, with
 * the machine simply having no swap and nothing saying why.
 *
 * fallocate leaves unwritten extents, so xfs and f2fs get a file written out
 * in full, which no kernel's swapon can refuse for them. btrfs needs the file
 * NOCOW and uncompressed, which is the whole reason `btrfs filesystem
 * mkswapfile` exists.
 *
 * A FILE THAT COULD NOT BE MADE WHOLE IS DELETED, never given to mkswap: a
 * root that ran out of room part way leaves a short file, and a short swap
 * file is a machine with less swap than it was promised and a full root.
 * The machine is installed without swap and a warning says so. 1 when the
 * file is made.
 */
static int make_swapfile(void)
{
	char sz[32];
	int rc;
	int mode = ki_fs(cfg.fstype)->swapfile;

	emit('N', "swapfile (%ld MiB)", cfg.swap_mb);
	snprintf(sz, sizeof(sz), "%ldM", cfg.swap_mb);
	if (mode == KI_SWAPFILE_FALLOCATE && !kb_have_prog("fallocate"))
		mode = KI_SWAPFILE_DD;
	if (mode == KI_SWAPFILE_BTRFS && !kb_have_prog("btrfs"))
		mode = KI_SWAPFILE_DD;

	if (mode == KI_SWAPFILE_BTRFS) {
		char *bs[] = { "btrfs", "filesystem", "mkswapfile", "-s", sz,
			       TARGET "/swapfile", NULL };
		rc = run(bs);
	} else {
		if (mode == KI_SWAPFILE_FALLOCATE) {
			char *fa[] = { "fallocate", "-l", sz,
				       TARGET "/swapfile", NULL };
			rc = run(fa);
		} else {
			char cnt[32];
			snprintf(cnt, sizeof(cnt), "count=%ld", cfg.swap_mb);
			char *dd[] = { "dd", "if=/dev/zero",
				       "of=" TARGET "/swapfile", "bs=1M", cnt,
				       NULL };
			rc = run(dd);
		}
		if (!rc) {
			char *mks[] = { "mkswap", TARGET "/swapfile", NULL };
			if (!cfg.dry_run)
				chmod(TARGET "/swapfile", 0600);
			rc = run(mks);
		}
	}
	if (!rc)
		return 1;
	if (!cfg.dry_run)
		unlink(TARGET "/swapfile");
	emit('W', "the %ld MiB swap file could not be made (exit %d), so this "
		  "machine has no swap; the log says why", cfg.swap_mb, rc);
	return 0;
}

static void do_config(void)
{
	char buf[65536];
	Part p;

	resolve_parts();

	char root_uuid[64] = "", esp_uuid[64] = "", swap_uuid[64] = "";
	char home_uuid[64] = "";
	probe_part(part_root, &p);
	kb_strlcpy(root_uuid, p.uuid, sizeof(root_uuid));
	if (part_esp[0]) {
		probe_part(part_esp, &p);
		kb_strlcpy(esp_uuid, p.uuid, sizeof(esp_uuid));
	}
	if (part_swap[0] || part_swaplv[0]) {
		probe_part(part_swap[0] ? part_swap : part_swaplv, &p);
		kb_strlcpy(swap_uuid, p.uuid, sizeof(swap_uuid));
	}
	if (part_home[0]) {
		probe_part(part_home, &p);
		kb_strlcpy(home_uuid, p.uuid, sizeof(home_uuid));
		if (!home_uuid[0] && !cfg.dry_run)
			fail("cannot read a UUID back from %s", part_home);
	}
	if (!root_uuid[0] && !cfg.dry_run)
		fail("cannot read a UUID back from %s", part_root);
	/* The root is always formatted, so what a dry run reads from it is the
	 * filesystem mkfs would replace: only a real run has the UUID to log. */
	if (root_uuid[0] && !cfg.dry_run)
		logf_("root UUID %s", root_uuid);
	else
		logf_("root UUID: read back from %s after mkfs, which a dry "
		      "run does not run", part_root);

	/* fstab is never replaced: the installer's root, ESP, home and swap
	 * lines go first and the shipped file follows them. The shipped file
	 * carries the proc/sys/dev lines and the tmpfs /tmp with mode=1777 —
	 * dropping those locks every non-root user out of /tmp, and a program
	 * that needs a temporary file there fails. Slot B gets this same file
	 * with its own root's UUID on the first line; every other line names
	 * a volume both slots share. */
	emit('N', "fstab");
	const Filesystem *rfs = ki_fs(cfg.fstype);
	char fst[8192] = "";
	snprintf(fst, sizeof(fst),
		 "# Written by the KDOS installer.\n"
		 "UUID=%s\t/\t%s\t%s\t0 %d\n",
		 root_uuid, rfs->name, rfs->opts, rfs->passno);
	if (esp_uuid[0]) {
		char l[256];
		snprintf(l, sizeof(l),
			 "UUID=%s\t/boot/efi\tvfat\tdefaults,umask=0077\t0 2\n",
			 esp_uuid);
		cat(fst, sizeof(fst), l);
	}
	if (home_uuid[0]) {
		char l[256];
		snprintf(l, sizeof(l), "UUID=%s\t/home\t%s\t%s\t0 %d\n",
			 home_uuid, rfs->name, rfs->opts, rfs->passno ? 2 : 0);
		cat(fst, sizeof(fst), l);
		cat(fst, sizeof(fst), KI_SHARED_PACKS "\t/var/lib/kdos/packs\t"
				      "none\tbind\t0 0\n");
	}
	if (swap_uuid[0]) {
		char l[256];
		snprintf(l, sizeof(l), "UUID=%s\tnone\tswap\tdefaults\t0 0\n",
			 swap_uuid);
		cat(fst, sizeof(fst), l);
	}
	if (cfg.swap == SWAP_FILE && cfg.swap_mb > 0 && !ki_ab() &&
	    make_swapfile())
		cat(fst, sizeof(fst), "/swapfile\tnone\tswap\tdefaults\t0 0\n");
	cat(fst, sizeof(fst), "\n");

	if (slurp(TARGET "/etc/fstab", buf, sizeof(buf)) > 0)
		cat(fst, sizeof(fst), buf);
	wr("/etc/fstab", "%s", fst);
	/* The swap line is all hibernation takes from an install:
	 * `kdos-bootctl hibernate` finds the area at every boot and offers it
	 * only when it holds all of memory, so the log says which this is. */
	if ((swap_uuid[0] || strstr(fst, "/swapfile\t")) && ki_sys.mem_kb)
		logf_(((unsigned long long)cfg.swap_mb << 10) - 4 >=
				      ki_sys.mem_kb
			      ? "the swap holds all of memory: hibernation can "
				"be offered"
			      : "the swap is smaller than memory: hibernation "
				"will not be offered");
	/* The table the disk had before KDOS was added to it, where the
	 * installed system can be asked for it: the copy made before the write
	 * is in the live session's RAM. */
	if (cfg.plan == PLAN_BESIDE && !cfg.dry_run) {
		mkpath(TARGET "/var/lib/kdos");
		if (ki_copy_file(table_path(), TARGET KI_TABLE_KEPT) < 0)
			emit('W', "no copy of the disk's earlier partition "
				  "table was kept");
	}
	emit('P', "0.3");

	wr("/etc/hostname", "%s\n", cfg.hostname);

	/*
	 * The machine's own name resolves through the `127.0.1.1` line of
	 * `/etc/hosts` — musl reads that file and nothing else before the
	 * DNS — and the image ships it naming `kdos`. Left alone, any other
	 * hostname falls through to the DNS: NXDOMAIN online, a timeout
	 * offline, for everything that resolves its own name.
	 */
	{
		char hosts[8192] = "", *save = NULL;
		int seen = 0;
		if (slurp(TARGET "/etc/hosts", buf, sizeof(buf)) > 0) {
			for (char *l = strtok_r(buf, "\n", &save); l;
			     l = strtok_r(NULL, "\n", &save)) {
				if (!strncmp(l, "127.0.1.1", 9) &&
				    (l[9] == ' ' || l[9] == '\t')) {
					if (seen++)
						continue;
					cat(hosts, sizeof(hosts), "127.0.1.1   ");
					cat(hosts, sizeof(hosts), cfg.hostname);
				} else {
					cat(hosts, sizeof(hosts), l);
				}
				cat(hosts, sizeof(hosts), "\n");
			}
		} else {
			cat(hosts, sizeof(hosts),
			    "127.0.0.1   localhost\n"
			    "::1         localhost ip6-localhost ip6-loopback\n");
		}
		if (!seen) {
			cat(hosts, sizeof(hosts), "127.0.1.1   ");
			cat(hosts, sizeof(hosts), cfg.hostname);
			cat(hosts, sizeof(hosts), "\n");
		}
		wr("/etc/hosts", "%s", hosts);
	}

	/*
	 * BOTH HALVES OR NEITHER. `/etc/localtime` is what a program reading
	 * the zoneinfo tree follows; `TZ` is what musl reads, and it WINS
	 * where it is set — so a `TZ` naming different rules from the symlink
	 * makes `date` and the desktop disagree about the time. The colon form
	 * points musl at the same file, which is the only value that cannot
	 * drift from it. kdos-settingsd, serving timedate1's SetTimezone, writes
	 * exactly these two afterwards.
	 */
	wr("/etc/profile.d/20-timezone.sh",
	   "# Written by the KDOS installer.\n"
	   "# `/etc/localtime` is what a program reading the zoneinfo tree\n"
	   "# follows; this is what musl reads, and it wins where it is set.\n"
	   "# Both say the same zone or `date` and the desktop disagree.\n"
	   "export TZ='%s'\n", cfg.tz);
	if (cfg.tz_label[0]) {
		char zi[256];
		snprintf(zi, sizeof(zi), "/usr/share/zoneinfo/%s", cfg.tz_label);
		if (kb_path_exists(zi) && !cfg.dry_run) {
			unlink(TARGET "/etc/localtime");
			if (symlink(zi, TARGET "/etc/localtime") == 0)
				logf_("linked /etc/localtime -> %s", zi);
		} else if (!kb_path_exists(zi)) {
			/* The check reads the live root's zoneinfo tree, the
			 * one the target is installed from. A zone the picker
			 * offered and that tree does not carry leaves `TZ`
			 * pointing at a symlink that is not there, and musl
			 * answers UTC with no error. Said here, where the log
			 * is read. */
			logf_("no zone file for %s; the machine will keep UTC",
			      cfg.tz_label);
		}
	}

	/*
	 * THE WI-FI COUNTRY, FROM THE ZONE. cfg80211 starts in the world
	 * regulatory domain, which keeps every 5 GHz DFS channel closed and caps
	 * transmit power, until something names a country. `zone.tab` gives
	 * each zone exactly one, so the zone just chosen is the answer; a zone
	 * with no row (UTC) writes nothing. kdos-settingsd rewrites the same
	 * file when the zone is changed through timedate1.
	 */
	if (cfg.tz_label[0]) {
		char cc[3];

		if (ki_zone_country("/usr/share/zoneinfo", cfg.tz_label, cc)) {
			mkpath(TARGET "/etc/modprobe.d");
			wr("/etc/modprobe.d/kdos-regdom.conf",
			   "# Written by the KDOS installer from the timezone (%s):\n"
			   "# the country the Wi-Fi radio's channels and transmit\n"
			   "# power are set for.\n"
			   "options cfg80211 ieee80211_regdom=%s\n",
			   cfg.tz_label, cc);
		}
	}

	/* The keyboard and the login screen: the console keymap, the session's
	 * layout, the formats the time zone's country writes in, SDDM's
	 * [Autologin] and the first-boot wizard's marker. */
	{
		char why[256];

		emit('N', "keyboard and login screen");
		if (ki_write_keyboard(TARGET, why, sizeof(why)) ||
		    ki_write_formats(TARGET, why, sizeof(why)) ||
		    ki_write_login(TARGET, why, sizeof(why)))
			fail("%s", why);
	}

	/*
	 * THE SERIAL CONSOLE ASKS FOR A LOGIN. The image's `S0` line in
	 * /etc/inittab logs root in on ttyS0 with no password, which is what a
	 * live medium is for and what no installed machine may keep: anything
	 * plugged into its serial port would be root. `--autologin root` is cut
	 * from that one line and the rest of the file is kept as it ships, its
	 * comments included; the agetty left behind prompts for a login. Only
	 * the `S0` line is touched, so tty1's display manager and tty2's
	 * recovery prompt stay as they are. A file too large for the buffer fails the
	 * install rather than leave the serial root login in place.
	 */
	{
		static const char cut[] = " --autologin root";
		char it[8192];
		int n = slurp(TARGET "/etc/inittab", it, sizeof(it));

		if (n > 0 && (size_t)n < sizeof(it) - 1) {
			char out[8192];
			size_t o = 0;
			int changed = 0;
			char *line = it;

			while (*line) {
				char *nl = strchr(line, '\n');
				char *next = nl ? nl + 1 : line + strlen(line);
				char *at;

				if (nl)
					*nl = '\0';
				if (!strncmp(line, "S0:", 3) &&
				    (at = strstr(line, cut)) != NULL) {
					o += (size_t)snprintf(out + o,
							      sizeof(out) - o,
							      "%.*s%s\n",
							      (int)(at - line),
							      line,
							      at + sizeof(cut) - 1);
					changed = 1;
				} else {
					o += (size_t)snprintf(out + o,
							      sizeof(out) - o,
							      "%s\n", line);
				}
				if (o >= sizeof(out))
					break;
				line = next;
			}
			if (o >= sizeof(out))
				fail("%s/etc/inittab is too large to edit",
				     TARGET);
			if (changed)
				wr("/etc/inittab", "%s", out);
		} else if (n > 0) {
			fail("%s/etc/inittab is too large to edit", TARGET);
		}
	}

	emit('P', "0.6");

	if (kb_path_exists("/etc/resolv.conf") && !cfg.dry_run) {
		char rc[4096];
		if (slurp("/etc/resolv.conf", rc, sizeof(rc)) > 0)
			wr("/etc/resolv.conf", "%s", rc);
	}

	emit('N', "services");
	mkpath(TARGET "/etc/service.disabled");
	for (int i = 0; i < ki_nservices; i++) {
		char path[256];
		snprintf(path, sizeof(path), "%s/etc/service.disabled/%s", TARGET,
			 ki_services[i].name);
		if (cfg.svc_off & (1u << i)) {
			logf_("disable service %s", ki_services[i].name);
			if (!cfg.dry_run)
				kb_write_file(path, "");
		} else {
			if (!cfg.dry_run)
				unlink(path);
		}
	}

	emit('P', "1");
}

/*
 * THE NEW ACCOUNT'S HOME IS A NEW ACCOUNT'S: /etc/skel, the XDG directories
 * /etc/xdg/user-dirs.defaults lists (KEY=Folder lines, relative to the home),
 * and what the copy kept of the live home (the box store and bat's cache).
 * skel carries no user-dirs.dirs, so the folders are made here and the first
 * login's xdg-user-dirs-update writes the file over them. skel is laid UNDER
 * what is there, never over it, and everything is handed to the account by
 * number, because the target's passwd is not the live system's and a name
 * could resolve to someone else.
 */
static void fill_home(const char *user)
{
	char home[256], chown_arg[64], dirs[4096];
	uid_t uid;
	gid_t gid;

	snprintf(home, sizeof(home), "%s/home/%s", TARGET, user);
	ki_account_ids(TARGET, user, &uid, &gid);
	mkpath("%s", home);
	snprintf(chown_arg, sizeof(chown_arg), "--chown=%u:%u", (unsigned)uid,
		 (unsigned)gid);
	emit('N', "%s's home from /etc/skel", user);
	if (kb_path_exists(TARGET "/etc/skel")) {
		char src[300];
		char *rs[] = { "rsync", "-a", "--ignore-existing", "--numeric-ids",
			       chown_arg, src, home, NULL };

		snprintf(src, sizeof(src), "%s/etc/skel/", TARGET);
		if (run(rs))
			emit('W', "the new home did not get all of /etc/skel");
	}
	if (slurp(TARGET "/etc/xdg/user-dirs.defaults", dirs,
		  sizeof(dirs)) > 0) {
		char *save = NULL;

		for (char *l = strtok_r(dirs, "\n", &save); l;
		     l = strtok_r(NULL, "\n", &save)) {
			char path[512];
			const char *rel = strchr(l, '=');

			/* One folder directly under the home: a value with a
			 * slash, or one that is . or .., names no folder of
			 * its own and is skipped. */
			if (l[0] == '#' || !rel || !*++rel || strchr(rel, '/') ||
			    !strcmp(rel, ".") || !strcmp(rel, ".."))
				continue;
			snprintf(path, sizeof(path), "%s/%s", home, rel);
			mkpath("%s", path);
			if (!cfg.dry_run && chown(path, uid, gid) < 0)
				logf_("  cannot hand %s to %s: %s", path, user,
				      strerror(errno));
		}
	}
	if (!cfg.dry_run) {
		if (chown(home, uid, gid) < 0)
			logf_("  cannot hand %s to %s: %s", home, user,
			      strerror(errno));
		chmod(home, 0700);
	}
}

/*
 * THE PENDING APPLICATIONS ARE THE ACCOUNT'S TO CLEAR. The Applications step
 * wrote /var/lib/kdos/apps-pending as root, before the account existed, and
 * `kdos app install --pending` runs as the person: it empties the file when
 * every application has built, which a root-owned file refuses, leaving the
 * first-login notice up for good. Handed over by number, as the home is.
 */
static void hand_pending(const char *user)
{
	char path[300];
	uid_t uid;
	gid_t gid;

	snprintf(path, sizeof(path), "%s/var/lib/kdos/apps-pending", TARGET);
	if (cfg.dry_run || !kb_path_exists(path))
		return;
	ki_account_ids(TARGET, user, &uid, &gid);
	if (chown(path, uid, gid) < 0)
		logf_("  cannot hand %s to %s: %s", path, user, strerror(errno));
}

static void do_accounts(void)
{
	const char *uhash = NULL, *rhash = NULL;

	if (cfg.oem) {
		/* No account: the first person makes one in plasma-setup, and
		 * the account it makes is an administrator. Root keeps the
		 * image's lock unless the answers gave it a password. */
		emit('N', "removing the live account for the first boot's setup");
		drop_account("kdos");
		rewrite_accounts("kdos", "kdos", "KDOS User", NULL,
				 cfg.root_locked ? NULL : kb_strdup(hash_password(
								 cfg.rootpass)),
				 0);
		emit('P', "1");
		return;
	}

	emit('N', "hashing credentials");
	if (cfg.userpass[0])
		uhash = kb_strdup(hash_password(cfg.userpass));
	if (!cfg.root_locked && cfg.rootpass[0])
		rhash = kb_strdup(hash_password(cfg.rootpass));
	else
		rhash = "!";

	refuse_clash(KI_LIVE_USER, cfg.username);
	if (strcmp(cfg.username, KI_LIVE_USER)) {
		emit('N', "renaming kdos -> %s", cfg.username);
		char from[256], to[256];
		snprintf(from, sizeof(from), "%s/home/kdos", TARGET);
		snprintf(to, sizeof(to), "%s/home/%s", TARGET, cfg.username);
		if (!cfg.dry_run && kb_path_exists(from) && rename(from, to) < 0)
			logf_("  home rename failed: %s", strerror(errno));
	}

	rewrite_accounts("kdos", cfg.username, cfg.fullname, uhash, rhash,
			 cfg.user_wheel);
	emit('P', "0.5");
	fill_home(cfg.username);
	hand_pending(cfg.username);
	emit('P', "1");
}

static int run_seed(const KbArgv *a)
{
	return run((char *const *)a->v);
}

/*
 * THE ACCENT AND THE DESK. The machine's half is files the first login reads:
 * the global theme and the desk in /etc/xdg, the splash's and the console's
 * accent, and the login screen's, with the screen reader on at the login
 * screen and the first login when the install was made with it on; startplasma applies the global theme in
 * Defaults mode at the first login, and the theme's layout script lays out the
 * desk. The account's half is ki_seed_accent's two runs of `kdos theme
 * --account`: into /etc/skel, so every account made later starts in the
 * accent, and into the new account's home, which fill_home filled before the
 * accent was written and which a text console or an SSH login reads long
 * before any Plasma login would rewrite it. An OEM install has no account
 * yet: skel alone. A run that fails is a warning, not a failed install — the
 * first Plasma login brings the account into step on its own.
 */
static void do_theme(void)
{
	char why[256];

	emit('N', "%s, %s desk", cfg.theme, cfg.desk);
	if (ki_write_look(TARGET, why, sizeof(why)))
		fail("%s", why);
	if (ki_write_screen_reader(TARGET, why, sizeof(why)))
		emit('W', "%s; Meta+Alt+S starts the screen reader on the "
			  "installed machine", why);
	emit('P', "0.4");
	if (ki_seed_accent(TARGET, "kdos", run_seed))
		emit('W', "a home did not get all of the %s accent; the first "
			  "Plasma login brings it into step", cfg.theme);
	emit('P', "1");
}

/*
 * SLOT B, FILLED WITH SLOT A AS IT NOW STANDS: configured, with its accounts
 * and its accent. Both slots then hold the same system, and the first update
 * has an inactive slot to be written into; kdos-bootctl takes it from there.
 *
 * `-x` keeps the copy on slot A's own filesystem, so the shared home and the
 * ESP mounted under the target are not copied into a slot — each slot mounts
 * them. The one line that differs is fstab's root, rewritten to B's own UUID.
 */
static void do_slotb(void)
{
	char a_uuid[64] = "", b_uuid[64] = "", from[96], to[96];
	Part p;

	resolve_parts();
	if (!part_b[0])
		fail("no second slot was made");
	probe_part(part_root, &p);
	kb_strlcpy(a_uuid, p.uuid, sizeof(a_uuid));
	probe_part(part_b, &p);
	kb_strlcpy(b_uuid, p.uuid, sizeof(b_uuid));
	if (!cfg.dry_run && (!a_uuid[0] || !b_uuid[0]))
		fail("cannot read the slots' UUIDs back");

	mkpath(TARGET_B);
	emit('N', "mounting %s at %s", part_b, TARGET_B);
	char *m[] = { "mount", part_b, TARGET_B, NULL };
	must(m);

	char *argv[] = { "rsync", "-aHAX", "-x", "--numeric-ids",
			 "--info=progress2", "--no-inc-recursive",
			 TARGET "/", TARGET_B "/", NULL };
	static const int ok[] = { 0 };
	/*
	 * SLOT B'S COPY IS MEASURED ON SLOT A AS IT NOW STANDS. The Packs and
	 * Firmware steps installed into slot A after the live walk, so the live
	 * figures leave out every native group: the bytes copied would pass the
	 * total and the time left would stall near zero while gigabytes remain.
	 * The tree was just written, so the walk runs from the page cache. A
	 * dry run, or a walk that finds nothing, keeps the live figures.
	 */
	static KiCopyProfile slot_prof;
	unsigned long long slot_kb = 0, slot_links = 0;

	emit('N', "measuring slot A");
	if (!cfg.dry_run &&
	    probe_payload_at(TARGET, &slot_kb, &slot_links, &slot_prof) == 0) {
		rsync_total_bytes = slot_kb * 1024;
		rsync_link_bytes = slot_links;
		rsync_prof = &slot_prof;
		logf_("slot A holds %llu MiB to copy into slot B",
		      slot_kb / 1024);
	} else {
		rsync_total_bytes = (ki_sys.payload_kb > ki_sys.appbox_kb
					     ? ki_sys.payload_kb -
						       ki_sys.appbox_kb
					     : 0) * 1024;
		rsync_link_bytes = ki_sys.link_extra_bytes -
				   ki_sys.link_extra_appbox_bytes;
		rsync_prof = &ki_sys.copy_prof_sys;
	}
	emit('N', "copying slot A into slot B");
	emit('P', "0");
	copy_trace_start("slot-b");
	if (rsync_run(argv, ok, 1))
		fail("rsync into slot B failed");
	copy_trace_end();

	snprintf(from, sizeof(from), "UUID=%s\t/\t", a_uuid);
	snprintf(to, sizeof(to), "UUID=%s\t/\t", b_uuid);
	{
		char fst[16384], out[16384] = "";
		char *at;

		if (slurp(TARGET_B "/etc/fstab", fst, sizeof(fst)) > 0 &&
		    (at = strstr(fst, from)) != NULL) {
			*at = 0;
			cat(out, sizeof(out), fst);
			cat(out, sizeof(out), to);
			cat(out, sizeof(out), at + strlen(from));
			logf_("write %s/etc/fstab (root UUID=%s)", TARGET_B,
			      b_uuid);
			if (!cfg.dry_run &&
			    kb_write_file(TARGET_B "/etc/fstab", out) < 0)
				fail("cannot write %s/etc/fstab", TARGET_B);
		} else if (!cfg.dry_run) {
			fail("slot B's fstab names no root UUID=%s", a_uuid);
		} else {
			logf_("would write %s/etc/fstab with slot B's root UUID, "
			      "read back after mkfs", TARGET_B);
		}
	}

	if (!cfg.dry_run)
		sync();
	char *u[] = { "umount", TARGET_B, NULL };
	must(u);
	emit('P', "1");
}

/* close() is counted, not dropped: vfat allocates clusters at close, so a
 * full ESP reports ENOSPC there after every write has returned whole. */
int ki_copy_file(const char *src, const char *dst)
{
	if (cfg.dry_run) {
		logf_("copy %s -> %s", src, dst);
		return 0;
	}
	int in = open(src, O_RDONLY | O_CLOEXEC);
	if (in < 0) {
		logf_("  missing %s", src);
		return -1;
	}
	int out = open(dst, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
	if (out < 0) {
		logf_("  cannot create %s: %s", dst, strerror(errno));
		close(in);
		return -1;
	}
	char b[65536];
	ssize_t n;
	int bad = 0;
	while (!bad && (n = read(in, b, sizeof(b))) != 0) {
		if (n < 0) {
			if (errno == EINTR)
				continue;
			logf_("  cannot read %s: %s", src, strerror(errno));
			bad = 1;
			break;
		}
		ssize_t off = 0;
		while (off < n) {
			ssize_t w = write(out, b + off, (size_t)(n - off));
			if (w < 0 && errno == EINTR)
				continue;
			if (w <= 0) {
				logf_("  cannot write %s: %s", dst,
				      w < 0 ? strerror(errno) : "short write");
				bad = 1;
				break;
			}
			off += w;
		}
	}
	close(in);
	if (close(out) < 0 && !bad) {
		logf_("  cannot write %s: %s", dst, strerror(errno));
		bad = 1;
	}
	if (bad)
		return -1;
	logf_("copy %s -> %s", src, dst);
	return 0;
}

/* A file the disk cannot start without: a failed copy fails the step, so an
 * install never reaches its Done page with no bootloader or kernel placed. */
static void must_copy(const char *src, const char *dst)
{
	if (ki_copy_file(src, dst) < 0)
		fail("could not copy %s to %s — the disk would not start",
		     src, dst);
}

/* A piece the disk starts without: a failed copy is a warning naming it and
 * what the machine loses, and the result says whether to point the menu at
 * it. */
static int may_copy(const char *src, const char *dst, const char *loss)
{
	if (ki_copy_file(src, dst) == 0)
		return 0;
	emit('W', "could not copy %s to %s — %s", src, dst, loss);
	return -1;
}

/* <dir>/<name>, in one static buffer: one call per expression. */
static const char *lim_file(const char *dir, const char *name)
{
	static char buf[320];

	snprintf(buf, sizeof(buf), "%s/%s", dir, name);
	return buf;
}

/*
 * Room on the ESP for a second slot's kernel. An A/B update writes slot B's
 * kernel and initramfs beside slot A's, so an ESP that holds one pair and not
 * two installs and boots fine and then refuses every A/B update. The ESP this
 * installer makes is 512 MiB, which holds several pairs; a reused one — a
 * 100 MiB ESP another system made is the usual case — may not, and saying so
 * now is the only time it costs nothing to hear.
 */
static void esp_room_for_b(void)
{
	struct stat k, i;
	struct statvfs vf;

	if (cfg.dry_run ||
	    stat(TARGET "/boot/efi/EFI/kdos/a/vmlinuz", &k) != 0 ||
	    stat(TARGET "/boot/efi/EFI/kdos/a/initramfs.cpio.gz", &i) != 0 ||
	    statvfs(TARGET "/boot/efi", &vf) != 0)
		return;
	unsigned long long need = (unsigned long long)k.st_size +
				  (unsigned long long)i.st_size + (1ULL << 20);
	unsigned long long avail = (unsigned long long)vf.f_bavail * vf.f_frsize;
	logf_("ESP: %llu MiB free, a second kernel needs %llu MiB",
	      avail >> 20, need >> 20);
	if (avail < need)
		emit('W', "the ESP has %llu MiB free and a second root slot's "
			  "kernel needs %llu MiB — A/B updates will be refused",
		     avail >> 20, need >> 20);
}

/* One KEY="value" of an os-release-shaped file, the quotes taken off, and
 * only printable ASCII other than a quote or a backslash kept: the value is
 * written back between quotes, and kdos-bootctl reads it into JSON. */
static void release_value(const char *data, const char *key, char *out,
			  size_t n)
{
	size_t kl = strlen(key), o = 0;

	out[0] = 0;
	for (const char *l = data; l && *l;) {
		const char *nl = strchr(l, '\n');
		const char *end = nl ? nl : l + strlen(l);

		if ((size_t)(end - l) > kl && !strncmp(l, key, kl) &&
		    l[kl] == '=') {
			for (const char *v = l + kl + 1; v < end && o + 1 < n; v++) {
				unsigned char ch = (unsigned char)*v;
				if (ch < 0x20 || ch > 0x7e || ch == '"' ||
				    ch == '\'' || ch == '\\')
					continue;
				out[o++] = *v;
			}
			out[o] = 0;
			return;
		}
		l = nl ? nl + 1 : NULL;
	}
}

/*
 * WHAT A SLOT HOLDS, beside its kernel: EFI/kdos/<slot>/release, in the shape
 * `kdos-bootctl deploy` writes for every later kernel, from the root's
 * /etc/kdos-release. A slot that is not running is named only by this file
 * (`kdos-bootctl status`, System Versions, the rollback dialog), because its
 * root is not mounted; slot B holds a copy of slot A's root, so both get
 * slot A's record. An image built without a commit carries no
 * /etc/kdos-release and gets no record, and the running slot is then named
 * from its own root.
 */
static void write_slot_release(const char *slot)
{
	static const char *const keys[] = { "VERSION", "BUILD_ID", "BUILD_DATE",
					    "TREE", "TREE_TIME" };
	char path[256], v[128];
	char *rel;
	KbBuf b = {0};

	snprintf(path, sizeof(path), TARGET "/boot/efi/EFI/kdos/%s/release",
		 slot);
	if (cfg.dry_run) {
		logf_("write %s from %s/etc/kdos-release", path, TARGET);
		return;
	}
	if (!(rel = kb_read_all(TARGET "/etc/kdos-release", NULL))) {
		logf_("no %s/etc/kdos-release: slot %s's version is not "
		      "recorded on the ESP", TARGET, slot);
		return;
	}
	kb_buf_printf(&b, KB_SLOT_RELEASE_HEAD, slot);
	for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
		release_value(rel, keys[i], v, sizeof(v));
		if (!strcmp(keys[i], "TREE_TIME") && !v[0])
			kb_strlcpy(v, "0", sizeof(v));
		kb_buf_printf(&b, "%s=\"%s\"\n", keys[i], v);
	}
	free(rel);
	if (kb_write_file(path, b.p) < 0)
		emit('W', "cannot write %s: %s — slot %s shows no version until "
			  "an update deploys it", path, strerror(errno), slot);
	else
		logf_("write %s", path);
	kb_buf_free(&b);
}

/* The release the target's /etc/kdos-release names, without its `+<build>`:
 * "0.2.1", or "" when the root has no record. The first menu names it in the
 * shape kdos-bootctl's menu carries every later boot. */
static void target_release(char *out, size_t n)
{
	char *rel = kb_read_all(TARGET "/etc/kdos-release", NULL);

	out[0] = 0;
	if (!rel)
		return;
	release_value(rel, "VERSION", out, n);
	out[strcspn(out, "+")] = 0;
	free(rel);
}

/*
 * A KDOS NVRAM ENTRY WHOSE PARTITION IS GONE IS A DEAD FIRMWARE MENU ITEM
 * under the same label as the one about to be written, and one naming the
 * ESP about to be written would be its duplicate. Only those two are
 * removed: the entry must be labelled exactly `KDOS` (so kdos-bootctl's
 * `KDOS update trial` and every other label never match) and name a GPT
 * partition by GUID; it is stale when <byuuid>/<guid> does not exist, or
 * resolves to the same node as <esp>. An entry naming a live ESP on another
 * disk, a second KDOS install, is kept, and so is a line with no HD(…GPT…)
 * device path, which shows nothing to compare.
 *
 * `line` is one line of efibootmgr's plain listing,
 * `BootXXXX* KDOS<TAB>HD(n,GPT,<guid>,…)…`, or `BootXXXX  KDOS…` for an
 * inactive entry. Returns 1 with the four hex
 * digits in num when the entry is stale, 0 otherwise.
 */
int ki_nvram_stale(const char *line, const char *byuuid, const char *esp,
		   char num[5])
{
	if (strncmp(line, "Boot", 4))
		return 0;
	const char *p = line + 4;
	for (int i = 0; i < 4; i++)
		if (!isxdigit((unsigned char)p[i]))
			return 0;
	char n[5];
	memcpy(n, p, 4);
	n[4] = 0;
	p += 4;
	/* efibootmgr prints `*` after an active entry's number and a space
	 * after an inactive one's; a disabled KDOS entry is as stale. */
	if (*p != '*' && *p != ' ')
		return 0;
	p++;
	if (strncmp(p, " KDOS\t", 6))
		return 0;
	p += 6;

	const char *hd = strstr(p, "HD(");
	if (!hd)
		return 0;
	hd += 3;
	/* the partition index, then `,GPT,` */
	while (isdigit((unsigned char)*hd))
		hd++;
	if (strncmp(hd, ",GPT,", 5))
		return 0;
	hd += 5;
	char guid[37];
	for (int i = 0; i < 36; i++) {
		unsigned char c = (unsigned char)hd[i];
		if (!isxdigit(c) && c != '-')
			return 0;
		guid[i] = (char)tolower(c);
	}
	guid[36] = 0;
	if (hd[36] != ',' && hd[36] != ')')
		return 0;

	char path[PATH_MAX], a[PATH_MAX], b[PATH_MAX];
	int w = snprintf(path, sizeof(path), "%s/%s", byuuid, guid);
	if (w < 0 || (size_t)w >= sizeof(path))
		return 0;
	int stale = !kb_path_exists(path) ||
		    (realpath(path, a) && realpath(esp, b) && !strcmp(a, b));
	if (stale)
		memcpy(num, n, 5);
	return stale;
}

#define KI_NVRAM_BYUUID "/dev/disk/by-partuuid"
#define KI_NVRAM_MAX 32

static char nvram_stale[KI_NVRAM_MAX][5];
static int nvram_nstale;

static void nvram_parse(const char *line)
{
	char num[5];

	logf_("%s", line);
	if (nvram_nstale < KI_NVRAM_MAX &&
	    ki_nvram_stale(line, KI_NVRAM_BYUUID, part_esp, num))
		memcpy(nvram_stale[nvram_nstale++], num, 5);
}

/* Each stale KDOS entry is deleted before the new one is created, so a
 * reinstall replaces the firmware's KDOS entry rather than adding a second.
 * With no by-partuuid directory no GUID can be shown to be gone, and nothing
 * is deleted. A dry run logs the listing and never parses it. */
static void nvram_drop_stale(void)
{
	static const int ok[] = { 0 };

	if (!cfg.dry_run && !kb_path_exists(KI_NVRAM_BYUUID)) {
		logf_("no %s — existing KDOS boot entries are kept",
		      KI_NVRAM_BYUUID);
		return;
	}
	nvram_nstale = 0;
	char *ls[] = { "efibootmgr", NULL };
	if (run_full(ls, NULL, nvram_parse, NULL, ok, 1)) {
		logf_("  (efibootmgr listing failed: existing entries kept)");
		nvram_nstale = 0;
	}
	for (int i = 0; i < nvram_nstale; i++) {
		char *del[] = { "efibootmgr", "--bootnum", nvram_stale[i],
				"--delete-bootnum", NULL };
		try_(del);
	}
}

/* `kdos-bootctl deploy` for each slot that holds a system, on the target's
 * boot state: the slot started first is the one that has to work. */
static void repair_deploy(void)
{
	static const int ok[] = { 0 };
	static char env[] = "KDOS_BOOTSTATE=" TARGET
			    "/boot/efi/EFI/kdos/bootstate";

	if (!kb_have_prog("kdos-bootctl"))
		fail("kdos-bootctl is not on this medium — no kernel can be "
		     "put on the ESP");
	for (int k = 0; k < 2; k++) {
		int i = k ? !rep_active : rep_active;
		char *a[] = { "env", env, "kdos-bootctl", "deploy",
			      i ? TARGET_B : TARGET, i ? "b" : "a", NULL };

		if (!rep.ready[i])
			continue;
		if (run_full(a, NULL, NULL, NULL, ok, 1) == 0)
			continue;
		if (i == rep_active)
			fail("the kernel of slot %c could not be put on the "
			     "EFI system partition", i ? 'b' : 'a');
		emit('W', "the kernel of slot %c could not be put on the EFI "
			  "system partition; slot %c starts", i ? 'b' : 'a',
		     rep_active ? 'b' : 'a');
	}
}

static void do_boot(void)
{
	char root_uuid[64] = "", esp_uuid[64] = "", b_uuid[64] = "";
	char crypt_opt[128] = "", slot_opt[128] = "";
	/* Slot B's own menu entry, in the shape kdos-bootctl gives the other
	 * slot, or "" on a machine with one root. */
	char b_entry[768] = "";
	/* The CONTAINER this slot's filesystem lives inside, recorded in the
	 * boot state beside the filesystem. Empty on an unencrypted install.
	 * See the bootstate write below. */
	char luks_uuid[64] = "";
	Part p;

	resolve_parts();
	probe_part(part_root, &p);
	kb_strlcpy(root_uuid, p.uuid, sizeof(root_uuid));
	if (part_b[0]) {
		Part bp;
		probe_part(part_b, &bp);
		kb_strlcpy(b_uuid, bp.uuid, sizeof(b_uuid));
		/* A repair meets a slot whose filesystem is gone, and the
		 * other one still starts; it is recorded as no slot, since
		 * the boot state can only name a filesystem. */
		if (!b_uuid[0] && !cfg.dry_run && cfg.plan == PLAN_REPAIR)
			emit('W', "%s holds no filesystem: this system starts "
				  "from slot a, and has no second slot for "
				  "updates until that volume is formatted and "
				  "named with kdos-bootctl set-slot b", part_b);
		else if (!b_uuid[0] && !cfg.dry_run)
			fail("cannot read a UUID back from %s", part_b);
	}
	if (part_esp[0]) {
		Part ep;
		probe_part(part_esp, &ep);
		kb_strlcpy(esp_uuid, ep.uuid, sizeof(esp_uuid));
		if (esp_uuid[0])
			snprintf(slot_opt, sizeof(slot_opt),
				 "bootstate=UUID=%s ", esp_uuid);
	}

	/*
	 * Two UUIDs, and confusing them is the whole trap: `root=` names the
	 * FILESYSTEM inside the container, `cryptdevice=` names the container
	 * itself. The filesystem's UUID does not exist until the container is
	 * open, which is why the initramfs unlocks first and looks second.
	 */
	if (cfg.luks && luks_part[0]) {
		Part lp;
		probe_part(luks_part, &lp);
		if (lp.uuid[0]) {
			snprintf(crypt_opt, sizeof(crypt_opt),
				 "cryptdevice=UUID=%s:%s ", lp.uuid, LUKS_NAME);
			kb_strlcpy(luks_uuid, lp.uuid, sizeof(luks_uuid));
		}
		else if (!cfg.dry_run)
			fail("cannot read the LUKS UUID back from %s",
			     luks_part);
		logf_("LUKS UUID %s", lp.uuid);
	}

	/* The directory that HOLDS the first stage, not the first that
	 * exists: an empty /usr/share/limine is a disk that does not start.
	 * A rehearsal places nothing and needs none. */
	const char *lim = "/usr/share/limine";
	if (!kb_path_exists(lim_file(lim, "BOOTX64.EFI")))
		lim = TARGET "/usr/share/limine";
	if (!kb_path_exists(lim_file(lim, "BOOTX64.EFI"))) {
		if (!cfg.dry_run)
			fail("Limine's BOOTX64.EFI is in neither "
			     "/usr/share/limine nor the target — no bootloader "
			     "to place");
		lim = "/usr/share/limine";
	}

	emit('N', "placing Limine on the ESP");
	mkpath(TARGET "/boot/efi/EFI/BOOT");
	mkpath(TARGET "/boot/efi/EFI/kdos");

	char src[320];

	/*
	 * EVERYTHING THE BOOTLOADER READS LIVES ON THE ESP, AND THAT IS WHAT
	 * MAKES ONE DISK BOOT ON BOTH FIRMWARES. The ESP is vfat, which Limine
	 * reads from BIOS and from UEFI alike and which a UEFI firmware can
	 * also read by itself. A kernel on the root filesystem would need a
	 * filesystem driver, and the installer offers roots — xfs, f2fs, LUKS —
	 * that no bootloader reads before the kernel exists.
	 */
	snprintf(src, sizeof(src), "%s/BOOTX64.EFI", lim);
	must_copy(src, TARGET "/boot/efi/EFI/BOOT/BOOTX64.EFI");

	/*
	 * AND THE 32-BIT FIRMWARE'S FIRST STAGE BESIDE IT, so a disk written on
	 * one machine starts on the other. A 64-bit CPU does not imply a 64-bit
	 * firmware — the early Atom tablets are the case — and firmware reads
	 * only the `EFI/BOOT/BOOT<arch>.EFI` it can execute, so the two never
	 * compete. It costs about a hundred kilobytes of an ESP.
	 *
	 * COPIED WHERE IT EXISTS AND SKIPPED WHERE IT DOES NOT: a Limine built
	 * without `--enable-uefi-ia32` installs no such file, and failing the
	 * install over a fallback for firmware this machine does not have would
	 * throw away a working system.
	 */
	snprintf(src, sizeof(src), "%s/BOOTIA32.EFI", lim);
	if (kb_path_exists(src))
		may_copy(src, TARGET "/boot/efi/EFI/BOOT/BOOTIA32.EFI",
			 "this disk will not start on 32-bit UEFI firmware");
	else
		emit('W', "Limine has no BOOTIA32.EFI — this disk will not "
			  "start on 32-bit UEFI firmware");

	/*
	 * limine-bios.sys IS THE BIOS SECOND STAGE and it is found by NAME, not
	 * by configuration: the MBR code written below searches the root,
	 * /boot, /limine and /boot/limine of each volume for exactly this file.
	 * Placed anywhere else the machine gets as far as the boot code and
	 * stops with "limine-bios.sys not found", which is the only message a
	 * BIOS boot has room to give.
	 */
	snprintf(src, sizeof(src), "%s/limine-bios.sys", lim);
	must_copy(src, TARGET "/boot/efi/limine-bios.sys");
	emit('P', "0.4");

	/*
	 * SLOT A'S OWN DIRECTORY, because each root slot boots its own kernel:
	 * the modules for a kernel exist only in the root it was installed
	 * into, so a slot booted on the other slot's kernel has none. An A/B
	 * update fills EFI/kdos/b/ the same way through `kdos-bootctl deploy`,
	 * which is also where the choice of initramfs below is made for every
	 * later kernel — the `linux` postinstall's, where it wrote one, else
	 * the image's own.
	 */
	/* A repair keeps the menu and the boot state that still start this
	 * system, whose entries may carry words somebody added, and writes the
	 * ones that do not. Its kernels go in through `kdos-bootctl deploy`
	 * below: the two slots hold two releases, each with its own. */
	int repair = cfg.plan == PLAN_REPAIR;
	int menu_ok = repair && ki_repair_menu_ok(TARGET "/boot/efi", &rep);
	int state_ok = repair && ki_repair_state(TARGET "/boot/efi", &rep,
						 &rep_active);
	if (repair) {
		logf_("boot menu: %s", menu_ok ? "starts this system, kept"
					       : "lost, written again");
		logf_("boot state: %s", state_ok ? "names this system, kept"
						 : "lost, written again");
	}

	/* The release in every entry's title and in the first entry's
	 * comment, the words kdos-bootctl's menu_sync writes from the slot's
	 * release record: "KDOS 0.2.1", "KDOS 0.2.1 (slot B)", or "KDOS" and
	 * "KDOS (slot B)" with none. */
	char ver[64], a_note[96] = "", name[80] = "KDOS";
	target_release(ver, sizeof(ver));
	if (ver[0]) {
		snprintf(a_note, sizeof(a_note), ", KDOS %s", ver);
		snprintf(name, sizeof(name), "KDOS %s", ver);
	}

	emit('N', "kernel and initramfs onto the ESP");
	if (repair)
		goto kernels_done;
	mkpath(TARGET "/boot/efi/EFI/kdos/a");
	must_copy(kb_path_exists(TARGET "/boot/initramfs-kdos.cpio.gz")
			  ? TARGET "/boot/initramfs-kdos.cpio.gz"
			  : TARGET "/boot/initramfs.cpio.gz",
		  TARGET "/boot/efi/EFI/kdos/a/initramfs.cpio.gz");
	must_copy(TARGET "/boot/vmlinuz-kdos",
		  TARGET "/boot/efi/EFI/kdos/a/vmlinuz");
	write_slot_release("a");
	/* Slot B boots the kernel of the root it was filled from, which is the
	 * same kernel; it gets its own copy because every later update replaces
	 * one slot's pair and never the other's. */
	if (part_b[0]) {
		mkpath(TARGET "/boot/efi/EFI/kdos/b");
		must_copy(TARGET "/boot/efi/EFI/kdos/a/initramfs.cpio.gz",
			  TARGET "/boot/efi/EFI/kdos/b/initramfs.cpio.gz");
		must_copy(TARGET "/boot/efi/EFI/kdos/a/vmlinuz",
			  TARGET "/boot/efi/EFI/kdos/b/vmlinuz");
		write_slot_release("b");
		snprintf(b_entry, sizeof(b_entry),
			 "\n"
			 "/%s (slot B)\n"
			 "    comment: The other version, for one boot; nothing "
			 "changes\n"
			 "    protocol: linux\n"
			 "    path: boot():/EFI/kdos/b/vmlinuz\n"
			 "    module_path: boot():/EFI/kdos/b/initramfs.cpio.gz\n"
			 "    cmdline: kdos_slot=b %s%sroot=UUID=%s rw "
			 "console=tty0 " KI_QUIET "\n",
			 name, slot_opt, crypt_opt, b_uuid);
	} else {
		esp_room_for_b();
	}
kernels_done:;

	/* The menu's face and wallpaper, so an installed machine looks like the
	 * medium it came from. Both are optional: absent, Limine draws its own
	 * font on a plain backdrop and the entries are unchanged. */
	/*
	 * THE PATH ONLY. The scale, the style and every colour come out of
	 * kcol_limine_conf below, so a machine themed later moves its layout
	 * with its palette rather than keeping whichever arrangement it was
	 * installed under.
	 */
	/*
	 * THE FACE LIVES ON A BOOT VOLUME AND NEVER IN THE ROOT FILESYSTEM.
	 * `psf2limine.py` writes font.bin straight into the ISO tree during
	 * 70_image, so on a live session it is on the ISO9660 volume the
	 * initramfs mounts at /mnt/iso — readable here because TARGET is a
	 * directory below /mnt and not /mnt itself. An install run from an
	 * installed KDOS finds the copy this step put on that machine's own
	 * ESP. Neither found, and the installed menu falls back to Limine's
	 * built-in typeface while the medium it came from does not.
	 */
	const char *fontline = "";
	static const char *const fonts[] = {
		"/mnt/iso/boot/limine/font.bin",
		"/boot/efi/EFI/kdos/font.bin",
	};
	for (size_t i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++)
		if (kb_path_exists(fonts[i])) {
			if (may_copy(fonts[i], TARGET "/boot/efi/EFI/kdos/font.bin",
				     "the boot menu uses Limine's own typeface") == 0)
				fontline = "term_font: boot():/EFI/kdos/font.bin\n"
					   "term_font_size: 8x16\n";
			break;
		}
	/*
	 * The artwork, unlike the face, IS in the root filesystem: the same two
	 * files 70_image reads are shipped by the fs/ overlay, so this resolves
	 * without a mounted medium and an install run from a running system gets
	 * the same backdrop as one run from the stick. The order matches
	 * `110_iso.sh` — the generated backdrop, then the banner.
	 *
	 * The file is dimmed IN ITSELF, because Limine has no wallpaper opacity.
	 * How dark it is belongs to the generator that made it, not to this step.
	 */
	const char *paper = "";
	static const char *const papers[] = {
		"/usr/share/kdos/boot/kdos-backdrop.png",
		"/usr/share/kdos/boot/kdos-banner.png",
	};
	for (size_t i = 0; i < sizeof(papers) / sizeof(papers[0]); i++)
		if (kb_path_exists(papers[i])) {
			if (may_copy(papers[i],
				     TARGET "/boot/efi/EFI/kdos/wallpaper.png",
				     "the boot menu has a plain backdrop") == 0)
				paper = "wallpaper: boot():/EFI/kdos/wallpaper.png\n";
			break;
		}

	/*
	 * THE COLOURS ARE THE INSTALLED SYSTEM'S ACCENT, out of libkcolor, and
	 * they are emitted by the same function the medium's own menu was
	 * written with. Two hand-copied sets of nine literals is how a stick
	 * and the machine installed from it end up different colours.
	 */
	char theme[1024];
	const KcolScheme *boot_sc = kcol_find(cfg.theme);
	if (kcol_limine_conf(boot_sc, theme, sizeof(theme)) >= (int)sizeof(theme))
		kb_die("limine theme block does not fit");

	/* memtest86+ is a payload rather than a program: bad RAM is the one
	 * fault no tool running under an OS can honestly diagnose, because the
	 * OS is in the memory being tested. It has to be BOOTABLE from the
	 * installed machine, not just from the medium — the fault it finds is
	 * usually reported as "this install is unstable" months later. Absent
	 * is a skipped menu entry and not an error; the payload is an EFI
	 * binary, so `if_fw_type` keeps it off a BIOS menu that could not start
	 * it. */
	const char *memtest = "";
	if (kb_path_exists("/usr/share/kdos/memtest86plus/memtest.efi") &&
	    may_copy("/usr/share/kdos/memtest86plus/memtest.efi",
		     TARGET "/boot/efi/EFI/kdos/memtest.efi",
		     "the boot menu has no Memory Test entry") == 0) {
		memtest = "\n/Memory Test (memtest86+)\n"
			  "    comment: Test this machine's RAM (UEFI only)\n"
			  "    protocol: efi\n"
			  "    if_fw_type: UEFI\n"
			  "    path: boot():/EFI/kdos/memtest.efi\n";
	}
	emit('P', "0.7");

	/*
	 * ONE CONFIG AT THE ROOT OF THE ESP, FOUND BY BOTH FIRMWARES. Limine
	 * looks beside its own EFI binary first and then at /boot/limine/,
	 * /boot/, /limine/ and / on each volume; only that last set is searched
	 * on BIOS. The root of the ESP is therefore the one path both find, and
	 * a second copy beside BOOTX64.EFI would be the copy that goes stale.
	 *
	 * TEN SECONDS IS A COUNTDOWN SOMEBODY CAN ACT ON, and it matches the
	 * medium's. Every second of it is boot time spent before the kernel
	 * exists, with nothing else running — but the menu is the only way to
	 * reach the verbose and single-user entries and memtest86+, and a
	 * machine that will not boot needs one of those. A countdown short
	 * enough to miss makes them unreachable on exactly the machine that
	 * needs them. Any keypress cancels it and leaves the menu up.
	 *
	 * `timeout: 0` does not mean "boot at once with a menu"; it boots the
	 * default entry without drawing one, and those entries go with it.
	 */
	if (!menu_ok)
		wr("/boot/efi/limine.conf",
		   "# Written by the KDOS installer.\n"
		   "timeout: 10\n"
		   "default_entry: 1\n"
		   "\n"
		   "%s"
		   "%s%s"
		   "\n"
		   "/%s\n"
		   "    comment: Start this computer (slot A%s)\n"
		   "    protocol: linux\n"
		   "    path: boot():/EFI/kdos/a/vmlinuz\n"
		   "    module_path: boot():/EFI/kdos/a/initramfs.cpio.gz\n"
		   "    cmdline: kdos_slot=a %s%sroot=UUID=%s rw console=tty0 " KI_QUIET "\n"
		   "\n"
		   "/%s (verbose)\n"
		   "    comment: Every kernel message on the console\n"
		   "    protocol: linux\n"
		   "    path: boot():/EFI/kdos/a/vmlinuz\n"
		   "    module_path: boot():/EFI/kdos/a/initramfs.cpio.gz\n"
		   "    cmdline: kdos_slot=a %s%sroot=UUID=%s rw console=tty0 loglevel=7\n"
		   "\n"
		   "/%s (single user)\n"
		   "    comment: A root shell for root's password, no desktop\n"
		   "    protocol: linux\n"
		   "    path: boot():/EFI/kdos/a/vmlinuz\n"
		   "    module_path: boot():/EFI/kdos/a/initramfs.cpio.gz\n"
		   "    cmdline: kdos_slot=a %s%sroot=UUID=%s rw console=tty0 loglevel=7 single\n"
		   "%s%s",
		   theme, paper, fontline, name, a_note,
		   slot_opt, crypt_opt, root_uuid, name,
		   slot_opt, crypt_opt, root_uuid, name,
		   slot_opt, crypt_opt, root_uuid, b_entry, memtest);

	/*
	 * THE OTHER SYSTEMS' LOADERS become chainload entries after the KDOS
	 * ones: Windows' on a reused ESP, and every loader on any other ESP
	 * this machine sees. `kdos-bootctl loaders` writes them, named the
	 * target's file, because the search and the entries' shape are its
	 * and it rewrites them on the installed system. Without it, or when
	 * it fails, the menu holds KDOS alone and the other systems start
	 * from the firmware's boot menu.
	 */
	if (kb_have_prog("kdos-bootctl")) {
		char conf[] = TARGET "/boot/efi/limine.conf";
		char *lv[] = { "kdos-bootctl", "loaders", conf, NULL };
		if (run(lv) != 0)
			emit('W', "the boot menu has no entries for other "
				  "systems; they start from the firmware's "
				  "boot menu");
	}

	/*
	 * The initial boot state, so the machine starts life as slot A with
	 * nothing to roll back to, and with slot B — where the layout made one —
	 * recorded and holding the same system. `kdos update` installs into the
	 * slot not running, puts its kernel in that slot's EFI/kdos/<slot>/ with
	 * `kdos-bootctl deploy` and calls `kdos-bootctl try`, and kdos-bootctl
	 * rewrites the /KDOS entries above for every change of state. The
	 * entries written here are the shape it regenerates, and the command
	 * line it carries over.
	 *
	 * Written straight rather than through kdos-bootctl: this runs from the
	 * live image against a target at /mnt/kinstall, and the tool's default path is
	 * the RUNNING system's ESP. One file, and the format is in bootctl.c.
	 *
	 * `crypt_a` IS WHAT JOINS THE TWO MECHANISMS. `slot_a` is the
	 * FILESYSTEM and `crypt_a` is the container it is inside; the command
	 * line can name only one `cryptdevice=`, so a second slot inside a
	 * second container is only reachable because each slot records its
	 * own and the initramfs asks after it has chosen. Empty here on an
	 * unencrypted install, which is the fallback to the command line. On
	 * the A/B layout both slots are volumes of one group inside one
	 * container, so both name it.
	 */
	if (esp_uuid[0] && !state_ok) {
		mkpath(TARGET "/boot/efi/EFI/kdos");
		wr("/boot/efi/EFI/kdos/bootstate",
		   "# KDOS boot state. Written by the installer; maintained by\n"
		   "# kdos-bootctl.\n"
		   "slot_a   = %s\n"
		   "slot_b   = %s\n"
		   "crypt_a  = %s\n"
		   "crypt_b  = %s\n"
		   "active   = %s\n"
		   "try      = \n"
		   "attempts = 0\n",
		   root_uuid, b_uuid, luks_uuid, b_uuid[0] ? luks_uuid : "",
		   repair && rep_active ? "b" : "a");
	}
	/* Each slot's kernel out of its own root, and the menu's entries made
	 * again from the state: the slot it starts first. */
	if (repair)
		repair_deploy();

	/*
	 * THE CONSOLE MAP FOR THE DISK PASSPHRASE, beside the boot state: the
	 * initramfs reads EFI/kdos/keymap while it has the ESP mounted for
	 * `select` and loads that map on tty1 before it asks. It is one image
	 * for every machine and runs before the root holding /etc/keymap is
	 * open, so without this file the prompt types with the kernel's US map
	 * and a passphrase set on any other layout cannot be entered. The
	 * name is the one the keyboard step resolved into /etc/keymap, which
	 * runs before this one; kdos-settingsd keeps the two in step after.
	 */
	if (ki_keymap_name_ok(cfg.keymap))
		wr("/boot/efi/EFI/kdos/keymap", "%s\n", cfg.keymap);
	else
		emit('W', "the console keymap '%s' is not a kbd map name — the "
			  "disk passphrase prompt types with the US map",
		     cfg.keymap);

	/*
	 * THE BIOS BOOT CODE IS WRITTEN WHATEVER THIS MACHINE BOOTED AS, so a
	 * disk installed on a UEFI machine also starts on a legacy one. On a
	 * GPT disk Limine's BIOS stage goes into the BIOS boot partition whose
	 * number is passed — the erase plan's own, or one a reused disk
	 * already has — because the gap after the boot sector holds the GPT;
	 * on a dos table it goes into that gap and takes no number. A reused
	 * GPT disk with no BIOS boot partition gets none and starts on UEFI
	 * only.
	 *
	 * A FAILURE STOPS THE INSTALL ONLY WHERE IT LEAVES THIS MACHINE
	 * UNABLE TO START IT. Booted from legacy BIOS, the BIOS stage is the
	 * only way in, so the step fails; on UEFI the EFI path above is
	 * complete and the failure is a warning the Install and Done pages
	 * list. Limine's own `error:` lines are in kinstall.log either way.
	 */
	int bb = ki_bios_boot_part();
	const Disk *bd = disk_by_path(cfg.disk);
	if (cfg.plan == PLAN_BESIDE || (repair && rep.beside) ||
	    (repair && ki_sys.uefi &&
	     (bb < 0 || (bd && ki_disk_windows(bd))))) {
		/* The first sector and any BIOS boot partition here belong to
		 * the system that was on the disk first. */
		logf_("no BIOS boot code: %s keeps the one it has", cfg.disk);
		if (!ki_sys.uefi)
			emit('W', "this KDOS was added beside another system "
				  "and starts on UEFI only; this machine "
				  "started in legacy BIOS mode");
	} else if (bb < 0) {
		bios_problem("%s has no BIOS boot partition — this disk starts "
			     "on UEFI only", cfg.disk);
	} else if (!kb_have_prog("limine")) {
		bios_problem("limine not on PATH — no BIOS boot code written; "
			     "this disk starts on UEFI only");
	} else {
		char disk[64], num[12];
		kb_strlcpy(disk, cfg.disk, sizeof(disk));
		snprintf(num, sizeof(num), "%d", bb);
		emit('N', "BIOS boot code onto %s", cfg.disk);
		char *bi[] = { "limine", "bios-install", disk, bb ? num : NULL,
			       NULL };
		if (run(bi) != 0)
			bios_problem("limine bios-install failed (see "
				     "/var/log/kinstall.log) — this disk "
				     "starts on UEFI only");
	}

	if (kb_have_prog("efibootmgr") && ki_sys.uefi) {
		char disk[64];
		/*
		 * THE ENTRY NAMES ONE PATH, so it has to be the one THIS
		 * firmware can execute — an NVRAM entry pointing at a binary
		 * the firmware cannot load is a boot option that fails rather
		 * than falls through. Both files are on the ESP above; only
		 * the removable-media fallback picks between them by itself.
		 *
		 * 0 bits is a kernel that did not publish the width, and is
		 * read as 64: that is nearly every machine, and being wrong
		 * leaves a 32-bit firmware booting through the fallback path
		 * instead of through its own entry.
		 */
		const char *loader = ki_sys.fw_bits == 32
					     ? "\\EFI\\BOOT\\BOOTIA32.EFI"
					     : "\\EFI\\BOOT\\BOOTX64.EFI";

		/*
		 * THE ENTRY NAMES THE PARTITION THE ESP IS ACTUALLY ON, and
		 * that is measured rather than assumed: only the wipe plan
		 * lays the ESP out at index 1, and a reuse install takes
		 * whichever partition the user picked. An entry naming any
		 * other partition is a boot option the firmware cannot load.
		 * Without a measured index no entry is written at all — the
		 * removable-media fallback still starts this disk, and a
		 * guessed index would take that chance away.
		 */
		int esp_part = part_index(part_esp);
		/* A dry run has no partition table to measure; the command is
		 * logged and never executed. */
		if (esp_part < 0 && cfg.dry_run)
			esp_part = 1;

		char pn[8];
		int w = esp_part < 0 ? -1 : snprintf(pn, sizeof(pn), "%d",
						     esp_part);
		if (w < 0 || (size_t)w >= sizeof(pn)) {
			emit('W', "no partition index for %s — no NVRAM boot "
				  "entry; this disk boots through the "
				  "removable-media fallback",
			     part_esp);
		} else {
			kb_strlcpy(disk, cfg.disk, sizeof(disk));
			nvram_drop_stale();
			char *eb[] = { "efibootmgr", "--create", "--disk", disk,
				       "--part", pn, "--loader", (char *)loader,
				       "--label", "KDOS", NULL };
			try_(eb);
		}
	}
	emit('P', "1");
}

static void do_finish(void)
{
	emit('N', "flushing");
	if (!cfg.dry_run)
		sync();
	unmount_below(TARGET_B "/");
	unmount_below(TARGET "/");
	char *u[] = { "umount", TARGET, NULL };
	try_(u);
	/* THE INSTALL'S DISK IS LET GO: its volume group deactivated and its
	 * container closed, as Prepare does before it writes. Left active, the
	 * group's name stands on this disk, and an install onto another disk
	 * from the same live session refuses it as a clash. Only the
	 * partitions the install made are wholly its own; a reused disk may
	 * hold volumes this session still uses. */
	if (ki_own_layout())
		release_layout();
	emit('P', "1");
}

/* ── a repair's own steps ──────────────────────────────────────────────── */

static void repair_unmount(void)
{
	unmount_below(TARGET_B "/");
	unmount_below(TARGET "/");
	char *b[] = { "umount", TARGET_B, NULL };
	char *a[] = { "umount", TARGET, NULL };
	if (kb_path_exists(TARGET_B))
		try_(b);
	if (kb_path_exists(TARGET))
		try_(a);
}

/* The system named by the answers into this process's own names for its
 * partitions. Each step asks for it: a retried step runs in a child of its
 * own, which no Prepare came before. */
static void repair_load(void)
{
	const KiFound *f;
	char why[256];

	if (rep.disk[0])
		return;
	if (ki_repair_check(why, sizeof(why)) || !(f = ki_repair_pick(why, sizeof(why))))
		fail("%s", why);
	rep = *f;
	rep_active = ki_repair_slot(&rep);
	kb_strlcpy(cfg.disk, rep.disk, sizeof(cfg.disk));
	cfg.luks = rep.luks[0] != 0;
	kb_strlcpy(luks_part, rep.luks, sizeof(luks_part));
	kb_strlcpy(part_root, rep.root[0], sizeof(part_root));
	kb_strlcpy(part_b, rep.root[1], sizeof(part_b));
	kb_strlcpy(part_home, rep.home, sizeof(part_home));
	kb_strlcpy(cfg.keymap, rep.keymap[0] ? rep.keymap : "us",
		   sizeof(cfg.keymap));
	if (rep.accent[0])
		kb_strlcpy(cfg.theme, rep.accent, sizeof(cfg.theme));
	logf_("root = %s", part_root);
	if (part_b[0])
		logf_("B    = %s", part_b);
	if (rep.luks[0])
		logf_("LUKS = %s", rep.luks);
}

/*
 * A SESSION SAVED BY HIBERNATION ENDS HERE, before a filesystem of its system
 * is checked or mounted: it still has them mounted, and the next start would
 * wake it over what the repair changed. Asked again before the mounts, since
 * an ESP that could not be mounted at first may have been mended by the check.
 */
static void repair_unsave(void)
{
	char esp[64], why[256];
	int format, rc;

	if (ki_repair_esp(&rep, esp, sizeof(esp), &format, why, sizeof(why)) ||
	    format)
		return;
	unmount_dev(esp);
	mkpath(TARGET);
	char *m[] = { "mount", "-t", "vfat", esp, TARGET, NULL };
	if (cfg.dry_run) {
		logf_("would drop a hibernated session noted on %s", esp);
		return;
	}
	if (run(m)) {
		logf_("%s cannot be mounted to look for a hibernated session",
		      esp);
		return;
	}
	rc = ki_repair_unsave(TARGET);
	/* The live desktop looks at every new mount, and one it is still
	 * reading is busy for a moment. */
	for (int i = 0; umount2(TARGET, 0) < 0; i++) {
		if (errno != EBUSY || i == 40)
			fail("cannot unmount %s: %s", esp, strerror(errno));
		usleep(250000);
	}
	if (rc < 0)
		fail("the session this system saved when it hibernated cannot "
		     "be dropped from %s, and would damage what is repaired",
		     esp);
	if (rc)
		emit('W', "this system was hibernated; its saved session is "
			  "dropped and it starts afresh");
}

static void repair_prepare(void)
{
	if (geteuid() != 0 && !cfg.dry_run)
		fail("kinstall must run as root");
	repair_load();
	emit('N', "%s on %s", rep.name[ki_repair_slot(&rep)], rep.disk);
	repair_unmount();
	unmount_dev(part_root);
	if (part_b[0])
		unmount_dev(part_b);
	if (part_home[0])
		unmount_dev(part_home);
	repair_unsave();
	emit('P', "1");
}

/*
 * EACH CHECKER IN THE MODE THAT DECIDES NOTHING BY ITSELF: what it can mend
 * without losing a file it mends, and damage it would have to choose about
 * stops the repair with the command to run, before anything is mounted for
 * writing. Damage in a slot that holds no system (not `needed`) is only named:
 * the other slot is still there to start. xfs_repair refuses a dirty journal,
 * which a mount replays, so an xfs is mounted once first; btrfs has no such
 * mode and is only read.
 */
static void repair_check_fs(const char *dev, int needed)
{
	static const int zero[] = { 0 }, mended[] = { 0, 1 };
	char *ext[] = { "e2fsck", "-f", "-p", (char *)dev, NULL };
	char *xfs[] = { "xfs_repair", (char *)dev, NULL };
	char *btr[] = { "btrfs", "check", "--readonly", (char *)dev, NULL };
	char *f2f[] = { "fsck.f2fs", "-a", (char *)dev, NULL };
	char *fat[] = { "fsck.vfat", "-a", (char *)dev, NULL };
	char **a;
	Part p;
	int rc, nok = 1;

	probe_part(dev, &p);
	a = !strcmp(p.fstype, "ext4")	 ? ext
	    : !strcmp(p.fstype, "xfs")	 ? xfs
	    : !strcmp(p.fstype, "btrfs") ? btr
	    : !strcmp(p.fstype, "f2fs")	 ? f2f
	    : !strcmp(p.fstype, "vfat")	 ? fat
					 : NULL;
	if (!a) {
		logf_("%s holds no filesystem to check", dev);
		return;
	}
	if (!kb_have_prog(a[0])) {
		emit('W', "%s is not on this medium — %s was not checked", a[0],
		     dev);
		return;
	}
	emit('N', "%s", dev);
	if (a == xfs) {
		char *m[] = { "mount", (char *)dev, TARGET, NULL };
		char *u[] = { "umount", TARGET, NULL };

		mkpath(TARGET);
		if (run(m) == 0)
			run(u);
	}
	/* These exit 1 for errors they have corrected. */
	if (a == ext || a == fat || a == f2f)
		nok = 2;
	rc = run_full(a, NULL, NULL, NULL, nok == 2 ? mended : zero, nok);
	if (rc && a == fat)
		emit('W', "fsck.vfat could not mend %s (see the log)", dev);
	else if (rc && !needed)
		emit('W', "%s, which holds no system to start, could not be "
			  "mended (see the log)", dev);
	else if (rc)
		fail("%s is damaged in a way that needs a decision; copy its "
		     "files off first, then run %s %s", dev, a[0], dev);
}

static void repair_check(void)
{
	char esp[64], why[256];
	int format;

	repair_load();
	for (int i = 0; i < 2; i++)
		if (rep.root[i][0])
			repair_check_fs(rep.root[i], rep.ready[i]);
	emit('P', "0.6");
	if (part_home[0])
		repair_check_fs(part_home, 1);
	emit('P', "0.9");
	if (!ki_repair_esp(&rep, esp, sizeof(esp), &format, why, sizeof(why)) &&
	    !format) {
		unmount_dev(esp);
		repair_check_fs(esp, 1);
	}
	emit('P', "1");
}

static void repair_mount(void)
{
	char why[256], esp[64];
	int format;
	Part p;

	repair_load();
	repair_unmount();
	repair_unsave();
	if (rep.ready[0] || !part_b[0]) {
		mkpath(TARGET);
		emit('N', "mounting %s at %s", part_root, TARGET);
		char *m[] = { "mount", part_root, TARGET, NULL };
		must(m);
	}
	if (rep.ready[1]) {
		mkpath(TARGET_B);
		emit('N', "mounting %s at %s", part_b, TARGET_B);
		char *m[] = { "mount", part_b, TARGET_B, NULL };
		must(m);
	}
	if (!(cfg.repair & KI_REPAIR_BOOT)) {
		emit('P', "1");
		return;
	}

	if (ki_repair_esp(&rep, esp, sizeof(esp), &format, why, sizeof(why)))
		fail("%s", why);
	kb_strlcpy(part_esp, esp, sizeof(part_esp));
	unmount_dev(part_esp);
	if (format && !ki_repair_blank(part_esp))
		fail("%s holds data but no filesystem that can be read, and "
		     "may hold another system's loader; mend it with fsck.vfat "
		     "-a %s, or empty it with wipefs -a and mkfs.vfat -F 32, "
		     "and repair again", part_esp, part_esp);
	if (format) {
		/* The old volume id again, so every fstab still names it. */
		char id[16] = "";
		size_t n = 0;

		for (const char *c = rep.esp_uuid; *c && n + 1 < sizeof(id); c++)
			if (isxdigit((unsigned char)*c))
				id[n++] = *c;
		id[n] = 0;
		emit('N', "formatting the empty %s as FAT32", part_esp);
		char *mk[] = { "mkfs.vfat", "-F", "32", "-n", "KDOS_EFI",
			       n == 8 ? "-i" : part_esp,
			       n == 8 ? id : NULL, part_esp, NULL };
		must(mk);
	}
	mkpath(TARGET "/boot/efi");
	emit('N', "mounting %s at %s/boot/efi", part_esp, TARGET);
	char *me[] = { "mount", part_esp, TARGET "/boot/efi", NULL };
	must(me);
	probe_part(part_esp, &p);
	if (p.uuid[0] && strcasecmp(p.uuid, rep.esp_uuid)) {
		for (int i = 0; i < 2; i++) {
			const char *root = i ? TARGET_B : TARGET;
			int rc = rep.ready[i] ? ki_repair_fstab(root, p.uuid)
					      : 0;

			if (rc < 0)
				fail("cannot write %s/etc/fstab: %s", root,
				     strerror(errno));
			if (rc)
				logf_("%s/etc/fstab: /boot/efi is UUID=%s",
				      root, p.uuid);
		}
	}
	emit('P', "1");
}

/* The new password in one slot. An account made since the other slot was last
 * filled is in one slot alone; only the slot whose accounts were listed has to
 * hold it, and it is written first. */
static void repair_slot_password(int i, const char *hash, int must_have)
{
	const char *root = i ? TARGET_B : TARGET;
	int rc = ki_repair_shadow(root, cfg.username, hash);

	if (rc < 0)
		fail("cannot write %s/etc/shadow: %s", root, strerror(errno));
	if (rc)
		logf_("updated %s/etc/shadow", root);
	else if (must_have)
		fail("%s/etc/shadow has no account '%s'", root, cfg.username);
	else
		emit('W', "slot %c has no account '%s'; its password is set in "
			  "slot %c alone", i ? 'b' : 'a', cfg.username,
		     i ? 'a' : 'b');
}

static void repair_password(void)
{
	const char *hash = hash_password(cfg.userpass);

	repair_load();
	int first = ki_repair_slot(&rep);
	repair_slot_password(first, hash, 1);
	if (rep.ready[!first])
		repair_slot_password(!first, hash, 0);
	emit('W', "KWallet still opens with %s's old password; it asks for it "
		  "at the next login", cfg.username);
	emit('P', "1");
}

static void repair_finish(void)
{
	repair_load();
	emit('N', "flushing");
	if (!cfg.dry_run)
		sync();
	repair_unmount();
	/* The group and the container go down with the rest, so the disk can
	 * be unplugged, and an install after this finds no clash. */
	if (part_b[0] || rep.home[0]) {
		char vg[64];
		const char *at = rep.root[0] + strlen("/dev/");

		snprintf(vg, sizeof(vg), "%.*s", (int)strcspn(at, "/"), at);
		char *v[] = { "lvm", "vgchange", "-an", vg, NULL };
		try_(v);
	}
	/* Whatever name its container was opened under: with several encrypted
	 * systems the fixed name may be another's. */
	if (rep.luks[0] && !cfg.dry_run) {
		char real[PATH_MAX];

		release_holders(kb_basename(realpath(rep.luks, real)
						    ? real : rep.luks), 0);
	}
	emit('P', "1");
}

/* ══════════════════════════════════════════════════════════════════════ */

int ki_packs_run(int fd, const char *root)
{
	wfd = fd;
	packs_root = root;
	do_apps();
	do_firmware();
	packs_root = TARGET;
	emit('D', "%s", "");
	return 0;
}

int ki_copy_run(int fd, char *const argv[])
{
	static const int ok[] = { 0 };

	wfd = fd;
	rsync_total_bytes = rsync_link_bytes = 0;
	rsync_prof = NULL;
	return rsync_run(argv, ok, 1);
}

/* The writers' lines, into the log the parent keeps. */
static void child_log(const char *line)
{
	emit('L', "%s", line);
}

int install_child_main(int fd, int from_step)
{
	wfd = fd;
	ki_log_hook = child_log;

	/* Nothing but the protocol may reach the pipe, and nothing at all may
	 * reach the terminal — the parent still owns it in raw mode. */
	int null = open("/dev/null", O_RDWR);
	if (null >= 0) {
		dup2(null, 0);
		dup2(null, 1);
		dup2(null, 2);
		if (null > 2)
			close(null);
	}

	static void (*const fns[S_COUNT])(void) = {
		do_prepare, do_partition, do_format, do_mount, do_copy,
		do_apps, do_firmware, do_config, do_accounts, do_theme, do_slotb, do_boot,
		do_finish,
	};

	static void (*const rfns[R_COUNT])(void) = {
		repair_prepare, repair_check, repair_mount, do_boot,
		repair_password, repair_finish,
	};

	if (cfg.dry_run)
		logf_("DRY RUN — nothing is written to any disk");

	for (int i = from_step; i < nsteps(); i++) {
		if (step_skipped(i)) {
			emit('K', "%d", i);
			continue;
		}
		emit('S', "%d", i);
		emit('P', "-1");
		(cfg.plan == PLAN_REPAIR ? rfns : fns)[i]();
	}

	emit('D', "%s", "");
	return 0;
}
