/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   libkcolor — the KDOS palette, and the arithmetic on it
 *
 * One table for the distro, and the one copy of the colour maths on it. The
 * `kdos` command, the installer, the theme generators and the bootloader stamp
 * all take their numbers from here; a second copy anywhere is a machine whose
 * boot menu, installer and desktop can disagree about what an accent is.
 * ---------------------------------
 */

#ifndef KCOLOR_H
#define KCOLOR_H

#include <stdint.h>

/* ────────────────────────────────────────────────────────────────────────
 * The schemes
 *
 * X-macro so every consumer builds its own table at COMPILE time from these
 * literals — libktui projects them onto its eight VT slots, the theme
 * generators expand them into CSS, SVG and Xcursor. Nobody gets to keep a
 * second copy of the numbers.
 *
 * Field order, the one `kdos theme` uses:
 *   primary  dim  secondary  urgent  deep  text  variant  pdark  backdrop
 *
 * `deep` is the surface a scheme is read against and `text` is what is read on
 * it, so those two carry the legibility of everything: the self-test asserts
 * 7:1 between them and 4.5:1 between the accent and the same ground, for every
 * scheme. A scheme is not a set of colours somebody liked, it is a set that
 * clears those two floors.
 *
 * A SCHEME'S GROUND MAY BE EITHER END, and what decides whether one is usable
 * is the PLATE LADDER rather than the ground. A focused plate is a mix along
 * `dim`-to-`pdark` with `text` written on it — src/libs/selftest.c walks that
 * mix for every scheme — and that plate has to do two things that pull
 * against each other: stand off the bar, and carry its own label. A palette whose `dim`, `pdark` and `variant` leave no mix doing
 * both is unusable whichever end its ground is; one that leaves a mix doing
 * both is usable whichever end its ground is.
 *
 * `paper` is the light one and it is what proves the distinction: at 35% its
 * plate separates at the hover floor and carries `text` at 7.08:1. WHAT
 * REFUSES A SCHEME IS ITS PLATES, never which end its ground sits at: the
 * ground is a proxy for the question, and a refusal written on it turns away
 * this palette and admits a dark one whose plates fail.
 *
 * THE SOLVER AIMS AT 7:1 ON THE LABEL AND DOES NOT ALWAYS REACH IT. `bone`
 * lands at 6.21:1 and no `pdark` fixes it — the separation floor binds first,
 * and the best any mix reaches is 6.69:1. The floor asserted is therefore WCAG
 * AA at 4.5:1, which is what every scheme can hold; 7:1 is the target the walk
 * stops early on, not a promise.
 * ──────────────────────────────────────────────────────────────────────── */

#define KCOL_SCHEMES(X)                                                       \
	X(phosphor, "PHOSPHOR", "KDOS-Phosphor",                              \
	  39ff14, 12401f, ffb000, ff3131, 000a03, b8ffc8, 04120a, 1f8f0c, 02120a) \
	X(amber, "AMBER", "KDOS-Amber",                                       \
	  ffb000, 4a2f00, ff6b1a, ff3131, 0d0600, ffd9a0, 160d02, 8a5f00, 140b02) \
	X(ice, "ICE", "KDOS-Ice",                                             \
	  4dd7ff, 123a4a, 7aa2ff, ff4d6d, 00080d, bfeeff, 031420, 1f7fa0, 021a26) \
	X(bone, "BONE", "KDOS-Bone",                                          \
	  f4f0e2, 3a3833, b9b3a1, ff5a5a, 0a0a09, ded9cb, 141412, 8f8b7e, 161512) \
	X(norton, "NORTON", "KDOS-Norton",                                    \
	  ffd75f, 1c3f8f, 5fd7ff, ff5f5f, 00021a, f0f6ff, 000f3c, a88a20, 000214) \
	X(borland, "BORLAND", "KDOS-Borland",                                 \
	  5fd7d7, 24494d, ffd75f, ff5f5f, 020e12, f0fcfc, 07181c, 2f8f8f, 010c0f) \
	X(perfect, "PERFECT", "KDOS-Perfect",                                 \
	  ffffff, 1a3a7a, b8cdf0, ff8080, 000f42, eef4ff, 001c5e, 6f8fc8, 000c38) \
	X(paper, "PAPER", "KDOS-Paper",                                       \
	  1a5fb4, c9c6bd, 9c6500, a51d2d, fbfaf6, 1a1a17, f2f0e9, 5b5750, eceae2)

