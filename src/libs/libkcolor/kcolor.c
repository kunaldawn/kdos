/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   libkcolor — palette table and colour arithmetic
 * ---------------------------------
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "kbase.h"

#include "kcolor.h"

#define SCHEME(id, lbl, tname, p, dm, sec, urg, dp, txt, var, pd, bd)         \
	{ #id, lbl, tname, KCOL_HEX(p), KCOL_HEX(dm), KCOL_HEX(sec),          \
	  KCOL_HEX(urg), KCOL_HEX(dp), KCOL_HEX(txt), KCOL_HEX(var),          \
	  KCOL_HEX(pd), KCOL_HEX(bd) },

const KcolScheme kcol_schemes[] = { KCOL_SCHEMES(SCHEME) };

#undef SCHEME

const int kcol_nscheme = (int)(sizeof(kcol_schemes) / sizeof(kcol_schemes[0]));

const KcolScheme *kcol_find(const char *name)
{
	for (int i = 0; i < kcol_nscheme; i++)
		if (!strcmp(kcol_schemes[i].name, name))
			return &kcol_schemes[i];
	return NULL;
}

uint32_t kcol_over(uint32_t fg, uint32_t bg, uint8_t alpha)
{
	uint32_t out = 0;

	for (int sh = 16; sh >= 0; sh -= 8) {
		uint32_t f = (fg >> sh) & 0xff, b = (bg >> sh) & 0xff;

		out |= ((f * alpha + b * (255 - alpha)) / 255) << sh;
	}
	return out;
}

const KcolScheme *kcol_default(void)
{
	return &kcol_schemes[KCOL_DEFAULT_INDEX];
}

/*
 * The ANSI eight, twice, projected onto the scheme — the same mapping
 * ktui_theme.c makes onto its own slots, in the order Limine reads:
 *
 *   black red green yellow blue magenta cyan white
 *
 * This palette has no magenta and no true blue, so those two take the accent
 * and the text colour rather than a literal: the boot menu draws with the
 * first four and the last, and a colour invented for the two it never uses
 * would be the one value here that follows no scheme.
 *
 * THE PLATE AND THE `backdrop` KEY ARE BONE'S UNDER EVERY ACCENT. There is
 * one kdos-backdrop.png, drawn on bone's `deep` (genbackdrop.py's FLOOR), and
 * Limine cannot retint a wallpaper, so a plate in the accent's own `deep`
 * shows as a coloured box from one margin to the other on the achromatic
 * floor. The accent keeps the text, the palettes and the help colours. A
 * light-ground scheme cannot keep even those — its `text` is dark ink and
 * vanishes on the dark floor — so it draws the whole menu in bone.
 */
