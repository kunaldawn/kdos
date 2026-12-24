#!/usr/bin/env python3
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   KD's Homebrew Linux Distro
# ---------------------------------
#
# Cut the KDOS marks in marks/ out of the master artwork (kdos.png).
#
# MAINTENANCE TOOL, not part of the build: it needs PIL, which the KDOS chroot
# does not have. Run it on the host when kdos.png or the palette changes; the
# build only ever reads the PNGs committed in marks/.
#
#   genmarks.py [path/to/kdos.png [path/to/kcolor.h]]
#
# Three marks, cut from the one source so they cannot drift:
#
#   tux      the penguin alone — start-here-kdos, the Kickoff button, and the
#            start-here-kde* names the KDOS icon themes answer with it. A
#            wordmark at panel size is a smudge, so the button is the penguin.
#   logo     penguin + wordmark — distributor-logo-kdos and `kdos`, the About
#            page and os-release's LOGO, which are drawn large.
#   install  the penguin with a badge of an arrow onto a tray — kdos-install,
#            the live medium's installer entry and the welcome tour's Install
#            button.
#
# THE MARKS ARE NEUTRAL AND FIXED: the same files under all eight accents.
# The master's glow and wordmark are Phosphor's green, which every other
# accent's ground clashes with, so each green pixel is redrawn in the neutral
# accent's colours, keeping its alpha: the glow in Bone's `secondary`, the
# wordmark in Bone's `pdark`, whose mid tone reads on a dark ground and a
# light one, scaled by the pixel's own brightness so its dotted rules stay
# darker than its letters. The badge is Bone's `dim` under Bone's `primary`.
# Every colour is read from libkcolor's KCOL_SCHEMES (kcolor.h), the one
# table KDOS colours are generated from; this file names fields of it and no
# colour of its own. The penguin's black, white and yellow are the artwork's
# and are kept.
#
# The crop uses TWO alpha thresholds and they do different jobs. SOLID finds
# where the artwork proper is, which is what separates the penguin from the
# wordmark below it (the wordmark is a second block of solid pixels with a gap
# of pure glow between). GLOW is what the crop box is actually taken at, so the
# halo survives — cropping at SOLID shaves it off on all four sides, which is
# exactly what it looks like.
#
# The marks are the raster master downscaled, shipped as PNG at fixed sizes:
# an icon theme takes PNG as readily as SVG, and a Lanczos reduction of the
# real artwork beats a redraw at every size. Being raster, they are the one
# part of the KDOS icon themes that does not follow the accent.

import colorsys
import os
import re
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
MARKS = os.path.join(HERE, 'marks')
DEFAULT_SRC = os.path.normpath(os.path.join(HERE, '..', '..', '..', 'kdos.png'))
DEFAULT_KCOLOR = os.path.normpath(os.path.join(HERE, '..', '..', 'libs', 'libkcolor', 'kcolor.h'))

NEUTRAL = 'bone'     # the KCOL_SCHEMES row the marks are drawn in
KCOL_FIELDS = ('primary', 'dim', 'secondary', 'urgent', 'deep', 'text',
               'variant', 'pdark', 'backdrop')
GREEN_HUE = (75 / 360, 165 / 360)   # the master's green, and not its yellow
GREEN_SAT = 0.35

SIZES = (16, 22, 24, 32, 48, 64, 128, 256)

SOLID = 150          # alpha at or above this is artwork, not glow
GLOW = 8             # ...and at or above this is still visible halo
MARGIN = 0.02        # fraction of the square kept clear around the crop


def split_row(im):
    """First row of the wordmark.

    The penguin and the wordmark are two blocks of SOLID pixels separated by a
    band that is glow only, so: walk the solid rows, take the end of the first
    block, then find where the next block starts. Backing off two rows keeps
    the wordmark's own antialiasing out of the penguin's crop.
    """
    import array
    a = im.getchannel('A')
    w, h = im.size
    px = a.load()
    solid = array.array('B', (0,)) * h
    for y in range(h):
        solid[y] = 1 if any(px[x, y] >= SOLID for x in range(0, w, 3)) else 0

    y = 0
    while y < h and not solid[y]:
        y += 1
    while y < h and solid[y]:
        y += 1
    end = y
    while y < h and not solid[y]:
        y += 1
    return h if y >= h else max(end, y - 2)