#define KCOL_HEX(x) ((uint32_t)0x##x)

/* ────────────────────────────────────────────────────────────────────────
 * The default scheme, named once
 *
 * A consumer with nothing configured falls back to a row of the table above.
 * Reaching for index 0 — `kcol_schemes[0]`, `ktui_themes[0]` — makes the
 * default a property of WHERE A ROW SITS, so reordering the accent picker
 * silently changes what an unconfigured machine boots in, and the compositor,
 * the console, the cage and the chrome each end up holding their own copy of
 * the assumption.
 *
 * The index is derived from the NAME instead, at compile time, so the table
 * can be reordered freely and there is one line to edit to move the default.
 * `KCOL_DEFAULT_ID` is the bare identifier as the X-macro spells it.
 * ──────────────────────────────────────────────────────────────────────── */

#define KCOL_DEFAULT_ID bone

#define KCOL_IDX_ENUM(id, lbl, tname, p, dm, sec, urg, dp, txt, var, pd, bd)   \
	KCOL_IDX_##id,

enum { KCOL_SCHEMES(KCOL_IDX_ENUM) KCOL_IDX_COUNT };

#define KCOL_CAT2(a, b) a##b
#define KCOL_CAT(a, b) KCOL_CAT2(a, b)
#define KCOL_STR2(x) #x
#define KCOL_STR(x) KCOL_STR2(x)

#define KCOL_DEFAULT_INDEX KCOL_CAT(KCOL_IDX_, KCOL_DEFAULT_ID)
#define KCOL_DEFAULT_NAME  KCOL_STR(KCOL_DEFAULT_ID)

typedef struct {
	uint8_t r, g, b;
} KcolRgb;

typedef struct {
	const char *name;	/* phosphor                                */
	const char *label;	/* PHOSPHOR — for a UI                     */
	const char *theme_name;	/* KDOS-Phosphor — the theme name generators emit */
	uint32_t primary;
	uint32_t dim;
	uint32_t secondary;
	uint32_t urgent;
	uint32_t deep;
	uint32_t text;
	uint32_t variant;
	uint32_t pdark;
	uint32_t backdrop;
} KcolScheme;

extern const KcolScheme kcol_schemes[];
extern const int kcol_nscheme;

/* NULL when the name is not one of ours. */
const KcolScheme *kcol_find(const char *name);

/* The scheme a machine with nothing configured is in. Never NULL. */
const KcolScheme *kcol_default(void);

/* ────────────────────────────────────────────────────────────────────────
 * The bootloader's colours
 *
 * THE BOOT MENU IS THE FIRST SCREEN OF KDOS AND IT WEARS THE SAME PALETTE AS
 * THE LAST ONE. The ISO step and the installer both stamp their `limine.conf`
 * from here. Nine numbers written out as literals in each is a medium and a
 * machine installed from it that can disagree about the colour of the menu,
 * and the copy that is wrong is the one nobody is booting that day.
 *
 * Emits the whole LOOK of a `limine.conf` — the `interface_*` lines, the
 * backdrop, the palettes, the margins, the wallpaper STYLE and the font SCALE
 * — newline-terminated.
 *
 * WHAT IT DOES NOT EMIT IS EXACTLY THE TWO LINES THAT NAME PATHS: `wallpaper`
 * and `term_font`. Which artwork and which face are installed is not a
 * question an accent answers, and this library names no paths. Everything
 * else about how the menu looks is here, so re-theming an installed machine
 * moves the layout as well as the colours — a restamp that changed only the
 * palette would leave a menu drawn at `2x2` over a `centered` backdrop, which
 * is unreadable in any scheme.
 *
 * `term_background` CARRIES A LEADING TRANSPARENCY BYTE and it is `00`.
 * Limine's own default is `80` whenever a wallpaper is set — half-transparent
 * — so a config that sets a wallpaper and says nothing about the background
 * prints the artwork THROUGH the menu text. That is not a theme choice to be
 * retuned; it is the difference between a menu that can be read and one that
 * cannot.
 *
 * THE PLATE IS BONE'S `deep` UNDER EVERY ACCENT, and so is the `backdrop` key
 * bone's `backdrop`. The one kdos-backdrop.png is drawn on that floor and
 * Limine cannot retint it, so a plate in the accent's own ground would sit on
 * it as a visible box. The accent supplies the text, palettes and help
 * colours; a light-ground scheme (`paper`) is given bone's whole menu, since
 * its dark text cannot be read on the dark floor.
 *
 * Returns the number of bytes that would have been written, snprintf-style, so
 * a truncated buffer is detectable rather than silent.
 * ──────────────────────────────────────────────────────────────────────── */