int kcol_limine_conf(const KcolScheme *sc, char *buf, size_t cap)
{
	char primary[7], secondary[7], urgent[7], deep[7], text[7];
	char dim[7], pdark[7], backdrop[7], plate[7];
	const KcolScheme *floor = kcol_find("bone");

	if (!sc)
		sc = kcol_default();
	if (!floor)
		floor = kcol_default();
	if (kcol_luma(sc->deep) >= 0.5)
		sc = floor;

	kcol_format(floor->deep, plate);
	kcol_format(sc->primary, primary);
	kcol_format(sc->secondary, secondary);
	kcol_format(sc->urgent, urgent);
	kcol_format(sc->deep, deep);
	kcol_format(sc->text, text);
	kcol_format(sc->dim, dim);
	kcol_format(sc->pdark, pdark);
	kcol_format(floor->backdrop, backdrop);

	return snprintf(buf, cap,
		/*
		 * AN EMPTY BRANDING STRING, AND EMPTY IS NOT THE SAME AS
		 * ABSENT.
		 *
		 * The artwork carries the branding: the plate sits below a
		 * header band carrying the wordmark and the penguin, so the
		 * key would put "KDOS" on the screen a second time, in a
		 * font, under a picture of it. But LEAVING THE KEY OUT does
		 * not remove it — Limine falls back to its own default and
		 * prints "Limine <version> (x86-64, UEFI)" in its own cyan.
		 * Photographed. The key has to be present and empty.
		 *
		 * The four-line help block goes for its own reason: it names
		 * five keys, three of which do nothing a person booting this
		 * medium wants, and it pushed the entry list into the
		 * artwork. The entries say what they are.
		 */
		"interface_branding:\n"
		"interface_help_hidden: yes\n"
		/*
		 * AND THE HELP COLOUR IS STILL SET THOUGH THE HELP IS HIDDEN.
		 * `interface_help_hidden` removes the key list at the top; the
		 * COUNTDOWN — "Booting automatically in N…" — keeps drawing in
		 * the help colour, so leaving the key out does not mean the
		 * line is gone, it means the line is Limine's default GREEN on
		 * a menu wearing some other accent. Photographed.
		 */
		"interface_help_colour: %s\n"
		"interface_help_colour_bright: %s\n"
		"backdrop: %s\n"
		/*
		 * `00` — OPAQUE, AND THAT IS WHAT KEEPS THE ARTWORK CLEAN.
		 *
		 * The leading byte is transparency. Transparent, there is no
		 * plate and the wordmark may be any size — but Limine prints
		 * `linux: Loading kernel …` at the terminal's own origin the
		 * moment an entry is picked, and with nothing to draw it on
		 * those lines land across the artwork. Photographed. Opaque,
		 * the plate covers the whole terminal and the loading text
		 * can only ever appear inside it.
		 *
		 * THE PRICE IS THAT THE ARTWORK MUST FIT `term_margin`, which
		 * the sixteen-row floor below caps at 100 pixels. There is no
		 * placement that avoids both: the text's position is in
		 * PIXELS from the margin and the artwork's is a FRACTION of a
		 * stretched wallpaper, so a banner that clears the text at one
		 * resolution runs under it at another.
		 *
		 * Limine's own default over a wallpaper is `80`, which is
		 * half-transparent and an unreadable menu; `00` is what pins
		 * the plate opaque.
		 */
		"term_background: 00%s\n"
		"term_foreground: %s\n"
		"term_palette: %s;%s;%s;%s;%s;%s;%s;%s\n"
		"term_palette_bright: %s;%s;%s;%s;%s;ffffff;%s;ffffff\n"
		/*
		 * THE MARGIN IS A HEADER, AND 100 IS THE LARGEST ONE THAT IS
		 * SAFE.
		 *
		 * Limine has no logo key, no per-side margin and no way to
		 * move the menu down the screen, so a uniform margin wide
		 * enough to hold the wordmark above the plate is the whole of
		 * what it can be told.
		 *
		 * BUT A MARGIN THAT LEAVES THE TERMINAL UNDER SIXTEEN ROWS
		 * MAKES LIMINE ABANDON THE GRAPHICAL TERMINAL ALTOGETHER —
		 * measured, by booting one ESP per value: at 1280x800 with
		 * these keys, 144 keeps sixteen rows and themes correctly and
		 * 152 leaves fifteen and comes up in Limine's own font, its
		 * own palette, its own branding and NO WALLPAPER. It is not a
		 * degraded theme, it is no theme, so the value has to be safe
		 * on the smallest screen anybody boots rather than tuned for
		 * this one.
		 *
		 * A row is `term_font_size` times `term_font_scale` — 16 by 2
		 * — so the ceiling is (height - 512) / 2: 144 at 800 lines,
		 * 104 at 720, 44 at 600. 100 clears 720 and everything above
		 * it; going higher trades the whole theme on a small panel for
		 * a larger logo on a big one.
		 *
		 * The gradient softens the plate's edge over the last few
		 * pixels of the margin, so the backdrop does not stop dead at
		 * it. It is small because the artwork sits at the TOP of the
		 * margin and a wide gradient would reach up and dim it.
		 */
		"term_margin: 100\n"
		"term_margin_gradient: 8\n"
		/* `stretched`, NEVER `centered`. A centred backdrop is drawn at
		 * its own size in the middle of the screen — which is where the
		 * menu is — so its shapes land behind the entry text. Stretched,
		 * the artwork is the whole screen and the opaque plate above
		 * sits on it. Inert where no wallpaper is set. */
		"wallpaper_style: stretched\n"
		/* `1x2` AND NOT `2x2`. Doubling both axes of an 8x16 face gives
		 * a 16x32 cell, and at that size four entries and a branding
		 * line fill a 1080-row screen: the list stops reading as a
		 * list. Doubling only the height keeps the row pitch legible on
		 * a dense panel and leaves the menu width to say what an entry
		 * is. */
		"term_font_scale: 1x2\n",
		pdark, primary, backdrop, plate, text,
		deep, urgent, primary, secondary, pdark, text, primary, text,
		dim, urgent, primary, secondary, pdark, primary);
}

/* The hues a scheme does not name and only a terminal draws, as they stand on
 * a dark ground; green and yellow are KCOL_GREEN and KCOL_AMBER. Every use
 * goes through hue_legible(), which is what makes them read on a light one. */
#define HUE_BLUE	0x2f8fffu
#define HUE_MAGENTA	0xc77dffu
#define HUE_CYAN	0x25d0c0u

/*
 * THE BRIGHT HALF MOVES TOWARDS THE GROUND'S OPPOSITE, not always towards
 * white. On `paper` the console's ground IS white, so a bright ramp mixed
 * with white is eight slots of invisible text; the emphasis has to travel the
 * way the contrast does.
 */
static uint32_t vt_bright(const KcolScheme *sc, uint32_t c, int pct)
{
	return kcol_mix(c, kcol_luma(sc->deep) < 0.5 ? 0xffffffu : 0x000000u,
			pct);
}