def crop(im, box_bottom):
    """Tight bbox of everything visible above box_bottom, squared and margined."""
    band = im.crop((0, 0, im.width, box_bottom))
    mask = band.getchannel('A').point(lambda v: 255 if v >= GLOW else 0)
    bb = mask.getbbox()
    if bb is None:
        raise SystemExit('genmarks: no artwork found')
    art = band.crop(bb)
    side = int(max(art.size) * (1 + 2 * MARGIN))
    out = Image.new('RGBA', (side, side), (0, 0, 0, 0))
    out.alpha_composite(art, ((side - art.width) // 2, (side - art.height) // 2))
    return out


def read_scheme(path, name):
    """One row of libkcolor's KCOL_SCHEMES, as {field: (r, g, b)}."""
    with open(path, encoding='utf-8') as f:
        text = f.read()
    m = re.search(r'#define\s+KCOL_SCHEMES\(X\)(.*?)(?:\n\s*\n|\n#)', text, re.S)
    if not m:
        raise SystemExit('genmarks: %s has no KCOL_SCHEMES table' % path)
    body = m.group(1).replace('\\\n', ' ')
    for row, vals in re.findall(r'X\(\s*(\w+)\s*,\s*"[^"]*"\s*,\s*"[^"]*"\s*,\s*([^)]*)\)', body):
        if row != name:
            continue
        hexes = [v.strip() for v in vals.split(',')]
        if len(hexes) != len(KCOL_FIELDS):
            raise SystemExit('genmarks: %s has %d colours' % (name, len(hexes)))
        return {k: tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))
                for k, h in zip(KCOL_FIELDS, hexes)}
    raise SystemExit('genmarks: no %s row in %s' % (name, path))


def neutral(im, cut, sc):
    """The master with its green redrawn in the neutral scheme: below `cut`,
    the wordmark's solid pixels in `pdark`; every other green pixel, the
    glow, in `secondary`. Alpha is kept."""
    out = im.copy()
    px = out.load()
    halo, ink = sc['secondary'], sc['pdark']
    w, h = out.size
    # The wordmark's brightest green is drawn as `pdark` itself.
    ref = max((colorsys.rgb_to_hsv(*(c / 255 for c in px[x, y][:3]))[2]
               for y in range(cut, h, 2) for x in range(0, w, 2)
               if px[x, y][3] >= SOLID), default=1.0)
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if not a:
                continue
            hue, sat, val = colorsys.rgb_to_hsv(r / 255, g / 255, b / 255)
            if sat < GREEN_SAT or not GREEN_HUE[0] <= hue <= GREEN_HUE[1]:
                continue
            if y >= cut and a >= SOLID:
                k = min(val / ref, 1.0)
                px[x, y] = tuple(int(c * k + 0.5) for c in ink) + (a,)
            else:
                px[x, y] = halo + (a,)
    return out


def badge(tux, sc):
    """The install mark: the penguin, and over its lower right a disc of
    `dim` ringed in `primary` holding an arrow onto a tray in `primary`."""
    S = 1024
    out = Image.new('RGBA', (S, S), (0, 0, 0, 0))
    p = int(S * 0.86)
    out.alpha_composite(tux.resize((p, p), Image.LANCZOS), (0, 0))
    d = ImageDraw.Draw(out)
    cx = cy = int(S * 0.73)
    r = int(S * 0.26)
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=sc['dim'] + (255,),
              outline=sc['primary'] + (255,), width=int(S * 0.03))
    ink = sc['primary'] + (255,)
    u = S / 100
    d.rectangle((cx - 3 * u, cy - 15 * u, cx + 3 * u, cy + 1 * u), fill=ink)
    d.polygon(((cx - 11 * u, cy - 1 * u), (cx + 11 * u, cy - 1 * u),
               (cx, cy + 10 * u)), fill=ink)
    d.rectangle((cx - 13 * u, cy + 13 * u, cx + 13 * u, cy + 17 * u), fill=ink)
    return out


def emit(img, name):
    n = 0
    for s in SIZES:
        img.resize((s, s), Image.LANCZOS).save(
            os.path.join(MARKS, '%s-%d.png' % (name, s)))
        n += 1
    return n


def main():
    src = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_SRC
    sc = read_scheme(sys.argv[2] if len(sys.argv) > 2 else DEFAULT_KCOLOR, NEUTRAL)
    im = Image.open(src).convert('RGBA')
    os.makedirs(MARKS, exist_ok=True)

    cut = split_row(im)
    im = neutral(im, cut, sc)
    tux = crop(im, cut)
    n = emit(tux, 'tux')
    n += emit(crop(im, im.height), 'logo')
    n += emit(badge(tux, sc), 'install')
    print('kdos-icons: wordmark starts at y=%d; %d mark files -> %s'
          % (cut, n, MARKS))


main()