int kcol_limine_conf(const KcolScheme *sc, char *buf, size_t cap);

/* ────────────────────────────────────────────────────────────────────────
 * The Linux VT's sixteen — setvtrgb's `/etc/vtrgb`
 *
 * THE FIRST SURFACE A PERSON SEES IS A TEXT CONSOLE, not the desktop.
 * kdos-getty loads this before it clears tty1, so the login prompt, the
 * banner, `/etc/issue` and every program run before the session inherit the
 * scheme. A palette left on some other accent is a boot that changes colour
 * halfway through.
 *
 * WHICH IS WHY IT IS GENERATED AND NOT WRITTEN OUT. A hand-kept table is a
 * second copy of the scheme, and the copy is what goes stale: moving
 * KCOL_DEFAULT_ID has to move the console with it or the two disagree on
 * every fresh install.
 *
 * SGR 30-37 REACH SLOTS 0-7 AND BOLD REACHES 8-15, so both halves are
 * scheme-derived: `\e[1;32m` — what the logo and `/etc/issue` are written in
 * — lands on slot 10 and never on slot 2. A bright ramp left generic is an
 * accent that only applies to the text nobody emphasised.
 *
 * SLOT 8, BRIGHT BLACK, IS TEXT: kcol_muted, the same as kcol_ansi's, at
 * 4.5:1 or more on slot 0. Programs write de-emphasised figures and labels
 * in it, so the fill colour `dim` there is text a shade off the ground.
 *
 * BLUE, MAGENTA AND CYAN ARE NOT THE SCHEME'S. No scheme names them, and a
 * console whose eight colours collapse onto one accent cannot show
 * `ls --color`, a diff or a syntax highlight — every class becomes the same
 * lozenge. They are kcol_ansi's three: fixed hues whose lightness is walked
 * until they hold 4.5:1 on the scheme's ground, because one value cannot read
 * on a dark ground and on a light one. They are the reason this is not
 * `kcol_limine_conf`'s palette: a boot menu draws in five colours and a
 * console draws in sixteen.
 *
 * SLOTS 2 AND 3 ARE ALWAYS THE SCHEME'S OWN HERE, where kcol_ansi may replace
 * them: the login prompt, the banner and `/etc/issue` are the accent's.
 *
 * Emits setvtrgb's format exactly — three lines, red then green then blue,
 * sixteen decimal bytes each — and returns snprintf's count.
 * ──────────────────────────────────────────────────────────────────────── */
int kcol_vtrgb(const KcolScheme *sc, char *buf, size_t cap);

/* ────────────────────────────────────────────────────────────────────────
 * Conversions
 * ──────────────────────────────────────────────────────────────────────── */

static inline KcolRgb kcol_rgb(uint32_t hex)
{
	KcolRgb c = { (uint8_t)(hex >> 16), (uint8_t)(hex >> 8), (uint8_t)hex };
	return c;
}

/* Accepts "39ff14", "#39ff14", "#39f". Returns -1 if it is not a colour. */
int kcol_parse(const char *s, uint32_t *out);

/* Six lowercase hex digits, no '#'. buf must hold 7 bytes. */
void kcol_format(uint32_t rgb, char *buf);

/* HLS, in python's `colorsys` field order and with its exact arithmetic —
 * the committed artwork was generated with that arithmetic and has to come
 * out byte-identical. Do not "clean up" the operation
 * order in kcolor.c; it is load-bearing. */
void kcol_to_hls(uint32_t rgb, double *h, double *l, double *s);
uint32_t kcol_from_hls(double h, double l, double s);

/*
 * THE SIXTEEN TERMINAL COLOURS of a scheme: ANSI 0-7 in `normal`, 8-15 in
 * `bright`. Konsole's colour schemes (kdos-theme) and every terminal
 * program `kdos theme` configures (tmux, btop, bat, ...) take them from
 * here, so a status line drawn in one program's blue sits in a terminal
 * whose blue is the same; a second copy of the derivation is a second
 * palette the first time either is tuned.
 *
 * RED, WHITE AND BLACK ARE THE SCHEME'S. Green and yellow are its primary
 * and secondary only where those can be told apart in text: a grey one (bone,
 * perfect) or one that is the palette's own blue or cyan (borland, ice,
 * paper) gives way to a real green or yellow, or a diff's added line would
 * look like a context line. Blue, magenta and cyan, which no scheme names,
 * are fixed hues. Every colour from a fixed hue keeps its hue and saturation
 * and has its lightness walked until it holds 4.5:1 on both `deep` and
 * `variant`.
 *
 * The bright half is LIGHTER ON A DARK GROUND AND DARKER ON A LIGHT ONE. On a
 * dark ground a bright variant of a scheme slot (bright green is bright
 * PRIMARY) transplants the anchor's hue, lightness and saturation offset from
 * the phosphor slot onto this scheme's slot; for phosphor itself the bright
 * slots are the anchors, byte for byte.
 */