static uint32_t hue_legible(const KcolScheme *sc, uint32_t anchor);

/* A third of the way. Enough that bold is visibly bold against its own slot,
 * little enough that the accent is still the accent — a ramp far enough to
 * read as a second colour makes `\e[1;32m` a hue the scheme never chose. */
#define VT_LIGHT	33

/* Slot 8 is kcol_muted, as kcol_ansi's bright black, never `dim`: htop's
 * figures, ls's and vim's de-emphasised text land there, and `dim` is a fill
 * that reads at about 1.7:1 on the ground. */

/* Slot 15 is the console's "brightest thing on screen" and is asked for by
 * name — a ramp step from `text` lands it on `text` and the emphasis is
 * lost. */
#define VT_LIGHT15	65

int kcol_vtrgb(const KcolScheme *sc, char *buf, size_t cap)
{
	if (!sc)
		sc = kcol_default();

	const uint32_t blue = hue_legible(sc, HUE_BLUE);
	const uint32_t magenta = hue_legible(sc, HUE_MAGENTA);
	const uint32_t cyan = hue_legible(sc, HUE_CYAN);
	const uint32_t slot[16] = {
		sc->deep, sc->urgent, sc->primary, sc->secondary,
		blue, magenta, cyan, sc->text,
		kcol_muted(sc),
		vt_bright(sc, sc->urgent, VT_LIGHT),
		vt_bright(sc, sc->primary, VT_LIGHT),
		vt_bright(sc, sc->secondary, VT_LIGHT),
		vt_bright(sc, blue, VT_LIGHT),
		vt_bright(sc, magenta, VT_LIGHT),
		vt_bright(sc, cyan, VT_LIGHT),
		vt_bright(sc, sc->text, VT_LIGHT15),
	};
	int n = 0;

	for (int ch = 0; ch < 3; ch++) {
		int sh = 16 - ch * 8;

		for (int i = 0; i < 16; i++)
			n += snprintf(buf + (n < (int)cap ? n : (int)cap),
				      n < (int)cap ? cap - (size_t)n : 0,
				      "%s%u", i ? "," : "",
				      (slot[i] >> sh) & 0xffu);
		n += snprintf(buf + (n < (int)cap ? n : (int)cap),
			      n < (int)cap ? cap - (size_t)n : 0, "\n");
	}
	return n;
}

/* ──────────────────────────────────────────────────────────────────────── */

static int hexval(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	return -1;
}

int kcol_parse(const char *s, uint32_t *out)
{
	if (*s == '#')
		s++;
	int d[6], n = 0;
	while (n < 6 && s[n]) {
		int v = hexval(s[n]);
		if (v < 0)
			break;
		d[n] = v;
		n++;
	}
	if (n == 3) {
		/* #39f expands to #3399ff, the same way CSS does. */
		*out = (uint32_t)((d[0] * 17) << 16 | (d[1] * 17) << 8 | (d[2] * 17));
		return 0;
	}
	if (n == 6) {
		*out = (uint32_t)(d[0] << 20 | d[1] << 16 | d[2] << 12 | d[3] << 8 |
				  d[4] << 4 | d[5]);
		return 0;
	}
	return -1;
}

void kcol_format(uint32_t rgb, char *buf)
{
	static const char hex[] = "0123456789abcdef";
	for (int i = 0; i < 6; i++)
		buf[i] = hex[(rgb >> (20 - i * 4)) & 0xf];
	buf[6] = 0;
}

/* ──────────────────────────────────────────────────────────────────────── */

/* python's colorsys, transcribed. The odd-looking `2.0 - maxc - minc` rather
 * than `2.0 - sumc`, and the modulo on a possibly-negative hue, are both
 * exactly what CPython does; matching it is what keeps the regenerated theme
 * byte-identical to the artwork already in git. */

#define ONE_THIRD (1.0 / 3.0)
#define ONE_SIXTH (1.0 / 6.0)
#define TWO_THIRD (2.0 / 3.0)

/* Hue only ever arrives within a turn or two of range, so subtracting is both
 * exact and enough — and it keeps libkcolor off libm, which is what lets the
 * 10_bootstrap consumers link it. */
static double pymod1(double x)
{
	while (x >= 1.0)
		x -= 1.0;
	while (x < 0.0)
		x += 1.0;
	return x;
}

