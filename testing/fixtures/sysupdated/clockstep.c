/*
 * clockstep.so — the wall clock of one process, stepped by hand.
 *
 *   LD_PRELOAD=clockstep.so SU_CLOCKSTEP=FILE program...
 *
 * FILE holds a number of seconds, read on every call; the wall clock the
 * program sees is the real one minus that, as after chrony steps a clock
 * back that started ahead. time(), gettimeofday() and clock_gettime() on
 * CLOCK_REALTIME and CLOCK_REALTIME_COARSE are moved; every other clock
 * passes through untouched, as the kernel moves only the wall clock on a
 * step. A missing or empty FILE is no step.
 *
 * The calls go straight to the system call, so no symbol of the C library
 * is looked up and the same object serves glibc and musl.
 */
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdlib.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

static long step_seconds(void)
{
	const char *f = getenv("SU_CLOCKSTEP");
	char buf[32];
	int fd;
	ssize_t n;

	if (!f || (fd = open(f, O_RDONLY | O_CLOEXEC)) < 0)
		return 0;
	n = read(fd, buf, sizeof(buf) - 1);
	close(fd);
	if (n <= 0)
		return 0;
	buf[n] = 0;
	return strtol(buf, NULL, 10);
}

int clock_gettime(clockid_t id, struct timespec *ts)
{
	long r = syscall(SYS_clock_gettime, id, ts);
	if (r == 0 && (id == CLOCK_REALTIME || id == CLOCK_REALTIME_COARSE))
		ts->tv_sec -= step_seconds();
	return (int)r;
}

time_t time(time_t *out)
{
	struct timespec ts;
	clock_gettime(CLOCK_REALTIME, &ts);
	if (out)
		*out = ts.tv_sec;
	return ts.tv_sec;
}

int gettimeofday(struct timeval *tv, void *tz)
{
	struct timespec ts;
	(void)tz;
	clock_gettime(CLOCK_REALTIME, &ts);
	if (tv) {
		tv->tv_sec = ts.tv_sec;
		tv->tv_usec = ts.tv_nsec / 1000;
	}
	return 0;
}
