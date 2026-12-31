/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kinstall-core — the GPT, and the free space an install beside takes
 *
 * THE BESIDE PLAN NEVER WRITES A NEW TABLE. It reads the one the disk has,
 * picks the largest run of sectors no entry covers, and appends its own
 * partitions there through `sfdisk --append` at sectors and entry numbers
 * worked out here. Everything it depends on is read again just before the
 * write, and the whole entry array is read back after it: a table that is
 * not the one the person was shown is refused, and a table in which any
 * other entry changed by a byte fails the install before a filesystem is
 * made.
 *
 * Offsets and sizes are in sysfs's 512-byte units, as Part's are, whatever
 * the disk's logical sector is; only the table itself counts in sectors.
 * ---------------------------------
 */

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#include "kinstall-core.h"

/* Every KDOS partition starts and ends on this boundary, in 512-byte units:
 * 1 MiB, what every partitioning tool aligns to. */
#define GRAIN 2048ULL

static unsigned long long le(const unsigned char *p, int n)
{
	unsigned long long v = 0;

	while (n--)
		v = v << 8 | p[n];
	return v;
}

/* The CRC-32 of the GPT header and entry array (UEFI's, zlib's). */
static uint32_t crc32_of(const unsigned char *p, size_t n)
{
	uint32_t c = 0xffffffffu;

	while (n--) {
		c ^= *p++;
		for (int k = 0; k < 8; k++)
			c = c >> 1 ^ (c & 1 ? 0xedb88320u : 0);
	}
	return ~c;
}

void ki_gpt_free(KiGpt *g)
{
	free(g->ent);
	memset(g, 0, sizeof(*g));
}

/* Whether the copy of the table at sector `lba` is whole: its header, and the
 * entry array it names holding what the primary's does. */
static int backup_ok(int fd, int ss, unsigned long long lba, const KiGpt *g)
{
	size_t len = (size_t)g->nent * g->esz;
	unsigned char h[512], z[512], *e;
	unsigned hsz;
	int ok;

	if (pread(fd, h, sizeof(h), (off_t)(lba * (unsigned)ss)) !=
		    (ssize_t)sizeof(h) || memcmp(h, "EFI PART", 8))
		return 0;
	hsz = (unsigned)le(h + 12, 4);
	if (hsz < 92 || hsz > sizeof(h) || le(h + 80, 4) != g->nent ||
	    le(h + 84, 4) != g->esz)
		return 0;
	memcpy(z, h, hsz);
	memset(z + 16, 0, 4);
	if (crc32_of(z, hsz) != (uint32_t)le(h + 16, 4))
		return 0;
	e = kb_calloc(1, len);
	ok = pread(fd, e, len, (off_t)(le(h + 72, 8) * (unsigned)ss)) ==
		     (ssize_t)len && !memcmp(e, g->ent, len);
	free(e);
	return ok;
}