void kcol_to_hls(uint32_t rgb, double *h, double *l, double *s)
{
	double r = (double)((rgb >> 16) & 0xff) / 255.0;
	double g = (double)((rgb >> 8) & 0xff) / 255.0;
	double b = (double)(rgb & 0xff) / 255.0;

	double maxc = r > g ? (r > b ? r : b) : (g > b ? g : b);
	double minc = r < g ? (r < b ? r : b) : (g < b ? g : b);
	double sumc = maxc + minc;
	double rangec = maxc - minc;

	*l = sumc / 2.0;
	if (minc == maxc) {
		*h = 0.0;
		*s = 0.0;
		return;
	}
	*s = (*l <= 0.5) ? rangec / sumc : rangec / (2.0 - maxc - minc);

	double rc = (maxc - r) / rangec;
	double gc = (maxc - g) / rangec;
	double bc = (maxc - b) / rangec;
	double hh;
	if (r == maxc)
		hh = bc - gc;
	else if (g == maxc)
		hh = 2.0 + rc - bc;
	else
		hh = 4.0 + gc - rc;
	*h = pymod1(hh / 6.0);
}

static double hls_v(double m1, double m2, double hue)
{
	hue = pymod1(hue);
	if (hue < ONE_SIXTH)
		return m1 + (m2 - m1) * hue * 6.0;
	if (hue < 0.5)
		return m2;
	if (hue < TWO_THIRD)
		return m1 + (m2 - m1) * (TWO_THIRD - hue) * 6.0;
	return m1;
}

/* python's round(): a half goes to EVEN, not away from zero. A plain +0.5
 * floor shifts one channel in a handful of the vendored icons, which is a
 * diff against artwork that is committed to git. */
static uint8_t chan(double v)
{
	double x = v * 255.0;
	if (x <= 0.0)
		return 0;
	if (x >= 255.0)
		return 255;
	long long i = (long long)x;
	double frac = x - (double)i;
	if (frac > 0.5 || (frac == 0.5 && (i & 1)))
		i++;
	return (uint8_t)(i > 255 ? 255 : i);
}

uint32_t kcol_from_hls(double h, double l, double s)
{
	double r, g, b;
	if (s == 0.0) {
		r = g = b = l;
	} else {
		double m2 = (l <= 0.5) ? l * (1.0 + s) : l + s - (l * s);
		double m1 = 2.0 * l - m2;
		r = hls_v(m1, m2, h + ONE_THIRD);
		g = hls_v(m1, m2, h);
		b = hls_v(m1, m2, h - ONE_THIRD);
	}
	return (uint32_t)chan(r) << 16 | (uint32_t)chan(g) << 8 | chan(b);
}

/* ── the sixteen terminal colours ──────────────────────────────────────── */

static double ansi_wrap1(double x)
{
	while (x >= 1.0)
		x -= 1.0;
	while (x < 0.0)
		x += 1.0;
	return x;
}

/* `anchor`'s relation to `from`, transplanted onto `to`. Identity when
 * from == to, which is what makes phosphor byte-exact. */
static uint32_t ansi_derive(uint32_t anchor, uint32_t from, uint32_t to)
{
	double ah, al, as, fh, fl, fs, th, tl, ts;

	kcol_to_hls(anchor, &ah, &al, &as);
	kcol_to_hls(from, &fh, &fl, &fs);
	kcol_to_hls(to, &th, &tl, &ts);
	double h = ansi_wrap1(th + (ah - fh));
	double l = tl + (al - fl);

	/* A clip here is not a bright colour, it is WHITE: bone's primary
	 * already sits at l=0.92 and phosphor's +0.14 bright offset lands past
	 * 1.0, so a clipped bright-green would be #ffffff — the only pure white
	 * in any palette, out-brightening the bright-white slot beside it. The
	 * offset is rescaled into whatever headroom the destination has. */
	if (l > 1.0)
		l = tl + (1.0 - tl) * (al - fl) / (1.0 - fl);
	if (l < 0.0)
		l = 0.0;
	if (l > 1.0)
		l = 1.0;
	double s = fs > 0.0 ? ts * (as / fs) : as;

	if (s < 0.0)
		s = 0.0;
	if (s > 1.0)
		s = 1.0;
	return kcol_from_hls(h, l, s);
}

/* WCAG AA for normal-size text, which is what a terminal draws. */
#define HUE_FLOOR	450

uint32_t kcol_legible_hue(uint32_t anchor, uint32_t ink, uint32_t bg,
			  uint32_t alt, int floor)
{
	double h, l, s;
	double step = kcol_lum(ink) > kcol_lum(bg) ? 0.005 : -0.005;
	uint32_t c = anchor;

	kcol_to_hls(anchor, &h, &l, &s);
	while (kcol_contrast(c, bg) < floor || kcol_contrast(c, alt) < floor) {
		l += step;
		if (l <= 0.0 || l >= 1.0)
			return ink;
		c = kcol_from_hls(h, l, s);
	}
	return c;
}

/* On both grounds a terminal paints. */
static uint32_t hue_legible(const KcolScheme *sc, uint32_t anchor)
{
	return kcol_legible_hue(anchor, sc->text, sc->deep, sc->variant,
				HUE_FLOOR);
}

