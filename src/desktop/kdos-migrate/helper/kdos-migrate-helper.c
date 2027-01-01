/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-migrate-helper — one Windows volume, opened so it can only be read
 *
 *   pkexec /usr/libexec/kdos-migrate/kdos-migrate-helper open <device>
 *
 * <device> is a kernel name under /sys/class/block, `sda3` or `nvme0n1p3`,
 * never a path. The first line on standard input is the BitLocker recovery
 * key or password, empty for a volume that has none. When the volume is open
 * `ready <directory>` is printed, and it stays open for as long as standard
 * input does.
 *
 * WHY NOT UDISKS. Windows' fast startup leaves its volume marked dirty at
 * every shutdown, udisks mounts read-write, and the kernel refuses that for a
 * dirty volume; so the usual Windows volume does not open there at all. A
 * read-only mount does open it, and is all that reading needs.
 *
 * NOTHING BENEATH THIS CAN WRITE. MS_RDONLY alone is the filesystem's
 * promise: a driver may still replay a journal. So the partition is opened
 * O_RDONLY and put behind a read-only loop device, and the filesystem (and
 * dm-crypt before it) is given that: the block layer refuses a write whoever
 * asks. The partition is also claimed (O_EXCL), as a mount claims it. A volume
 * something has mounted or unlocked already is refused rather than read under
 * a writer, in whatever mount namespace it is, and nothing can mount or unlock
 * it for writing while this has it.
 *
 * WHAT THE GRANT REACHES. The polkit action covers this program, which takes
 * one verb, opens only a block device whose first sector says NTFS or
 * BitLocker, and mounts it nosuid, nodev, noexec and with no symbolic link
 * followed, so a junction on the volume cannot lead a copy to a file of this
 * machine's. The mount belongs to the caller (PKEXEC_UID) and nobody else can
 * enter it. Windows' own permissions are not applied: whoever may approve
 * this could read the disk anyway.
 *
 * IT ENDS WHEN STANDARD INPUT CLOSES, or on SIGTERM, SIGINT or SIGHUP: the
 * caller is not root and may not signal this, but closing a pipe is something
 * no root process can stop it doing, and a caller that crashes closes it too.
 * Then the mount, the mapping and the loop device go in that order.
 *
 * The key is never an argument, where any process could read it, and is wiped
 * once cryptsetup has been given it.
 *
 * Exit status: 0 closed as asked; 1 failed, with the reason on standard
 * error; 2 usage; 3 the volume is locked and no key was given; 4 the key does
 * not open it; 5 something else has the volume; 6 not a Windows volume.
 * ---------------------------------
 */

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/loop.h>
#include <poll.h>
#include <pwd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <sys/signalfd.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <unistd.h>

#include "kbase.h"

#define MH_NAME "kdos-migrate-helper"
#define MH_PATH "/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin"
#define MH_ROOT "/run/kdos-migrate"

#ifndef MS_NOSYMFOLLOW
#define MS_NOSYMFOLLOW 256
#endif

enum { MH_FAIL = 1, MH_USAGE, MH_LOCKED, MH_BADKEY, MH_BUSY, MH_NOTWIN };
enum { MH_SIG_NONE, MH_SIG_NTFS, MH_SIG_BITLOCKER };

/* What the helper has made and has to take away again. */
static struct {
	int src, loop;
	char loopdev[32], map[48], dir[64];
	int mapped, mounted, made;
} mh = { .src = -1, .loop = -1 };

/* A kernel block device name. No `/` or `.` can be in it, so it cannot leave
 * /dev, and it cannot be read as an option by anything it is handed to. */
static int mh_name_ok(const char *s)
{
	size_t n = strlen(s);

	if (!n || n > 31 || !isalnum((unsigned char)*s))
		return 0;
	for (; *s; s++)
		if (!isalnum((unsigned char)*s) && *s != '-' && *s != '_')
			return 0;
	return 1;
}

