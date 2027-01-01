/*
 * lose — LD_PRELOAD for NetworkManager: for LOSE_MS after the first netlink
 * message, every RTM_NEWLINK is delivered without its carrier flags.
 *
 * That is what a lost carrier event leaves in NetworkManager's link cache:
 * the kernel has the cable and the cache does not. The kernel's own state is
 * untouched, so anything that asks it again afterwards is told the truth.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <linux/if.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <time.h>

static long now_ms(void)
{
	struct timespec t;

	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

ssize_t recvmsg(int fd, struct msghdr *m, int flags)
{
	static ssize_t (*real)(int, struct msghdr *, int);
	static long start;
	int domain = 0, proto = -1;
	socklen_t l = sizeof(int);
	struct nlmsghdr *h;
	unsigned int len;
	ssize_t n;

	if (!real)
		real = (ssize_t (*)(int, struct msghdr *, int))
			dlsym(RTLD_NEXT, "recvmsg");
	n = real(fd, m, flags);
	if (n <= 0 || (flags & MSG_PEEK) ||
	    getsockopt(fd, SOL_SOCKET, SO_DOMAIN, &domain, &l) ||
	    domain != AF_NETLINK ||
	    getsockopt(fd, SOL_SOCKET, SO_PROTOCOL, &proto, &l) ||
	    proto != NETLINK_ROUTE)
		return n;
	if (!start)
		start = now_ms();
	if (now_ms() - start > atol(getenv("LOSE_MS")))
		return n;
	len = (unsigned int)n;
	for (h = m->msg_iov[0].iov_base; NLMSG_OK(h, len); h = NLMSG_NEXT(h, len))
		if (h->nlmsg_type == RTM_NEWLINK)
			((struct ifinfomsg *)NLMSG_DATA(h))->ifi_flags &=
				~(unsigned int)(IFF_LOWER_UP | IFF_RUNNING);
	return n;
}