/* How much of its lightness a bright colour keeps on a light ground, where
 * emphasis is darker and not lighter. */
#define BRIGHT_ON_LIGHT	0.7

static uint32_t hue_bright(const KcolScheme *sc, uint32_t normal,
			   uint32_t on_dark)
{
	double h, l, s;

	if (kcol_luma(sc->deep) < 0.5)
		return hue_legible(sc, on_dark);
	kcol_to_hls(normal, &h, &l, &s);
	return kcol_from_hls(h, l * BRIGHT_ON_LIGHT, s);
}

/* Below this spread between its channels a colour is read as grey. */
#define CHROMA_MIN	64
/* A twenty-fourth of a turn: closer than this, two hues of a palette are
 * the same colour in a line of text. */
#define HUE_APART	(1.0 / 24.0)

static int hue_near(uint32_t a, uint32_t b)
{
	double ah, bh, l, s, d;

	kcol_to_hls(a, &ah, &l, &s);
	kcol_to_hls(b, &bh, &l, &s);
	d = ansi_wrap1(ah - bh);
	return d < HUE_APART || d > 1.0 - HUE_APART;
}

/* Can a scheme's own slot stand for a terminal colour? A grey cannot, and
 * neither can one that is the palette's blue, magenta or cyan. */
static int slot_is_hue(uint32_t c)
{
	KcolRgb v = kcol_rgb(c);
	int hi = v.r > v.g ? v.r : v.g, lo = v.r < v.g ? v.r : v.g;

	hi = hi > v.b ? hi : v.b;
	lo = lo < v.b ? lo : v.b;
	return hi - lo >= CHROMA_MIN && !hue_near(c, HUE_BLUE) &&
	       !hue_near(c, HUE_MAGENTA) && !hue_near(c, HUE_CYAN);
}

void kcol_ansi(const KcolScheme *sc, KcolAnsi *o)
{
	/* PHOSPHOR IS THE REFERENCE the bright anchors were tuned against, not
	 * the default scheme: moving the default accent must not move them. */
	const KcolScheme *ph = kcol_find("phosphor");
	int light = kcol_luma(sc->deep) >= 0.5;
	int green = slot_is_hue(sc->primary);
	int yellow = slot_is_hue(sc->secondary);

	if (!ph)
		ph = sc;
	o->normal[0] = sc->variant;
	o->normal[1] = sc->urgent;
	o->normal[2] = hue_legible(sc, green ? sc->primary : KCOL_GREEN);
	o->normal[3] = hue_legible(sc, yellow ? sc->secondary : KCOL_AMBER);
	o->normal[4] = hue_legible(sc, HUE_BLUE);
	o->normal[5] = hue_legible(sc, HUE_MAGENTA);
	o->normal[6] = hue_legible(sc, HUE_CYAN);
	o->normal[7] = sc->text;

	/* Bright black is kcol_muted, never `dim`: it is what ls and vim write
	 * de-emphasised TEXT in, and `dim` is a fill that reads at about
	 * 1.7:1. */
	o->bright[0] = kcol_muted(sc);
	o->bright[1] = light ? hue_bright(sc, sc->urgent, 0) :
		ansi_derive(0xff6b6b, ph->urgent, sc->urgent);
	o->bright[2] = light || !green ?
		hue_bright(sc, o->normal[2], 0x8fe39a) :
		ansi_derive(0x7dff5c, ph->primary, sc->primary);
	o->bright[3] = light || !yellow ?
		hue_bright(sc, o->normal[3], 0xffd166) :
		ansi_derive(0xffd166, ph->secondary, sc->secondary);
	o->bright[4] = hue_bright(sc, o->normal[4], 0x6bb6ff);
	o->bright[5] = hue_bright(sc, o->normal[5], 0xe0aaff);
	o->bright[6] = hue_bright(sc, o->normal[6], 0x68f5e6);
	o->bright[7] = light ? hue_bright(sc, sc->text, 0) :
		ansi_derive(0xe8ffee, ph->text, sc->text);
}

uint32_t kcol_mix(uint32_t a, uint32_t b, int pct)
{
	uint32_t out = 0;
	for (int i = 16; i >= 0; i -= 8) {
		unsigned x = (a >> i) & 0xff, y = (b >> i) & 0xff;
		out |= ((x * (100 - (unsigned)pct) + y * (unsigned)pct) / 100) << i;
	}
	return out;
}

uint32_t kcol_muted(const KcolScheme *sc)
{
	int pct = 56;
	uint32_t m = kcol_mix(sc->deep, sc->text, pct);

	while (pct < 100 && kcol_contrast(m, sc->deep) < 450)
		m = kcol_mix(sc->deep, sc->text, ++pct);
	return m;
}

