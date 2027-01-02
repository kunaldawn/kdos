/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-stubld — what answers a program built for glibc
 * ---------------------------------
 *
 * Installed as /usr/lib/ld-linux-x86-64.so.2, which /lib64 reaches: the
 * loader a 64-bit glibc program names in its PT_INTERP. The kernel maps the
 * program, maps this file as its loader and starts THIS FILE. It says on
 * standard error that the program cannot run here and exits 127, the status
 * a shell gives a command it cannot run. Without it execve fails with ENOENT,
 * which a shell prints as a missing file.
 *
 * NOTHING OF THE PROGRAM IS RUN OR READ. The only thing used is the path the
 * kernel was asked to start, which whoever made the file chose, and which may
 * belong to somebody else: it is printed escaped (put_path), so no byte of it
 * reaches a terminal as a control sequence.
 *
 * FREESTANDING. A C library's start code reads AT_PHDR for its own headers
 * and TLS, and here AT_PHDR describes the other program.
 *
 * ET_EXEC AT A FIXED ADDRESS, WITH NO PT_DYNAMIC. Nothing relocates a loader,
 * so the linker must leave nothing to relocate. And musl's loader refuses a
 * file with no PT_DYNAMIC: a shared object built for glibc names this file in
 * its DT_NEEDED, and a dlopen() of one has to keep failing with an error
 * instead of loading against the wrong C library.
 *
 * selftest.sh defines KDOS_STUBLD_TEST, gives its own stub_write() and calls
 * stub_report() on stacks it lays out itself.
 */

typedef unsigned long ul;

#define AT_NULL_   0
#define AT_ENTRY_  9
#define AT_EXECFN_ 31

/* PATH_MAX: the kernel starts no longer path. */
#define PATH_LIMIT 4096

struct out {
	unsigned n;
	char b[1024];
};

#ifndef KDOS_STUBLD_TEST
static long sys3(long nr, long a, long b, long c)
{
	long r;

	__asm__ volatile("syscall" : "=a"(r)
			 : "a"(nr), "D"(a), "S"(b), "d"(c)
			 : "rcx", "r11", "memory");
	return r;
}

static long stub_write(const char *b, ul n)
{
	return sys3(1, 2, (long)b, (long)n);
}
#endif

static void flush(struct out *o)
{
	unsigned at = 0;

	while (at < o->n) {
		long r = stub_write(o->b + at, o->n - at);

		if (r == -4)	/* EINTR */
			continue;
		if (r <= 0)
			break;
		at += (unsigned)r;
	}
	o->n = 0;
}

static void put(struct out *o, char c)
{
	if (o->n == sizeof(o->b))
		flush(o);
	o->b[o->n++] = c;
}

static void puts_(struct out *o, const char *s)
{
	while (*s)
		put(o, *s++);
}

/*
 * The length of the UTF-8 character at s, or 0 when its first byte has to be
 * escaped: not well formed, or a character that moves, hides or reorders text
 * (C1 controls, which a terminal obeys as it does ESC, and the format
 * characters, the bidirectional overrides among them).
 *
 * Each byte is read only after the one before it was seen not to be the
 * string's NUL, and `left` bounds them all.
 */
static unsigned utf8_shown(const unsigned char *s, unsigned left)
{
	static const unsigned min[5] = { 0, 0, 0x80, 0x800, 0x10000 };
	unsigned n, cp;

	if (s[0] >= 0xc2 && s[0] <= 0xdf) {
		n = 2;
		cp = s[0] & 0x1f;
	} else if (s[0] >= 0xe0 && s[0] <= 0xef) {
		n = 3;
		cp = s[0] & 0x0f;
	} else if (s[0] >= 0xf0 && s[0] <= 0xf4) {
		n = 4;
		cp = s[0] & 0x07;
	} else {
		return 0;
	}
	if (n > left)
		return 0;
	for (unsigned i = 1; i < n; i++) {
		if ((s[i] & 0xc0) != 0x80)
			return 0;
		cp = cp << 6 | (s[i] & 0x3f);
	}
	if (cp < min[n] || cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff))
		return 0;
	if (cp < 0xa0 || cp == 0xad || cp == 0x61c || cp == 0x180e ||
	    (cp >= 0x200b && cp <= 0x200f) || (cp >= 0x2028 && cp <= 0x202e) ||
	    (cp >= 0x2060 && cp <= 0x206f) || cp == 0xfeff ||
	    (cp >= 0xfff0 && cp <= 0xffff) || (cp >= 0xe0000 && cp <= 0xe0fff))
		return 0;
	return n;
}

static void put_path(struct out *o, const char *path)
{
	static const char hex[] = "0123456789abcdef";
	const unsigned char *s = (const unsigned char *)path;
	unsigned i = 0;

	while (i < PATH_LIMIT && s[i]) {
		unsigned n = 1;

		if (s[i] == '\\') {
			put(o, '\\');
		} else if (s[i] < 0x20 || s[i] >= 0x7f) {
			n = utf8_shown(s + i, PATH_LIMIT - i);
			if (!n) {
				put(o, '\\');
				put(o, 'x');
				put(o, hex[s[i] >> 4]);
				put(o, hex[s[i] & 15]);
				i++;
				continue;
			}
		}
		while (n--)
			put(o, (char)s[i++]);
	}
	if (i == PATH_LIMIT)
		puts_(o, "...");
}

/*
 * `sp` is the stack as the kernel leaves it for a new program: argc, that
 * many pointers and a NULL, the environment's and a NULL, then the auxiliary
 * vector up to AT_NULL. `entry` is this file's own entry point: the program's
 * (AT_ENTRY) is the same one only when somebody ran this file itself.
 */
static void stub_report(const ul *sp, ul entry)
{
	struct out o;
	const char *path = 0;
	int direct = 0;

	o.n = 0;
	sp += 1 + sp[0] + 1;
	while (*sp)
		sp++;
	for (sp++; sp[0] != AT_NULL_; sp += 2) {
		if (sp[0] == AT_EXECFN_)
			path = (const char *)sp[1];
		else if (sp[0] == AT_ENTRY_)
			direct = sp[1] == entry;
	}

	if (direct) {
		puts_(&o, "This file is not a loader. It is here to say why a "
			  "program built for glibc\ncannot start on KDOS.\n");
	} else {
		if (path)
			put_path(&o, path);
		else
			puts_(&o, "this program");
		puts_(&o, ": cannot run on KDOS itself\n"
			  "It needs glibc, the C library of most other Linux "
			  "systems, and KDOS has musl.\n"
			  "It can run in a box, which holds another system: "
			  "make one in the Boxes\n"
			  "application, or see `kdos-box help`.\n");
	}
	flush(&o);
}

#ifndef KDOS_STUBLD_TEST
extern char _start[];

__attribute__((used, noreturn)) void stub_main(const ul *sp)
{
	stub_report(sp, (ul)_start);
	for (;;)
		sys3(231, 127, 0, 0);	/* exit_group */
}

__asm__(".pushsection .text\n"
	".globl _start\n"
	".hidden _start\n"
	".type _start, @function\n"
	"_start:\n"
	"	xor %ebp, %ebp\n"
	"	mov %rsp, %rdi\n"
	"	and $-16, %rsp\n"
	"	call stub_main\n"
	"	hlt\n"
	".size _start, .-_start\n"
	".popsection\n");
#endif