/* What the first sector says the volume is. */
static int mh_signature(const unsigned char *b, size_t n)
{
	if (n < 512)
		return MH_SIG_NONE;
	if (!memcmp(b + 3, "NTFS    ", 8))
		return MH_SIG_NTFS;
	if (!memcmp(b + 3, "-FVE-FS-", 8))
		return MH_SIG_BITLOCKER;
	return MH_SIG_NONE;
}

static int mh_say(int code, const char *fmt, const char *a, const char *b)
{
	fprintf(stderr, MH_NAME ": ");
	fprintf(stderr, fmt, a, b);
	fputc('\n', stderr);
	return code;
}

static void mh_wipe(char *s, size_t n)
{
	volatile char *p = s;

	while (n--)
		*p++ = 0;
}

/* Everything undone, last made first. A program still reading the mount
 * keeps it alive after a lazy unmount, and the mapping under it is then
 * removed by the kernel when that reader lets go. */
static void mh_close(void)
{
	if (mh.mounted) {
		for (int i = 0; i < 20; i++) {
			if (umount2(mh.dir, UMOUNT_NOFOLLOW) == 0) {
				mh.mounted = 0;
				break;
			}
			if (errno != EBUSY)
				break;
			usleep(100000);
		}
		if (mh.mounted)
			umount2(mh.dir, MNT_DETACH | UMOUNT_NOFOLLOW);
		mh.mounted = 0;
	}
	if (mh.made)
		rmdir(mh.dir);
	if (mh.mapped) {
		KbArgv a = { 0 };

		kb_argv_add(&a, "cryptsetup");
		kb_argv_add(&a, "close");
		kb_argv_add(&a, "--deferred");
		kb_argv_add(&a, mh.map);
		kb_argv_end(&a);
		kb_run(&a);
	}
	/* The loop device clears itself when its last holder is gone. */
	if (mh.loop >= 0)
		close(mh.loop);
	if (mh.src >= 0)
		close(mh.src);
}

/* /dev/<name>, read-only and claimed, and only when it is the device sysfs
 * calls that. EBUSY when something else has claimed it: a mount, a mapping or
 * another of these. The last is given two seconds to finish, because the
 * assistant closes one helper and may start the next at once. */
static int mh_open_device(const char *name)
{
	char path[96], line[64];
	unsigned maj, min;
	struct stat st;
	int fd;

	snprintf(path, sizeof(path), "/sys/class/block/%s/dev", name);
	if (kb_read_line_file(path, line, sizeof(line)) < 0 ||
	    sscanf(line, "%u:%u", &maj, &min) != 2) {
		errno = ENODEV;
		return -1;
	}
	snprintf(path, sizeof(path), "/dev/%s", name);
	for (int i = 0;; i++) {
		fd = open(path, O_RDONLY | O_EXCL | O_NOFOLLOW | O_CLOEXEC);
		if (fd >= 0)
			break;
		if (errno != EBUSY || i == 20)
			return -1;
		usleep(100000);
	}
	if (fstat(fd, &st) != 0 || !S_ISBLK(st.st_mode) ||
	    st.st_rdev != makedev(maj, min)) {
		close(fd);
		errno = ENODEV;
		return -1;
	}
	return fd;
}

/* mh.src behind a read-only loop device, mh.loop and mh.loopdev. Another
 * program may take the free number between the two calls, so a busy one is
 * asked for again. */
static int mh_loop(void)
{
	int ctl = open("/dev/loop-control", O_RDWR | O_CLOEXEC);

	if (ctl < 0)
		return -1;
	for (int i = 0; i < 16; i++) {
		struct loop_config cfg = { .fd = (unsigned)mh.src };
		int n = ioctl(ctl, LOOP_CTL_GET_FREE);

		if (n < 0)
			break;
		snprintf(mh.loopdev, sizeof(mh.loopdev), "/dev/loop%d", n);
		mh.loop = open(mh.loopdev, O_RDONLY | O_CLOEXEC);
		if (mh.loop < 0) {
			/* devtmpfs makes the node as the device appears. */
			usleep(50000);
			continue;
		}
		cfg.info.lo_flags = LO_FLAGS_READ_ONLY | LO_FLAGS_AUTOCLEAR;
		snprintf((char *)cfg.info.lo_file_name, LO_NAME_SIZE,
			 "kdos-migrate");
		if (ioctl(mh.loop, LOOP_CONFIGURE, &cfg) == 0) {
			int ro = 0;

			close(ctl);
			if (ioctl(mh.loop, BLKROGET, &ro) != 0 || !ro) {
				errno = EROFS;
				return -1;
			}
			return 0;
		}
		close(mh.loop);
		mh.loop = -1;
		if (errno != EBUSY)
			break;
	}
	close(ctl);
	return -1;
}