/*
 * sRGB channel -> linear light, x65535, as a TABLE.
 *
 * The transfer function is a 2.4 power and this library does not link libm —
 * the 10_bootstrap rule libktui keeps and libkcolor keeps with it. There are only
 * 256 possible inputs, so the honest answer is to have measured all of them:
 * generated as round(((c/255 + 0.055) / 1.055) ^ 2.4 * 65535), with the linear
 * segment c/12.92 below 0.04045, and checked against CPython to two decimals
 * of the contrast ratios it feeds.
 */
static const uint32_t srgb_lin[256] = {
	    0,    20,    40,    60,    80,    99,   119,   139,
	  159,   179,   199,   219,   241,   264,   288,   313,
	  340,   367,   396,   427,   458,   491,   526,   562,
	  599,   637,   677,   718,   761,   805,   851,   898,
	  947,   997,  1048,  1101,  1156,  1212,  1270,  1330,
	 1391,  1453,  1517,  1583,  1651,  1720,  1790,  1863,
	 1937,  2013,  2090,  2170,  2250,  2333,  2418,  2504,
	 2592,  2681,  2773,  2866,  2961,  3058,  3157,  3258,
	 3360,  3464,  3570,  3678,  3788,  3900,  4014,  4129,
	 4247,  4366,  4488,  4611,  4736,  4864,  4993,  5124,
	 5257,  5392,  5530,  5669,  5810,  5953,  6099,  6246,
	 6395,  6547,  6700,  6856,  7014,  7174,  7335,  7500,
	 7666,  7834,  8004,  8177,  8352,  8528,  8708,  8889,
	 9072,  9258,  9445,  9635,  9828, 10022, 10219, 10417,
	10619, 10822, 11028, 11235, 11446, 11658, 11873, 12090,
	12309, 12530, 12754, 12980, 13209, 13440, 13673, 13909,
	14146, 14387, 14629, 14874, 15122, 15371, 15623, 15878,
	16135, 16394, 16656, 16920, 17187, 17456, 17727, 18001,
	18277, 18556, 18837, 19121, 19407, 19696, 19987, 20281,
	20577, 20876, 21177, 21481, 21787, 22096, 22407, 22721,
	23038, 23357, 23678, 24002, 24329, 24658, 24990, 25325,
	25662, 26001, 26344, 26688, 27036, 27386, 27739, 28094,
	28452, 28813, 29176, 29542, 29911, 30282, 30656, 31033,
	31412, 31794, 32179, 32567, 32957, 33350, 33745, 34143,
	34544, 34948, 35355, 35764, 36176, 36591, 37008, 37429,
	37852, 38278, 38706, 39138, 39572, 40009, 40449, 40891,
	41337, 41785, 42236, 42690, 43147, 43606, 44069, 44534,
	45002, 45473, 45947, 46423, 46903, 47385, 47871, 48359,
	48850, 49344, 49841, 50341, 50844, 51349, 51858, 52369,
	52884, 53401, 53921, 54445, 54971, 55500, 56032, 56567,
	57105, 57646, 58190, 58737, 59287, 59840, 60396, 60955,
	61517, 62082, 62650, 63221, 63795, 64372, 64952, 65535
};

/*
 * WCAG relative luminance, x65535.
 *
 * Integer throughout: the weights are 2126/7152/722 per ten thousand, which is
 * the same 0.2126/0.7152/0.0722 the specification gives and avoids a double on
 * a path the tone solve runs in a loop.
 */
uint32_t kcol_lum(uint32_t rgb)
{
	uint32_t r = srgb_lin[(rgb >> 16) & 0xff];
	uint32_t g = srgb_lin[(rgb >> 8) & 0xff];
	uint32_t b = srgb_lin[rgb & 0xff];

	return (2126u * r + 7152u * g + 722u * b) / 10000u;
}

/*
 * The contrast ratio between two colours, x100 — 4.83:1 comes back as 483.
 *
 * Scaled rather than a double because every consumer compares it against a
 * floor (7.0 for text on a plate, 4.5 for the AA minimum) and a fixed point
 * with two decimals is finer than any of those thresholds is meaningful.
 *
 * 3277 is the specification's 0.05 offset at this scale. It is what stops two
 * near-blacks reporting an enormous ratio: without it the KDOS palette's
 * `deep` against `backdrop` would come out around 4:1 instead of the 1.00:1
 * that is the truth about them.
 */
int kcol_contrast(uint32_t a, uint32_t b)
{
	uint32_t la = kcol_lum(a) + 3277, lb = kcol_lum(b) + 3277;
	uint32_t hi = la > lb ? la : lb, lo = la > lb ? lb : la;

	return (int)((hi * 100u) / lo);
}