int ki_gpt_read(const char *path, int ss, KiGpt *g)
{
	unsigned char mbr[512], h[512];
	size_t len;
	int fd, rc = KI_GPT_NONE;

	memset(g, 0, sizeof(*g));
	if (ss < 512)
		ss = 512;
	g->unit = (unsigned long long)ss / 512;
	fd = open(path, O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return KI_GPT_UNREAD;
	if (pread(fd, mbr, sizeof(mbr), 0) != (ssize_t)sizeof(mbr) ||
	    pread(fd, h, sizeof(h), ss) != (ssize_t)sizeof(h) ||
	    memcmp(h, "EFI PART", 8))
		goto out;
	rc = KI_GPT_DAMAGED;
	{
		unsigned hsz = (unsigned)le(h + 12, 4);
		uint32_t want = (uint32_t)le(h + 16, 4);
		unsigned char z[512];

		if (hsz < 92 || hsz > sizeof(h))
			goto out;
		memcpy(z, h, hsz);
		memset(z + 16, 0, 4);
		if (crc32_of(z, hsz) != want)
			goto out;
	}
	g->first = le(h + 40, 8) * g->unit;
	g->last = (le(h + 48, 8) + 1) * g->unit;
	memcpy(g->guid, h + 56, 16);
	g->nent = (unsigned)le(h + 80, 4);
	g->esz = (unsigned)le(h + 84, 4);
	if (g->esz < 128 || g->esz > 4096 || !g->nent || g->nent > 1024 ||
	    g->first >= g->last)
		goto out;
	len = (size_t)g->nent * g->esz;
	g->ent = kb_calloc(1, len);
	if (pread(fd, g->ent, len, (off_t)(le(h + 72, 8) * (unsigned)ss)) !=
		    (ssize_t)len ||
	    crc32_of(g->ent, len) != (uint32_t)le(h + 88, 4)) {
		free(g->ent);
		g->ent = NULL;
		goto out;
	}
	/* A protective MBR holds one 0xEE record and nothing else. A second
	 * record is a hybrid table, which another system starts from and which
	 * no longer agrees with the GPT once an entry is added. */
	if (mbr[510] == 0x55 && mbr[511] == 0xaa)
		for (int e = 0; e < 4; e++) {
			unsigned char t = mbr[446 + 16 * e + 4];

			if (t && t != 0xee)
				g->hybrid = 1;
		}
	g->torn = !backup_ok(fd, ss, le(h + 32, 8), g);
	rc = KI_GPT_OK;
out:
	close(fd);
	return rc;
}

const unsigned char *ki_gpt_entry(const KiGpt *g, unsigned i,
				  unsigned long long *start,
				  unsigned long long *sectors)
{
	static const unsigned char zero[16];
	const unsigned char *e;
	unsigned long long a, b;

	if (!g->ent || i >= g->nent)
		return NULL;
	e = g->ent + (size_t)i * g->esz;
	if (!memcmp(e, zero, 16))
		return NULL;
	a = le(e + 32, 8);
	b = le(e + 40, 8);
	*start = a * g->unit;
	*sectors = b >= a ? (b - a + 1) * g->unit : 0;
	return e;
}

typedef struct {
	unsigned long long start, end;
} Span;

static int span_cmp(const void *a, const void *b)
{
	const Span *x = a, *y = b;

	return x->start < y->start ? -1 : x->start > y->start;
}

/* Two entries that claim one sector, or one that ends before it starts. */
static int overlaps(const KiGpt *g)
{
	unsigned long long a, n, b, m;

	for (unsigned i = 0; i < g->nent; i++) {
		if (!ki_gpt_entry(g, i, &a, &n))
			continue;
		if (!n)
			return 1;
		for (unsigned k = 0; k < i; k++)
			if (ki_gpt_entry(g, k, &b, &m) && a < b + m && b < a + n)
				return 1;
	}
	return 0;
}

/*
 * WHAT IS TAKEN IS WHAT EITHER LIST SAYS. The kernel's list and the table's
 * disagree when a tool wrote the table under a mounted partition and the
 * kernel did not read it again, and a sector one of them gives to a
 * partition is not free. As another user the device cannot be opened, so the
 * kernel's list is the whole of it and the usable range is assumed; the
 * install, as root, reads the table and refuses where that changed the
 * answer.
 */
void ki_disk_gap(Disk *d)
{
	KiGpt g;
	Span *s;
	size_t n = 0;
	int rc, nfree = 0;
	unsigned long long at, last;

	d->gap_start = d->gap_sectors = 0;
	memset(d->gap_num, 0, sizeof(d->gap_num));
	d->gap_why[0] = 0;
	if (strcmp(d->table, "gpt")) {
		kb_strlcpy(d->gap_why, !strcmp(d->table, "dos")
			   ? "has an MBR partition table, and KDOS is added "
			     "beside another system only on a GPT disk"
			   : "has no partition table to add KDOS to",
			   sizeof(d->gap_why));
		return;
	}
	if (d->iso_image) {
		kb_strlcpy(d->gap_why, "holds a written ISO image, not a "
			   "partitioned system", sizeof(d->gap_why));
		return;
	}
	rc = ki_gpt_read(d->path, d->sector_size, &g);
	if (rc == KI_GPT_DAMAGED || rc == KI_GPT_NONE) {
		kb_strlcpy(d->gap_why, "has a damaged partition table; repair "
			   "it before anything is added to it",
			   sizeof(d->gap_why));
		ki_gpt_free(&g);
		return;
	}
	if (rc == KI_GPT_OK && g.hybrid) {
		kb_strlcpy(d->gap_why, "has a hybrid MBR beside its GPT, which "
			   "adding a partition would break",
			   sizeof(d->gap_why));
		ki_gpt_free(&g);
		return;
	}
	/* sfdisk would write the second copy anew from the first, and which of
	 * the two is right is not this program's to say. */
	if (rc == KI_GPT_OK && (g.torn || overlaps(&g))) {
		kb_strlcpy(d->gap_why, g.torn
			   ? "has a damaged backup partition table; repair it "
			     "before anything is added"
			   : "has partitions that overlap; repair its table "
			     "before anything is added", sizeof(d->gap_why));
		ki_gpt_free(&g);
		return;
	}
	if (rc != KI_GPT_OK && d->nparts >= MAX_PARTS) {
		kb_strlcpy(d->gap_why, "has more partitions than can be read "
			   "without root", sizeof(d->gap_why));
		ki_gpt_free(&g);
		return;
	}
	last = d->sectors > 2 * GRAIN ? d->sectors - GRAIN : 0;
	at = GRAIN;
	if (rc == KI_GPT_OK) {
		at = g.first;
		/* The backup table is written in the last 33 sectors of the
		 * disk as it is now, whatever size the header was made for. */
		if (g.last < last)
			last = g.last;
	}

	s = kb_calloc((size_t)d->nparts + g.nent + 1, sizeof(*s));
	for (int i = 0; i < d->nparts; i++)
		s[n++] = (Span){ d->part[i].start,
				 d->part[i].start + d->part[i].sectors };
	for (unsigned i = 0; i < g.nent; i++) {
		unsigned long long st, len;

		if (ki_gpt_entry(&g, i, &st, &len))
			s[n++] = (Span){ st, st + len };
	}
	qsort(s, n, sizeof(*s), span_cmp);
	s[n++] = (Span){ last, last };
	for (size_t i = 0; i < n; i++) {
		unsigned long long a = (at + GRAIN - 1) / GRAIN * GRAIN;
		unsigned long long b = s[i].start < last ? s[i].start : last;

		b = b / GRAIN * GRAIN;
		if (b > a && b - a > d->gap_sectors) {
			d->gap_start = a;
			d->gap_sectors = b - a;
		}
		if (s[i].end > at)
			at = s[i].end;
	}
	free(s);

	for (unsigned i = 0; i < (rc == KI_GPT_OK ? g.nent : 128) &&
			     nfree < KI_GAP_PARTS; i++) {
		unsigned long long st, len;
		int used = ki_gpt_entry(&g, i, &st, &len) != NULL;

		for (int k = 0; k < d->nparts; k++)
			used |= d->part[k].num == (int)i + 1;
		if (!used)
			d->gap_num[nfree++] = (int)i + 1;
	}
	ki_gpt_free(&g);
	if (nfree < KI_GAP_PARTS) {
		d->gap_start = d->gap_sectors = 0;
		kb_strlcpy(d->gap_why, "has no free entries left in its "
			   "partition table", sizeof(d->gap_why));
		return;
	}
	if (!d->gap_sectors)
		kb_strlcpy(d->gap_why, "has no unallocated space",
			   sizeof(d->gap_why));
}

int ki_disk_windows(const Disk *d)
{
	int w = 0;

	for (int i = 0; i < d->nparts; i++) {
		if (!strcmp(d->part[i].fstype, "BitLocker"))
			return 2;
		if (!strcmp(d->part[i].fstype, "ntfs"))
			w = 1;
	}
	return w;
}

/* ── the partitions the plan adds ──────────────────────────────────────── */

int ki_beside_parts(const Disk *d, KiNewPart p[KI_GAP_PARTS])
{
	unsigned long long at = d->gap_start;
	unsigned long long end = d->gap_start + d->gap_sectors;
	int n = 0;

	if (!d->gap_sectors)
		return 0;
	p[n++] = (KiNewPart){ d->gap_num[0], at, KI_ESP_MB * GRAIN,
			      "C12A7328-F81F-11D2-BA4B-00A0C93EC93B",
			      "KDOS EFI" };
	at += KI_ESP_MB * GRAIN;
	if (ki_wipe_part_swap()) {
		p[n] = (KiNewPart){ d->gap_num[1], at,
				    (unsigned long long)cfg.swap_mb * GRAIN,
				    "0657FD6D-A4AB-43C4-84E5-0933C84B4F4F",
				    "KDOS swap" };
		at += p[n++].sectors;
	}
	if (at >= end)
		return 0;
	p[n] = (KiNewPart){ d->gap_num[n], at, end - at,
			    cfg.lvm ? "E6D6D379-F507-44C2-A23C-238F2A3DF928"
				    : "0FC63DAF-8483-4772-8E79-3D69D8477DE4",
			    "KDOS" };
	return n + 1;
}

void ki_beside_script(const KiNewPart *p, int n, int ss, char *out, size_t cap)
{
	unsigned long long unit = ss > 512 ? (unsigned long long)ss / 512 : 1;
	size_t l = 0;

	out[0] = 0;
	for (int i = 0; i < n; i++) {
		int w = snprintf(out + l, cap - l,
				 "%d : start=%llu, size=%llu, type=%s, "
				 "name=\"%s\"\n", p[i].num, p[i].start / unit,
				 p[i].sectors / unit, p[i].type, p[i].name);

		if (w < 0 || (size_t)w >= cap - l) {
			out[0] = 0;
			return;
		}
		l += (size_t)w;
	}
}

/* A type GUID's text against an entry's sixteen bytes, whose first three
 * fields are little-endian. */
static int type_is(const unsigned char *e, const char *text)
{
	static const int order[16] = { 3, 2, 1, 0, 5, 4, 7, 6,
				       8, 9, 10, 11, 12, 13, 14, 15 };
	char hex[33];
	int n = 0;

	for (const char *c = text; *c && n < 32; c++)
		if (*c != '-')
			hex[n++] = *c;
	hex[n] = 0;
	for (int i = 0; i < 16; i++) {
		char b[3];

		snprintf(b, sizeof(b), "%02X", e[order[i]]);
		if (strncasecmp(b, hex + 2 * i, 2))
			return 0;
	}
	return 1;
}

int ki_beside_present(const KiGpt *g, const KiNewPart *p, int n)
{
	for (int i = 0; i < n; i++) {
		unsigned long long st, len;
		const unsigned char *e =
			ki_gpt_entry(g, (unsigned)p[i].num - 1, &st, &len);

		if (!e || st != p[i].start || len != p[i].sectors ||
		    !type_is(e, p[i].type))
			return 0;
	}
	return n > 0;
}

int ki_beside_kept(const KiGpt *was, const KiGpt *now, const KiNewPart *p,
		   int n)
{
	if (was->nent != now->nent || was->esz != now->esz ||
	    memcmp(was->guid, now->guid, 16))
		return 0;
	for (unsigned i = 0; i < was->nent; i++) {
		int ours = 0;

		for (int k = 0; k < n; k++)
			ours |= p[k].num == (int)i + 1;
		if (!ours && memcmp(was->ent + (size_t)i * was->esz,
				    now->ent + (size_t)i * now->esz, was->esz))
			return 0;
	}
	return 1;
}