/* 0 mapped, else an exit status. */
static int mh_unlock(char *key)
{
	KbArgv a = { 0 };
	int rc;

	snprintf(mh.map, sizeof(mh.map), "kdos-migrate-%d", (int)getpid());
	kb_argv_add(&a, "cryptsetup");
	kb_argv_add(&a, "open");
	kb_argv_add(&a, "--type");
	kb_argv_add(&a, "bitlk");
	kb_argv_add(&a, "--readonly");
	kb_argv_add(&a, "--key-file");
	kb_argv_add(&a, "-");
	kb_argv_add(&a, mh.loopdev);
	kb_argv_add(&a, mh.map);
	kb_argv_end(&a);
	rc = kb_run_feed(&a, key, strlen(key));
	if (rc == 0) {
		mh.mapped = 1;
		return 0;
	}
	/* cryptsetup's own statuses: 2 is a password that opens nothing, and
	 * 1 a well-formed recovery key that does not. The rest of the command
	 * is fixed, so 1 cannot be about anything else. */
	if (rc == 1 || rc == 2)
		return mh_say(MH_BADKEY, "the key does not open %s%s",
			      "this volume", "");
	return mh_say(MH_FAIL, "%s%s", "cryptsetup could not open the volume",
		      rc == 127 ? ": it is not installed" : "");
}

static int mh_mount(uid_t uid)
{
	char from[96], opt[128];
	struct passwd *pw = getpwuid(uid);
	struct stat st;

	if (mkdir(MH_ROOT, 0755) != 0 && errno != EEXIST)
		return mh_say(MH_FAIL, "%s: %s", MH_ROOT, strerror(errno));
	/* /run is root's, so this can only be ours; checked because everything
	 * below trusts it. */
	if (lstat(MH_ROOT, &st) != 0 || !S_ISDIR(st.st_mode) || st.st_uid)
		return mh_say(MH_FAIL, "%s: %s", MH_ROOT, "not root's");
	snprintf(mh.dir, sizeof(mh.dir), MH_ROOT "/%d", (int)getpid());
	if (mkdir(mh.dir, 0700) != 0)
		return mh_say(MH_FAIL, "%s: %s", mh.dir, strerror(errno));
	mh.made = 1;
	if (mh.mapped)
		snprintf(from, sizeof(from), "/dev/mapper/%s", mh.map);
	else
		snprintf(from, sizeof(from), "%s", mh.loopdev);
	snprintf(opt, sizeof(opt), "uid=%u,gid=%u,umask=0077,iocharset=utf8",
		 (unsigned)uid, pw ? (unsigned)pw->pw_gid : (unsigned)uid);
	if (mount(from, mh.dir, "ntfs3",
		  MS_RDONLY | MS_NOSUID | MS_NODEV | MS_NOEXEC |
			  MS_NOSYMFOLLOW | MS_NOATIME,
		  opt) != 0)
		return mh_say(MH_FAIL, "the volume does not mount: %s%s",
			      strerror(errno), "");
	mh.mounted = 1;
	return 0;
}

static void mh_stop_set(sigset_t *set)
{
	sigemptyset(set);
	sigaddset(set, SIGTERM);
	sigaddset(set, SIGINT);
	sigaddset(set, SIGHUP);
}

/* Until standard input ends or a signal asks. What the caller writes after
 * the key is read and dropped. */