void kcol_sem(const KcolScheme *sc, KcolSem *out)
{
	uint32_t d = sc->deep, t = sc->text, urg = sc->urgent;

	out->on_accent = kcol_mixf(0xffffff, t, 0.35);
	out->warning_bg = kcol_mixf(sc->secondary, d, 0.25);
	out->warning_fg = d;
	out->destructive_bg = kcol_mixf(urg, d, 0.2);
	out->destructive_fg = kcol_mixf(0xffffff, urg, 0.15);
	out->headerbar_border = t;
	out->header = kcol_mixf(d, t, 0.07);
	out->side_backdrop = kcol_mixf(d, t, 0.04);
	out->dialog = kcol_mixf(d, t, 0.11);
	out->thumb = kcol_mixf(d, t, 0.13);
	out->border = kcol_mixf(sc->variant, t, 0.22);
	out->border_unfocused = kcol_mixf(sc->variant, t, 0.14);
}

double kcol_luma(uint32_t rgb)
{
	double r = (double)((rgb >> 16) & 0xff);
	double g = (double)((rgb >> 8) & 0xff);
	double b = (double)(rgb & 0xff);
	return (0.299 * r + 0.587 * g + 0.114 * b) / 255.0;
}

/* ──────────────────────────────────────────────────────────────────────── */

int kcol_xterm256(uint32_t rgb)
{
	/* The cube's six levels are not evenly spaced: the first step is 95
	 * and the rest are 40 apart, which is what xterm has always used. A
	 * uniform guess puts dark colours a whole level out. */
	static const int level[6] = { 0, 95, 135, 175, 215, 255 };
	int r = (int)((rgb >> 16) & 0xff);
	int g = (int)((rgb >> 8) & 0xff);
	int b = (int)(rgb & 0xff);
	int best = 16, bestd = 1 << 30;

	for (int i = 16; i < 256; i++) {
		int cr, cg, cb;

		if (i < 232) {
			int n = i - 16;

			cr = level[n / 36];
			cg = level[(n / 6) % 6];
			cb = level[n % 6];
		} else {
			/* The grey ramp: 8 to 238 in steps of ten. */
			cr = cg = cb = 8 + (i - 232) * 10;
		}

		int dr = r - cr, dg = g - cg, db = b - cb;
		/* Weighted the way the eye is: green carries most of the
		 * luminance, so an unweighted distance swaps a grey for a
		 * green of the same magnitude. */
		int d = 2 * dr * dr + 4 * dg * dg + 3 * db * db;

		if (d < bestd) {
			bestd = d;
			best = i;
		}
	}
	return best;
}

int kcol_family(uint32_t rgb)
{
	double h, l, s;
	kcol_to_hls(rgb, &h, &l, &s);
	if (s < 0.08)
		return KCOL_FAM_NEUTRAL;
	double deg = h * 360.0;
	if (deg < 20.0 || deg >= 330.0)
		return KCOL_FAM_URGENT;
	if (deg < 70.0)
		return KCOL_FAM_SECONDARY;
	return KCOL_FAM_ACCENT;
}

/*
 * THE FOUR HUES A SCHEME REMAPS ONTO, cached against the scheme.
 *
 * Every call of kcol_remap picks one of them and each is a full HLS
 * conversion of a colour that does not change between calls — and the caller
 * is a per-pixel loop over an icon. One entry is enough: a remap runs over a
 * whole picture under one scheme, so a second scheme means the picture is
 * finished. The key is the four source colours rather than the pointer,
 * because a caller may hand over a scheme it rebuilds in place.
 */
static uint32_t hue_key[4];
static double hue_of[4];
static int hue_set;

static void hues_sync(const KcolScheme *sc)
{
	const uint32_t k[4] = { sc->variant, sc->urgent, sc->secondary,
				sc->primary };
	double dummy;

	if (hue_set && !memcmp(hue_key, k, sizeof k))
		return;
	for (int i = 0; i < 4; i++) {
		kcol_to_hls(k[i], &hue_of[i], &dummy, &dummy);
		hue_key[i] = k[i];
	}
	hue_set = 1;
}

uint32_t kcol_remap(const KcolScheme *sc, uint32_t rgb)
{
	double h, l, s;
	kcol_to_hls(rgb, &h, &l, &s);

	/* Pure black and pure white are structure, not colour: outlines,
	 * highlights and the whites of an eye. Tinting them is what turns a
	 * recoloured icon set into mush. */
	if (l <= 0.01 || l >= 0.99)
		return rgb;

	double nh, ns = s;
	double deg = h * 360.0;

	hues_sync(sc);

	if (s < 0.08) {
		nh = hue_of[0];			/* variant   */
		ns = s * 1.4 + 0.05;
		if (ns > 0.18)
			ns = 0.18;
	} else if (deg < 20.0 || deg >= 330.0) {
		nh = hue_of[1];			/* urgent    */
	} else if (deg < 70.0) {
		nh = hue_of[2];			/* secondary */
	} else if (deg < 180.0 || (deg >= 200.0 && deg < 340.0)) {
		nh = hue_of[3];			/* primary   */
	} else {
		/* 180..200 is cyan, the one band that lands on the accent at
		 * full saturation and reads as a second accent rather than a
		 * shade of it. */
		nh = hue_of[3];
		ns = s * 0.75;
	}

	return kcol_from_hls(nh, l, ns);
}