typedef struct {
	uint32_t normal[8], bright[8];
} KcolAnsi;

void kcol_ansi(const KcolScheme *sc, KcolAnsi *out);

/* The green of something that worked and the amber of something to look at,
 * as they stand on a dark ground: a status colour keeps its meaning under
 * every accent, so it is never the accent. A terminal's green and yellow are
 * these where the scheme has none of its own, and the KDE roles Positive and
 * Neutral are these everywhere. */
#define KCOL_GREEN	0x5fc46au
#define KCOL_AMBER	0xe0b341u

/* `anchor` at its own hue and saturation, its lightness walked towards `ink`'s
 * end until it holds `floor` on both `bg` and `alt`; `ink` when no lightness
 * does. An anchor that already holds comes back unchanged. Only lightness
 * moves: a mix towards the ink loses the hue, and every hue on a light ground
 * would end as ink. */
uint32_t kcol_legible_hue(uint32_t anchor, uint32_t ink, uint32_t bg,
			  uint32_t alt, int floor);

/* Linear blend, pct 0..100 of `b` over `a`. Integer maths, which the
 * committed generated files were written with, so they do not shift by one. */
uint32_t kcol_mix(uint32_t a, uint32_t b, int pct);

/*
 * STRAIGHT (not premultiplied) COMPOSITE of `fg` at `alpha` over `bg` — what a
 * translucent plate LOOKS like, so a contrast can be measured against what
 * reaches a screen rather than against the colour before it is laid down.
 *
 * The difference is not cosmetic: the focused plate measures about 0.8 lower
 * raw than composited, which is the gap between a ladder that reads as working
 * and one that reads as broken. The painting itself is pixman's and
 * premultiplied; this is only ever for measuring.
 */
uint32_t kcol_over(uint32_t fg, uint32_t bg, uint8_t alpha);

/* The float form the stylesheet generator uses: x + (y - x) * t, rounded the
 * way python rounds. NOT interchangeable with kcol_mix — they disagree by a
 * unit on some inputs, and each generated file was written against one. */
uint32_t kcol_mixf(uint32_t a, uint32_t b, double t);

double kcol_luma(uint32_t rgb);	/* 0..1, Rec.601 */

/* The derived READABLE muted text colour: kcol_mix(deep, text, 56), moved
 * further towards `text` one percent at a time until it clears the floor.
 * `dim` is a fill/border colour and sits at ~1.7:1 against `deep`, so text
 * written in it (mc's disabled entries, btop's inactive rows, starship's
 * subtext) reads below any legibility floor. Text roles take this; fills,
 * borders and selection backgrounds keep `dim`.
 *
 * The floor is WCAG AA for normal-size text, 4.5:1 against `deep` as
 * kcol_contrast measures it, and the self-test asserts it for every scheme.
 * 50% leaves amber at 4.22, bone at 4.07 and ice at 4.48. At 56% phosphor,
 * amber, ice and bone measure 5.73 / 5.07 / 5.35 / 4.81 and every dark
 * scheme clears the floor with the mix unchanged; `paper`, on its light
 * ground, measures 3.99 at 56% and walks to 60%, 4.54:1. A walk rather than
 * a larger fixed mix keeps every dark scheme's muted where it is. */
uint32_t kcol_muted(const KcolScheme *sc);

/*
 * WCAG relative luminance (x65535) and the contrast ratio between two colours
 * (x100 — 4.83:1 is 483).
 *
 * Integer and table-driven, because this library does not link libm. They
 * exist so a derived tone can be SOLVED against a legibility floor rather than
 * picked: see the plate walk in src/libs/selftest.c, where the focused plate
 * walks toward the background until the label on it clears 7:1. The KDOS
 * palette's dark end is compressed enough — deep, backdrop and variant are
 * within 1.19:1 of each other — that judging any of this by eye gives the
 * wrong answer.
 */