static void mh_hold(void)
{
	sigset_t set;
	int sfd;

	mh_stop_set(&set);
	sfd = signalfd(-1, &set, SFD_CLOEXEC);
	for (;;) {
		struct pollfd p[2] = {
			{ .fd = STDIN_FILENO, .events = POLLIN },
			{ .fd = sfd, .events = POLLIN },
		};
		char drop[256];

		if (poll(p, 2, -1) < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if (p[1].revents)
			break;
		if (p[0].revents) {
			ssize_t n = read(STDIN_FILENO, drop, sizeof(drop));

			if (n == 0 || (n < 0 && errno != EINTR &&
				       errno != EAGAIN))
				break;
		}
	}
	if (sfd >= 0)
		close(sfd);
}

/* One line of standard input, unbuffered, so nothing after it is taken. */
static int mh_read_key(char *key, size_t cap)
{
	size_t n = 0;

	for (;;) {
		char c;
		ssize_t r = read(STDIN_FILENO, &c, 1);

		if (r < 0 && errno == EINTR)
			continue;
		if (r <= 0)
			return -1;
		if (c == '\n')
			break;
		if (n + 1 >= cap)
			return -1;
		key[n++] = c;
	}
	key[n] = 0;
	return 0;
}

static int mh_open(const char *name, uid_t uid)
{
	unsigned char head[512];
	char key[512];
	int kind, rc;

	if (mh_read_key(key, sizeof(key)) != 0)
		return mh_say(MH_FAIL, "%s%s",
			      "no key line on standard input", "");
	mh.src = mh_open_device(name);
	if (mh.src < 0) {
		int busy = errno == EBUSY;

		mh_wipe(key, sizeof(key));
		if (busy)
			return mh_say(MH_BUSY, "%s is in use already%s", name,
				      "");
		return mh_say(MH_FAIL, "%s is not a disk volume here%s", name,
			      "");
	}
	kind = mh_signature(head,
			    pread(mh.src, head, sizeof(head), 0) ==
					    (ssize_t)sizeof(head)
				    ? sizeof(head) : 0);
	if (kind == MH_SIG_NONE) {
		mh_wipe(key, sizeof(key));
		return mh_say(MH_NOTWIN, "%s is not a Windows volume%s", name,
			      "");
	}
	if (kind == MH_SIG_BITLOCKER && !*key)
		return mh_say(MH_LOCKED, "%s is locked with BitLocker%s", name,
			      "");
	if (mh_loop() != 0) {
		mh_wipe(key, sizeof(key));
		return mh_say(MH_FAIL, "no read-only loop device: %s%s",
			      strerror(errno), "");
	}
	if (kind == MH_SIG_BITLOCKER) {
		rc = mh_unlock(key);
		mh_wipe(key, sizeof(key));
		if (rc != 0)
			return rc;
	}
	mh_wipe(key, sizeof(key));
	rc = mh_mount(uid);
	if (rc != 0)
		return rc;
	printf("ready %s\n", mh.dir);
	fflush(stdout);
	mh_hold();
	return 0;
}

#ifndef MH_NO_MAIN
int main(int argc, char **argv)
{
	const char *who = getenv("PKEXEC_UID");
	char *end = NULL;
	unsigned long uid;
	sigset_t stop;
	int rc;

	if (argc != 3 || strcmp(argv[1], "open") || !mh_name_ok(argv[2])) {
		fprintf(stderr, "usage: " MH_NAME " open <device>\n");
		return MH_USAGE;
	}
	uid = who && isdigit((unsigned char)*who) ? strtoul(who, &end, 10) : 0;
	if (geteuid() != 0 || !end || *end) {
		fprintf(stderr, MH_NAME ": run through pkexec\n");
		return MH_USAGE;
	}
	/* Nothing the caller set reaches a program started here. */
	clearenv();
	setenv("PATH", MH_PATH, 1);
	setenv("LC_ALL", "C", 1);
	signal(SIGPIPE, SIG_IGN);
	umask(022);
	/* Held from here, so that none arrives between the mount and the wait
	 * and ends this with the mount left behind; mh_hold reads them. */
	mh_stop_set(&stop);
	sigprocmask(SIG_BLOCK, &stop, NULL);
	rc = mh_open(argv[2], (uid_t)uid);
	mh_close();
	return rc;
}
#endif