uint32_t kcol_mixf(uint32_t a, uint32_t b, double t)
{
	uint32_t out = 0;
	for (int i = 16; i >= 0; i -= 8) {
		double x = (double)((a >> i) & 0xff) / 255.0;
		double y = (double)((b >> i) & 0xff) / 255.0;
		out |= (uint32_t)chan(x + (y - x) * t) << i;
	}
	return out;
}

/* ──────────────────────────────────────────────────────────────────────── */

static int is_hexd(char c)
{
	return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
	       (c >= 'A' && c <= 'F');
}

static int is_wordc(char c)
{
	return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
	       (c >= 'A' && c <= 'Z') || c == '_';
}

char *kcol_retint_text(const char *in, size_t len, const KcolScheme *sc,
		       size_t *outlen)
{
	/* `#39f` comes out as `#3399ff`, so a token can GROW by three. Doubling
	 * is the cheap safe bound. */
	char *out = kb_calloc(1, len * 2 + 2);
	size_t o = 0;

	for (size_t i = 0; i < len; i++) {
		if (in[i] != '#') {
			out[o++] = in[i];
			continue;
		}

		size_t run = 0;
		while (i + 1 + run < len && is_hexd(in[i + 1 + run]))
			run++;

		int take = 0;
		if (run >= 6 && (i + 7 >= len || !is_wordc(in[i + 7])))
			take = 6;
		else if (run >= 3 && (i + 4 >= len || !is_wordc(in[i + 4])))
			take = 3;

		if (!take) {
			out[o++] = in[i];
			continue;
		}

		char tok[8];
		memcpy(tok, in + i + 1, (size_t)take);
		tok[take] = 0;

		uint32_t v;
		if (kcol_parse(tok, &v) < 0) {
			out[o++] = in[i];
			continue;
		}

		/* A colour kcol_remap DECLINES keeps its original spelling,
		 * case and digit count, because that is what returning the
		 * whole regex match does. A colour it remaps comes back as six
		 * lowercase digits even if the result is the same value — so
		 * this cannot be a `nv == v` test. */
		double h, l, s;
		kcol_to_hls(v, &h, &l, &s);
		if (l <= 0.01 || l >= 0.99) {
			out[o++] = '#';
			memcpy(out + o, in + i + 1, (size_t)take);
			o += (size_t)take;
			i += (size_t)take;
			continue;
		}

		char hex[7];
		kcol_format(kcol_remap(sc, v), hex);
		out[o++] = '#';
		memcpy(out + o, hex, 6);
		o += 6;
		i += (size_t)take;
	}

	out[o] = 0;
	if (outlen)
		*outlen = o;
	return out;
}

/*
 * The accent in force, from the one word `kdos theme` writes first, to
 * $XDG_CONFIG_HOME/kdos/accent (~/.config/kdos/accent when unset). kded-kdos
 * compares Plasma's colour scheme against the same file, so a second place
 * for the name is a second answer to which accent is in force.
 *
 * READING BELONGS HERE, APPLYING DOES NOT. The path is a contract with `kdos
 * theme`, and a front end resolving it itself drifts from this one the first
 * time it moves. What a front end then does with the name differs, so only
 * the read is here. No colours are read: the palette is compiled in, and this
 * file names which of its schemes is in force.
 *
 * Returns 0 and leaves `out` empty when there is no such file, which means
 * the default scheme and is not an error. `kdos theme` falls back further,
 * to the KDOS colour scheme kdeglobals names; a cell front end that ran
 * before any `kdos theme` takes the default instead.
 */
int kcol_theme_name(char *out, size_t cap)
{
	const char *conf = getenv("XDG_CONFIG_HOME");
	const char *home = getenv("HOME");
	char path[512];
	FILE *f;
	size_t n;

	if (!out || cap == 0)
		return 0;
	out[0] = '\0';

	if (conf && *conf)
		snprintf(path, sizeof(path), "%s/kdos/accent", conf);
	else if (home && *home)
		snprintf(path, sizeof(path), "%s/.config/kdos/accent", home);
	else
		return 0;

	f = fopen(path, "re");
	if (!f)
		return 0;
	if (!fgets(out, (int)cap, f)) {
		fclose(f);
		out[0] = '\0';
		return 0;
	}
	fclose(f);

	/* One word: the file is a name and a newline, and a name with a
	 * newline in it matches no scheme. */
	n = strcspn(out, "\r\n \t");
	out[n] = '\0';
	return out[0] != '\0';
}