uint32_t kcol_lum(uint32_t rgb);
int kcol_contrast(uint32_t a, uint32_t b);

/* ────────────────────────────────────────────────────────────────────────
 * Derived semantic values
 *
 * The user-level gtk.css (`kdos theme`) and the recoloured stylesheet
 * (kdos-theme's build_names) define the same named colours, and the user layer
 * wins — so any disagreement between them puts a different warning red on
 * some surfaces than the theme's. Both expand THIS struct, so they agree by
 * construction. The mixes are the stylesheet's tuned ones.
 * ──────────────────────────────────────────────────────────────────────── */

typedef struct {
	uint32_t on_accent;	/* fg over an accent fill                  */
	uint32_t warning_bg;
	uint32_t warning_fg;
	uint32_t destructive_bg;	/* error_* too — same pair         */
	uint32_t destructive_fg;
	uint32_t headerbar_border;
	uint32_t header;	/* headerbar / sidebar surface             */
	uint32_t side_backdrop;
	uint32_t dialog;	/* dialog / popover surface                */
	uint32_t thumb;
	uint32_t border;
	uint32_t border_unfocused;
} KcolSem;

void kcol_sem(const KcolScheme *sc, KcolSem *out);

/* ────────────────────────────────────────────────────────────────────────
 * Hue families
 *
 * Papirus colour-codes mimetypes, so flattening every hue onto one accent
 * turns a folder of files into a wall of identical lozenges. A PDF stays red
 * and an audio file stays amber while folders, devices and places go
 * phosphor. The classification lives here once, so every recolourer that
 * sorts hues into families sorts a given hue the same way.
 * ──────────────────────────────────────────────────────────────────────── */

enum {
	KCOL_FAM_NEUTRAL = 0,	/* near-grey — faintly tinted              */
	KCOL_FAM_ACCENT,	/* blue / green / purple                   */
	KCOL_FAM_SECONDARY,	/* yellow / orange / brown                 */
	KCOL_FAM_URGENT		/* red                                     */
};

/*
 * THE NEAREST OF THE 256, for a program that cannot be told a colour.
 *
 * Some terminal programs take an INDEX and nothing else — newsboat is the one
 * this exists for: a `#rrggbb` there is not ignored, it truncates the line at
 * the `#` and the whole entry is refused. So a scheme reaches those programs
 * approximated or not at all, and this is where the approximation is made,
 * once, rather than in each writer.
 *
 * Indices 16-231 are the 6x6x6 cube and 232-255 the grey ramp; 0-15 are the
 * terminal's own sixteen and are NOT searched, because those are exactly the
 * colours a scheme has already replaced — matching one would hand back the
 * value we were trying to move away from.
 */
int kcol_xterm256(uint32_t rgb);

int kcol_family(uint32_t rgb);

/*
 * Remap one source colour into `sc`, keeping its own lightness and
 * saturation. This is the operation every generator performs.
 *
 * The scheme's four target hues are derived once and held until a different
 * scheme arrives: the caller is a loop over every pixel of a picture, and
 * they are the same four numbers for every one of them. A scheme rebuilt in
 * place is noticed — the four source colours are the key, not the pointer.
 */
uint32_t kcol_remap(const KcolScheme *sc, uint32_t rgb);

/* Rewrite every `#rrggbb` / `#rgb` token in a blob through kcol_remap, and
 * leave everything else byte for byte alone. Both the SVG icons and the GTK
 * stylesheets are recoloured with exactly this and nothing more — there is no
 * SVG parser and no CSS parser anywhere in KDOS.
 *
 * Token recognition matches python's `#([0-9a-fA-F]{6}|[0-9a-fA-F]{3})\b`,
 * trailing word boundary included, so `#39ff14ff` is left alone rather than
 * half-rewritten. Returns a malloc'd NUL-terminated buffer. */
char *kcol_retint_text(const char *in, size_t len, const KcolScheme *sc,
		       size_t *outlen);

/*
 * The accent `kdos theme` last wrote, from $XDG_CONFIG_HOME/kdos/accent.
 *
 * THE ONE READ OF THAT FILE, for every front end that links this library: the
 * path is a contract with `kdos theme` and kded-kdos, and a second resolution
 * of it drifts from this one the first time it moves.
 * What a front end does with the name is its own. Empty `out` means the
 * default scheme, which is not an error.
 */
int kcol_theme_name(char *out, size_t cap);

#endif /* KCOLOR_H */
