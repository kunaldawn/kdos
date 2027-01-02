/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   libkbase — allocation
 * ---------------------------------
 */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "kbase.h"

static kb_oom_fn oom_hook;
static const char *prog = "kdos";

void kb_set_oom_handler(kb_oom_fn fn)
{
	oom_hook = fn;
}

void kb_set_progname(const char *name)
{
	if (name)
		prog = name;
}

/* The linker's own symbols for the program's .bss and its end. */
extern char __bss_start[], _end[];

void kb_small_pages(void)
{
	uintptr_t pg = (uintptr_t)sysconf(_SC_PAGESIZE);
	uintptr_t lo = (uintptr_t)__bss_start & ~(pg - 1);
	uintptr_t hi = ((uintptr_t)_end + pg - 1) & ~(pg - 1);

	/* Advice: a kernel without huge pages refuses it, and nothing is lost. */
	(void)madvise((void *)lo, hi - lo, MADV_NOHUGEPAGE);
}

/*
 * The format is GUARDED in both of these. vfprintf with a null format is
 * undefined, and the sanitiser build's interprocedural pass cannot prove one
 * non-null across a whole program compiled in a single line — so without the
 * guard `-Wformat-overflow` refuses to build the self-test at all.
 */
void kb_die(const char *fmt, ...)
{
	va_list ap;
	fprintf(stderr, "%s: ", prog);
	va_start(ap, fmt);
	if (fmt)
		vfprintf(stderr, fmt, ap);
	va_end(ap);
	fputc('\n', stderr);
	exit(1);
}

void kb_warn(const char *fmt, ...)
{
	va_list ap;
	fprintf(stderr, "%s: ", prog);
	va_start(ap, fmt);
	if (fmt)
		vfprintf(stderr, fmt, ap);
	va_end(ap);
	fputc('\n', stderr);
}

void *kb_calloc(size_t n, size_t sz)
{
	void *p = calloc(n, sz);
	if (!p) {
		if (oom_hook)
			oom_hook();
		fprintf(stderr, "%s: out of memory\n", prog);
		_exit(1);
	}
	return p;
}

/*
 * Growth with the same OOM policy as kb_calloc, and therefore the same
 * promise: it never returns NULL, so a grow loop needs no failure branch.
 * The new tail is NOT zeroed — the callers here are buffers that write over
 * it immediately and terminate it themselves, and zeroing a region about to
 * be read into is the whole cost this replaces.
 */
void *kb_realloc(void *p, size_t n)
{
	void *np = realloc(p, n);

	if (!np && n) {
		if (oom_hook)
			oom_hook();
		fprintf(stderr, "%s: out of memory\n", prog);
		_exit(1);
	}
	return np;
}

char *kb_strdup(const char *s)
{
	size_t n = strlen(s) + 1;
	char *p = kb_calloc(1, n);
	memcpy(p, s, n);
	return p;
}
