#!/usr/bin/env python3
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   mksite — kdos.dev and the repository's README.md, from one source
#
#     mksite.py [--out DIR]             write README.md, and the site into DIR
#                                       (build/site when no DIR is named)
#     mksite.py --check [--out DIR]     write no README.md, and exit 1 with a diff
#                                       when it is not what this writes; the
#                                       site, all the same, only when DIR is named
#
#   Run from anywhere; every path is the checkout's.
# ---------------------------------
#
# ONE SOURCE, TWO OUTPUTS. Every page of kdos.dev is a Markdown file under
# site/, and its URL is its file name:
#
#   site/home.md          /               the homepage
#   site/pages/NAME.md    /NAME/          a page; pages/news.md is /news/,
#                                         the list of releases
#   site/news/TAG.md      /news/TAG/      one release, TAG as git names it
#   site/menu.md                          the menu, below
#
# Each becomes DIR/<url>/index.html: site/template.html filled with the
# page's text as HTML, dressed by site/style.css and site/site.js, each
# address in it relative to the page, so it opens alike at /NAME/ and at
# /NAME/index.html. DIR/404.html, robots.txt and sitemap.xml, which lists
# every page, are written beside them, and DIR/news/feed.xml, an Atom feed
# of the release pages that every page's head names; either mode builds and
# checks the feed, so --check fails on one a reader would reject. README.md
# is the pages whose front matter gives a readme: position, in that order,
# as GitHub-flavoured
# Markdown that github.com renders with no script and no stylesheet; a page
# after the first has its headings set one level down there. A README
# edited by hand is a second copy that goes stale, so --check fails on any
# difference, and `make check` and the pre-push hook run it.
#
# THE NUMBERS ARE READ, NEVER WRITTEN. `{{NAME}}` in a page, the menu or the
# template is a fact this script takes from the tree: the release from
# fs/etc/os-release, the port count (ports/core and KDOS's own recipes under
# src/) and the catalogue's, the Plasma, Frameworks, Gear, kernel and musl
# versions from their recipes, the accents from libkcolor's KCOL_SCHEMES, the
# licences from KDOS's own recipes and the bootstrap step that compiles kpkg,
# the ISO's ports whose licences limit passing it on from ports/base's
# closure and their recipes (LICENCE_LIMITS), the developer from LICENSE, the disk sizes from kinstall-core and
# ports/RELEASE, and the release key's id, the book's parts and a build's
# disk from the book. A sum or a size is joined to its unit by a no-break
# space, so a narrow screen never strands the unit on a line of its own. A
# name it does not know stops the run, and so does a fact it cannot find: a
# page that states a number nothing checks is the page that ends up wrong.
# A release's date is the one fact a page states itself, in its front matter,
# since nothing else in the tree records the day a release was published.
#
# A PAGE IS A SMALL SUBSET OF MARKDOWN, the part both outputs can carry:
#
#   ---  key: value lines  ---      front matter, first thing in the file:
#                                   title (the <title> and the card a link
#                                   shows), description, and optionally
#                                   readme: N (its place in README.md; the
#                                   homepage is 1), date: YYYY-MM-DD (a
#                                   release page's, and only its) and
#                                   icon: NAME (pixel-NAME.png by its heading)
#   <!-- … -->                      a comment; in neither output
#   # Heading                       every page but the homepage opens with
#                                   its one # heading; it and the text before
#                                   the first ## are the band under the bar.
#                                   The homepage's is its hero
#   ## Heading / ### Heading        a section of the page / a heading in it;
#                                   both outputs give it GitHub's id
#   paragraphs, - and 1. lists      one level; an indented line continues
#   | tables |                      GitHub's pipe tables
#   ```lang … ```                   a code block
#   `code` **bold** *em*            inline
#   [text](target), ![alt](target)  a target is #id, http(s):, mailto:, or
#                                   page:NAME#id  a page of the site; page:
#                                                 alone is the homepage, and
#                                                 page:news/v0.2 a release.
#                                                 README.md links it as #id
#                                                 when the page is in it,
#                                                 else at its kdos.dev URL
#                                   book:PAGE.md#id  a page of docs/kdos
#                                   kfs:             KDOS from Scratch, and
#                                   kfs:kfs.pdf      its PDF, both on the site
#                                                    from either output: the
#                                                    package pages exist only
#                                                    in the rendered book
#                                   kfs:PAGE.md      a hand-written page of
#                                                    docs/kfs: the site's
#                                                    rendered page, README's
#                                                    source page
#                                   repo:PATH        a file of the checkout
#                                   asset:PATH       a file of site/assets
#                                   and each is checked: the file exists, and
#                                   the #id is a heading of that page as this
#                                   script renders it, or of the book's page
#
# and block directives, `::: name` to a line of `:::`:
#
#   include    `file: PATH` of the checkout, set into the page as if written
#              there, its headings `shift: N` levels down (one when not
#              given); `section: Heading` takes the run under that heading
#              alone. A link the file makes relative to itself becomes the
#              book:, kfs: or repo: target it names
#   hero       subtitle:, pitch:, button: Label | target (repeatable), note:,
#              and default-shot: NAME for the default accent when it has no
#              accent-<name> shot. Beside the headline, a framed screenshot
#              of the desktop in each accent in turn (site.js crossfades
#              them; without script, or with reduced motion, it holds one)
#   badges     names of the 88x31 buttons, badge-<name>.png in site/assets/art
#   tiles      `### Title`, `icon: NAME`, `link: TARGET`, then one line with
#              no link: each tile is one link
#   strip      `link: TARGET`, then shot names: a row of thumbnails, every
#              one a link to TARGET; `focus:` as in gallery
#   books      `### Title`, `cover: book` or `cover: kfs`
#              (cover-<cover>-<accent>.png), `link: TARGET`, `button:`
#              lines, then its text; each card says how many parts and
#              chapters its book has, counted from the book's own contents
#   contents   `kdos` or `kfs`: that book's parts and chapters, from its
#              README's ## Contents, each linked to its page with the words
#              its entry gives it; a part of KDOS from Scratch whose package
#              chapters the rendered book makes says which numbers they take
#   actions    `button: Label | target` lines: a row of buttons
#   latest     the newest release page, as a card
#   news       every release page, newest first
#   facts      a two-column table with an empty header row, set as a
#              specification sheet; the README sets it as an HTML table, since
#              GitHub draws an empty Markdown header as a blank row
#   terminal   KDOS commands whose output is drawn from the facts:
#              `kdos version`, `kdos theme list`
#   gallery    `group: Title` lines, each followed by shot names from
#              site/assets/shots/shots.tsv; every shot is shown on some page.
#              `colour: NAME…` names shots whose colours are what they show,
#              which Phosphor mode leaves untinted, as it leaves every
#              accent-<name> shot; an animated shot needs <name>-still.webp,
#              its still at the same size. `focus: NAME X Y ZOOM` draws that
#              shot's thumbnail zoomed by ZOOM (over 1, at most 4) about the
#              point X% across and Y% down, for a window too small to read
#              in the whole frame; the full-size picture stays whole
#   figure     one shot name, and `caption:` when its own will not do; set
#              beside its section's text, or, before the first ##, as a row
#              of its own across the bottom of the page's heading band
#   accents    the accent picker; `default-shot: NAME` is the picture for the
#              default accent when it has no accent-<name> shot of its own,
#              `default-caption:` the words under it, since that shot's own
#              caption is about something else, and `crt-shot: NAME` the
#              picture Phosphor mode shows. The README sets it as a table
#              of the accents' cards, each opening its accent's picture,
#              and leaves the accent-<name> shots out of its gallery
#   artkit     stems of site/assets/art, each shown and linked in every
#              accent: <stem>-<accent>.png
#   cards      `### Title`, `icon: NAME` (pixel-NAME.png), then text
#   steps      `### Title`, then text: numbered steps
#   note       a call-out
#   html, readme   Markdown that goes into one output only, and may hold
#              directives of other kinds
#   js         Markdown for the site that describes what site.js does,
#              shown only once it runs: without it the sentence is untrue
#
# THE MENU is site/menu.md: `## Label` groups, each a list of
# `- [Text](target)` links. A group of one is a link of the bar itself, and a
# group of more a dropdown, a <details> that opens without script and from
# the keyboard. The same groups make the phone's menu, the footer's columns
# and the bar this script puts at the top of both books.
#
# The pictures' manifests are read too: site/assets/art/art.tsv for each
# picture's alt text (site/art/genart.py writes it), and
# site/assets/shots/shots.tsv for each screenshot's title, caption and alt
# text (testing/siteshots.sh writes it).
#
# Either mode also refuses a site that would mislead or leak: an accent whose
# text would fall under WCAG AA contrast, artwork drawn from a palette, logo,
# penguin or mark that has changed since (site/assets/art/inputs.tsv), and a
# page, stylesheet or script that would ask another host for anything.
#
# THE DEPLOYED SITE is DIR as .github/workflows/books.yml composes it: the
# KDOS book in DIR/book, KDOS from Scratch in DIR/kfs, then this script.
# Every HTML page of both books gets the site's bar at its top, from
# site/menu.md, with a Skip link to its first heading that has an id (or to
# its <main>), and a description and Open Graph card, with site/bar.css and
# the accent's colours as DIR/assets/bar.css; a run replaces the bar an
# earlier run put there. A page of the KDOS book also gets the book's name
# after its own in <title>. When DIR/book holds the book, every page of it
# also gets a stub at the site's root, DIR/<page>.html, that sends the
# reader on to DIR/book/<page>.html with its #fragment (README.html to
# DIR/book/, its canonical address), so a link to a book page at the root
# still lands; a stub never replaces a file of the site. sitemap.xml lists the site's pages
# and both books. When DIR/kfs holds KDOS from Scratch as well, every link
# the book makes into it (mkbook.py --site) must land on a page and an id
# that book has, or the run stops before anything deploys.
#
# Standard library only, so it runs on a bare host and in CI. Nothing is
# fetched, and no page it writes requests anything from another host.
# ---------------------------------

import argparse
import colorsys
import difflib
import glob
import hashlib
import html
import json
import os
import re
import shutil
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..'))
SITE = os.path.join(ROOT, 'site')
HOME = os.path.join(SITE, 'home.md')
PAGES = os.path.join(SITE, 'pages')
NEWS = os.path.join(SITE, 'news')
MENU = os.path.join(SITE, 'menu.md')
TEMPLATE = os.path.join(SITE, 'template.html')
STYLE = os.path.join(SITE, 'style.css')
SCRIPT = os.path.join(SITE, 'site.js')
BAR_STYLE = os.path.join(SITE, 'bar.css')
ASSETS = os.path.join(SITE, 'assets')
README = os.path.join(ROOT, 'README.md')
BOOK = os.path.join(ROOT, 'docs', 'kdos')
KFS = os.path.join(ROOT, 'docs', 'kfs')

CANONICAL = 'https://kdos.dev/'
REPO = 'https://github.com/kunaldawn/kdos'
BLOB = REPO + '/blob/main/'
TREE = REPO + '/tree/main/'

KCOL_FIELDS = ('primary', 'dim', 'secondary', 'urgent', 'deep', 'text',
               'variant', 'pdark', 'backdrop')
# The CSS custom property each libkcolor field becomes.
CSS_VAR = {'primary': 'pri', 'dim': 'dim', 'secondary': 'sec',
           'urgent': 'urg', 'deep': 'deep', 'text': 'text',
           'variant': 'var', 'pdark': 'pdark', 'backdrop': 'bd'}
WORDS = ('zero one two three four five six seven eight nine ten eleven '
         'twelve').split()


class SiteError(Exception):
    pass


def die(msg):
    raise SiteError(msg)


def read(path):
    with open(path, encoding='utf-8') as f:
        return f.read()


def rel(path):
    return os.path.relpath(path, ROOT)


# ── facts ────────────────────────────────────────────────────────────────

def recipe_field(path, key):
    with open(path, encoding='utf-8', errors='replace') as f:
        for line in f:
            m = re.match(r'%s\s*=\s*(.*?)\s*$' % re.escape(key), line)
            if m:
                return m.group(1)
    die('%s: no %s =' % (rel(path), key))


def recipe(name):
    hits = glob.glob(os.path.join(ROOT, 'ports', 'core', '*', name, 'kpkgbuild'))
    if len(hits) != 1:
        die('port %s: %d recipes, want one' % (name, len(hits)))
    return hits[0]


def version_of(name):
    return recipe_field(recipe(name), 'version')


def lines_of(path):
    """The lines of a list file that are not blank or a comment."""
    return [l.strip() for l in read(path).splitlines()
            if l.strip() and not l.lstrip().startswith('#')]


def os_release():
    out = {}
    for line in read(os.path.join(ROOT, 'fs', 'etc', 'os-release')).splitlines():
        m = re.match(r'([A-Z_]+)=(.*)$', line)
        if m:
            out[m.group(1)] = m.group(2).strip().strip('"')
    for key in ('VERSION_ID', 'PRETTY_NAME'):
        if not out.get(key):
            die('fs/etc/os-release: no %s' % key)
    return out


def read_schemes():
    """libkcolor's KCOL_SCHEMES rows in table order, and the default's name."""
    path = os.path.join(ROOT, 'src', 'libs', 'libkcolor', 'kcolor.h')
    text = read(path)
    m = re.search(r'#define\s+KCOL_SCHEMES\(X\)(.*?)(?:\n\s*\n|\n#)', text, re.S)
    if not m:
        die('%s: no KCOL_SCHEMES table' % rel(path))
    body = m.group(1).replace('\\\n', ' ')
    out = []
    for name, label, theme, vals in re.findall(
            r'X\(\s*(\w+)\s*,\s*"([^"]*)"\s*,\s*"([^"]*)"\s*,\s*([^)]*)\)', body):
        hexes = [v.strip().lower() for v in vals.split(',')]
        if len(hexes) != len(KCOL_FIELDS) or \
                not all(re.fullmatch(r'[0-9a-f]{6}', h) for h in hexes):
            die('%s: %s is not nine colours' % (rel(path), name))
        out.append({'name': name, 'label': label, 'theme': theme,
                    'title': name.capitalize(),
                    'hex': dict(zip(KCOL_FIELDS, hexes))})
    d = re.search(r'#define\s+KCOL_DEFAULT_ID\s+(\w+)', text)
    if not out or not d or d.group(1) not in [s['name'] for s in out]:
        die('%s: no schemes, or no default among them' % rel(path))
    return out, d.group(1)


# site/art/genart.py draws the hero, the badges, the accent cards and the
# README's pictures once, and they are committed; the page's own colours are
# read on every run. inputs.tsv records what the pictures were drawn from, so
# a palette, wordmark, penguin or mark changed since then stops this script
# instead of leaving the pictures in the old colours beside a page in the
# new ones. The palette is hashed as genart.py's schemes_text() writes it.
ART_SCHEMES = 'src/libs/libkcolor/kcolor.h KCOL_SCHEMES'


def schemes_text(schemes, default):
    return ''.join('%s\t%s\t%s\t%s\n' % (s['name'], s['label'], s['theme'],
                                         ','.join(s['hex'][f] for f in KCOL_FIELDS))
                   for s in schemes) + 'default\t%s\n' % default


def check_art_inputs(schemes, default):
    path = os.path.join(ASSETS, 'art', 'inputs.tsv')
    rows = read_tsv(path)
    if ART_SCHEMES not in [r['input'] for r in rows]:
        die('%s: no row for %s' % (rel(path), ART_SCHEMES))
    for r in rows:
        if r['input'] == ART_SCHEMES:
            data = schemes_text(schemes, default).encode('utf-8')
        else:
            src = os.path.join(ROOT, r['input'])
            if not os.path.isfile(src):
                die('%s: %s does not exist' % (rel(path), r['input']))
            with open(src, 'rb') as f:
                data = f.read()
        if hashlib.sha256(data).hexdigest() != r['sha256']:
            die('site/assets/art was drawn from another %s: run site/art/genart.py'
                % r['input'])


def crt_pairs():
    """The accents `kdos phosphor on` trades for phosphor, as phosphor.c
    names them: the page's Phosphor mode does what the desktop's does."""
    path = os.path.join(ROOT, 'src', 'system', 'kdos-tools', 'phosphor.c')
    m = re.search(r'\bpair\s*=\s*(!?strcmp\([^;]*);', read(path))
    names = re.findall(r'strcmp\(\s*accent\s*,\s*"(\w+)"\s*\)', m.group(1)) if m else []
    if not names:
        die('%s: no `pair =` naming the accents phosphor replaces' % rel(path))
    return names


def luminance(h):
    def ch(v):
        v /= 255.0
        return v / 12.92 if v <= 0.03928 else ((v + 0.055) / 1.055) ** 2.4
    r, g, b = (ch(int(h[i:i + 2], 16)) for i in (0, 2, 4))
    return 0.2126 * r + 0.7152 * g + 0.0722 * b


def contrast(a, b):
    la, lb = sorted((luminance(a), luminance(b)), reverse=True)
    return (la + 0.05) / (lb + 0.05)


# The colour pairs the stylesheet sets text in, and the WCAG floor each must
# clear in every accent: body text and links on the page's ground, on a card
# and on the alternate sections' ground; a filled button is the page's
# ground on the primary, the second pair again. libkcolor's self-test holds
# the first two; a scheme that fails one here would print an unreadable page.
CONTRAST_FLOORS = (('text', 'deep', 7.0), ('primary', 'deep', 4.5),
                   ('text', 'variant', 4.5), ('primary', 'variant', 4.5),
                   ('text', 'backdrop', 4.5), ('primary', 'backdrop', 4.5))


def check_contrast(schemes):
    for s in schemes:
        for a, b, floor in CONTRAST_FLOORS:
            c = contrast(s['hex'][a], s['hex'][b])
            if c < floor:
                die('accent %s: %s on %s is %.2f:1, under %.1f:1'
                    % (s['name'], a, b, c, floor))


def catalogue_apps():
    path = os.path.join(ROOT, 'src', 'system', 'kdos-appbox', 'catalogue')
    n = sum(1 for l in lines_of(path) if l.split()[0] == 'app')
    if not n:
        die('%s: no app rows' % rel(path))
    return n


def own_licences():
    """{SPDX: [name, …]} for every KDOS port whose licence is not plain MIT."""
    out = {}
    for area in ('system', 'art', 'desktop', 'daemons'):
        for path in glob.glob(os.path.join(ROOT, 'src', area, '*', 'kpkgbuild')):
            lic = recipe_field(path, 'license')
            if lic != 'MIT':
                out.setdefault(lic, []).append(recipe_field(path, 'name'))
    return {k: sorted(v) for k, v in out.items()}


# kpkg is compiled by a bootstrap step, not by a recipe, so own_licences()
# cannot see what it is made of: a step that compiles libksig's vendored
# Monocypher into a program it installs puts that program beside the recipes
# whose code is MIT and another project's.
def bootstrap_mixed():
    out = []
    for path in sorted(glob.glob(os.path.join(ROOT, 'script', 'phases', '*', '*.sh'))):
        text = read(path)
        if 'libksig/monocypher/' not in text:
            continue
        names = re.findall(r'^install\s+-D?m755\s+\S+\s+\S*/usr/bin/([\w.+-]+)\s*$', text, re.M)
        if len(names) != 1:
            die('%s: compiles Monocypher and installs %d programs into /usr/bin, want one'
                % (rel(path), len(names)))
        out.append(names[0])
    return out


# THE ISO'S LICENCES THAT LIMIT PASSING IT ON, each id read from its text and
# put in one kind: 'sale' may be copied and given away but not sold,
# distributed for a fee or put in a commercial product; 'binary' may be passed
# on only as the unmodified binary; 'other' may be passed on, with a condition
# on its use. The spec sheet and the press kit name each kind's ports. Every
# LicenseRef- id and every Creative Commons NC or ND id a port of the ISO names
# must be in LICENCE_LIMITS or in LICENCE_READ (read, and found to limit none
# of that), or the run stops: a new port with such terms would otherwise reach
# the ISO while both pages say the list is complete.
LICENCE_LIMITS = {
    'LicenseRef-Snes9x': 'sale',
    'LicenseRef-Genesis-Plus-GX': 'sale',
    'LicenseRef-unRAR-restriction': 'sale',
    'LicenseRef-linux-firmware': 'binary',
    'LicenseRef-Intel-Microcode': 'binary',
    'LicenseRef-broadcom-wl': 'binary',
    'FDK-AAC': 'other',
    'LicenseRef-WS-Discovery': 'other',
    'LicenseRef-WS-Addressing': 'other',
    'LicenseRef-OASIS': 'other',
}
LICENCE_READ = frozenset((
    'LicenseRef-KDE-Accepted-GPL', 'LicenseRef-KDE-Accepted-LGPL',
    'LicenseRef-KFQF-Accepted-GPL', 'LicenseRef-Qt-Commercial',
    'LicenseRef-Public-Domain', 'LicenseRef-SCOWL', 'LicenseRef-WordNet',
    'LicenseRef-digital-equipment-corporation', 'LicenseRef-SOF-Intel',
    'LicenseRef-Liberation', 'LicenseRef-IANA-Registries',
))
LIMIT_KINDS = ('sale', 'binary', 'other')


def licence_limits(tree=ROOT):
    """{kind: [port, …]} for the ports of tree's ports/base closure, each port
    under the strictest kind its `license =` names."""
    sys.path.insert(0, os.path.join(ROOT, 'script', 'lib'))
    try:
        import imageset
    finally:
        sys.path.pop(0)
    errors = []
    ports = imageset.recipes(tree)
    seed = imageset.seeds(tree, ports, errors)
    skip = imageset.buildonly(tree, ports, errors)
    if errors:
        die('the ISO\'s ports: ' + '; '.join(errors))
    out = {k: [] for k in LIMIT_KINDS}
    for name in sorted(imageset.closure(ports, seed, skip)):
        path = os.path.join(ports[name], 'kpkgbuild')
        ids = [i for i in re.findall(r'[\w.+-]+', recipe_field(path, 'license'))
               if i not in ('AND', 'OR', 'WITH')]
        kinds = set()
        for i in ids:
            if i in LICENCE_LIMITS:
                kinds.add(LICENCE_LIMITS[i])
            elif (i.startswith('LicenseRef-') or re.search(r'-N[CD](-|$)', i)) \
                    and i not in LICENCE_READ:
                die('%s: %s names %s, a licence mksite.py has not read: put it in '
                    'LICENCE_LIMITS or LICENCE_READ' % (rel(path), name, i))
        for k in LIMIT_KINDS:
            if k in kinds:
                out[k].append(name)
                break
    return out


def author():
    """The copyright holder LICENSE names."""
    m = re.search(r'^Copyright \(c\) \d{4}(?:-\d{4})? (.+?)\s*$', read(os.path.join(ROOT, 'LICENSE')),
                  re.M)
    if not m:
        die('LICENSE: no "Copyright (c) YEAR NAME" line')
    return m.group(1)


def and_list(items):
    return items[0] if len(items) == 1 else ', '.join(items[:-1]) + ' and ' + items[-1]


NBSP = ' '


def unit(text):
    """'24.5 GiB' with a no-break space between the number and its unit."""
    return re.sub(r'(\d) (k?B|[KMGT]i?B)\b', '\\1' + NBSP + '\\2', text)


def iso_limit():
    """The release gate on the ISO's size, from the Makefile, in GB."""
    m = re.search(r'^KDOS_ISO_MAX\s*\?=\s*(\d+)\s*$', read(os.path.join(ROOT, 'Makefile')), re.M)
    if not m:
        die('Makefile: no KDOS_ISO_MAX')
    tenths = -(-int(m.group(1)) // 100000000)
    return unit(('%d GB' % (tenths // 10)) if tenths % 10 == 0 else ('%.1f GB' % (tenths / 10)))


def build_disk():
    """(the sources, everything a first build needs) in GB, from what the
    Developing chapter says the sources and a complete build take: the
    sum is rounded up to ten, so the page never promises less than the
    book."""
    path = os.path.join(BOOK, '05-developer', 'developing.md')
    text = ' '.join(read(path).split())
    src = re.search(r'The upstream sources for the current tree take about ([\d.]+) GB', text)
    out = re.search(r'A complete build adds about (\d+) GB under `build/`', text)
    if not src or not out:
        die('%s: no "sources … take about N GB" and "A complete build adds about N GB '
            'under `build/`"' % rel(path))
    total = -(-(float(src.group(1)) + int(out.group(1))) // 10) * 10
    return unit('%d GB' % round(float(src.group(1)))), unit('%d GB' % total)


def book_parts():
    n = len(re.findall(r'^### Part [IVXL]+ ', read(os.path.join(BOOK, 'README.md')), re.M))
    if not n:
        die('docs/kdos/README.md: no "### Part" headings under ## Contents')
    return n


def release_key_id():
    path = os.path.join(BOOK, '02-user-guide', 'getting-started.md')
    m = re.search(r'`kdos-release\.pub`\s*\|[^|\n]*key id `([0-9a-f]{16})`', read(path))
    if not m:
        die('%s: the download table names no release key id' % rel(path))
    return m.group(1)


def c_define(path, name, text=None):
    """The number a `#define NAME <n>` or `#define NAME <n>ULL` gives."""
    m = re.search(r'^#define\s+%s\s+(\d+)U?L{0,2}\s*$' % name, text or read(path), re.M)
    if not m:
        die('%s: no #define %s <number>' % (rel(path), name))
    return int(m.group(1))


def release_disk():
    """The disks an install needs: {two slots with the default swap, two
    slots with none, the default swap, one slot with none}, each a size that
    is enough. The two-slot sums are kinstall-core's own, ki_ab_need_mb()
    plus the ESP and the BIOS boot partition, with each slot at its
    KI_SLOT_MIN_MB floor: that holds while half again the install stays
    under the floor, as the book says it does for the base. ports/RELEASE,
    the release notes, must give the same sums to a tenth of a GiB, and the
    page rounds each up to a whole GiB and GB, so a disk of the size it
    names holds the slots. One slot rests on the install's own size, which
    only an image knows, so its figure is the release notes' own."""
    head = os.path.join(ROOT, 'src', 'system', 'kinstall-core', 'kinstall-core.h')
    conf = os.path.join(ROOT, 'src', 'system', 'kinstall-core', 'conf.c')
    k = {n: c_define(head, n) for n in ('KI_ESP_MB', 'KI_BIOS_BOOT_MB', 'KI_SLOT_MIN_MB',
                                        'KI_HOME_MIN_MB')}
    meta = c_define(conf, 'KI_VOLUME_META_MB')
    m = re.search(r'^\s*cfg\.swap_mb\s*=\s*(\d+);', read(conf), re.M)
    if not m:
        die('%s: no default cfg.swap_mb' % rel(conf))
    swap_mb = int(m.group(1))
    fixed = (meta + 2 * k['KI_SLOT_MIN_MB'] + k['KI_HOME_MIN_MB'] + k['KI_ESP_MB']
             + k['KI_BIOS_BOOT_MB'])
    need = (fixed + swap_mb, fixed)

    path = os.path.join(ROOT, 'ports', 'RELEASE')
    text = ' '.join(read(path).split())
    m = re.search(r'about ([\d.]+) GiB of disk .*? with the default ([\d.]+) GiB swap '
                  r'\(([\d.]+) GiB with none\)\. A smaller disk .*? down to about '
                  r'([\d.]+) GiB with no swap', text)
    if not m:
        die('%s: no "about N GiB of disk … default N GiB swap (N GiB with none). A smaller '
            'disk … down to about N GiB with no swap"' % rel(path))
    said = (m.group(1), m.group(3))
    for mb, gib in zip(need, said):
        if '%.1f' % (mb / 1024.0) != '%.1f' % float(gib):
            die('%s: says %s GiB where kinstall-core needs %d MiB (%.1f GiB)'
                % (rel(path), gib, mb, mb / 1024.0))
    if float(m.group(2)) * 1024 != swap_mb:
        die('%s: says a %s GiB swap where kinstall-core defaults to %d MiB'
            % (rel(path), m.group(2), swap_mb))

    def gib(mb):
        return unit('%d GiB' % -(-mb // 1024))

    def gb(mb):
        return unit('%d GB' % -(-(mb << 20) // 10 ** 9))

    return {'DISK': gib(need[0]), 'DISK_GB': gb(need[0]),
            'DISK_NOSWAP': gib(need[1]), 'DISK_NOSWAP_GB': gb(need[1]),
            'SWAP': unit('%s GiB' % m.group(2)), 'DISK_ONE': unit('%s GiB' % m.group(4))}


def book_chapters():
    text = read(os.path.join(BOOK, 'README.md'))
    m = re.search(r'^## Contents\n(.*?)^## ', text, re.S | re.M)
    n = len(re.findall(r'^\d+\. \[', m.group(1), re.M)) if m else 0
    if not n:
        die('docs/kdos/README.md: no numbered chapters under ## Contents')
    return n


def word(n):
    return WORDS[n] if n < len(WORDS) else '{:,}'.format(n)


def facts(schemes, default):
    osr = os_release()
    version = osr['VERSION_ID']
    tag = 'v' + version
    ports = len(glob.glob(os.path.join(ROOT, 'ports', 'core', '*', '*', 'kpkgbuild')))
    own = sum(len(glob.glob(os.path.join(ROOT, 'src', a, '*', 'kpkgbuild')))
              for a in ('system', 'art', 'desktop', 'daemons'))
    lic = own_licences()
    whole = sorted((n, spdx) for spdx, names in lic.items()
                   if 'MIT' not in re.findall(r'[\w.+-]+', spdx) for n in names)
    mixed = sorted([n for spdx, names in lic.items()
                    if 'MIT' in re.findall(r'[\w.+-]+', spdx) for n in names]
                   + bootstrap_mixed())
    if not whole or not mixed:
        die('src/*/*/kpkgbuild: site/pages/build.md names KDOS programs under another licence '
            'and programs with other code beside MIT, and this tree has %d and %d: '
            'change its Licence words' % (len(whole), len(mixed)))
    limits = licence_limits()
    empty = [k for k in LIMIT_KINDS if not limits[k]]
    if empty:
        die('ports/base: site/pages/specs.md and press.md name the ISO\'s ports whose licences '
            'limit passing it on, and this ISO has none of kind %s: change their words'
            % and_list(empty))
    kf = version_of('kcoreaddons')
    sources, dev_disk = build_disk()
    names = [s['title'] for s in schemes]
    f = {
        'VERSION': version,
        'TAG': tag,
        'PRETTY_NAME': osr['PRETTY_NAME'],
        'ISO': 'kdos-%s.iso' % tag,
        'RELEASE_URL': '%s/releases/tag/%s' % (REPO, tag),
        'DOWNLOAD': '%s/releases/download/%s' % (REPO, tag),
        'REPO': REPO,
        'ISSUES': REPO + '/issues',
        'SITE_URL': CANONICAL,
        'PORTS': '{:,}'.format(ports + own),
        'OWN': str(own),
        'AUTHOR': author(),
        'SHELVES': str(len(lines_of(os.path.join(ROOT, 'ports', 'shelves')))),
        'APPS': str(catalogue_apps()),
        'GROUPS': str(sum(1 for l in lines_of(os.path.join(ROOT, 'ports', 'groups'))
                          if l.split()[0] == 'group')),
        'LIBS': str(len(glob.glob(os.path.join(ROOT, 'src', 'libs', 'libk*', '')))),
        'CHAPTERS': word(book_chapters()),
        'PARTS': word(book_parts()),
        'PLASMA': version_of('plasma-workspace'),
        'KF': '.'.join(kf.split('.')[:2]),
        'GEAR': version_of('dolphin'),
        'QT': version_of('qt6-qtbase'),
        'LINUX': version_of('linux'),
        'MUSL': version_of('musl'),
        'SYSVINIT': version_of('sysvinit'),
        'FIREFOX': version_of('firefox-esr'),
        'ISO_LIMIT': iso_limit(),
        'KEYID': release_key_id(),
        'SOURCES_GB': sources,
        'DEV_DISK': dev_disk,
        'ACCENTS': word(len(schemes)),
        'ACCENTS_TITLE': word(len(schemes)).capitalize(),
        'ACCENT_NAMES': and_list(names),
        'DEFAULT_ACCENT': default.capitalize(),
        'LICENCE_OTHER': and_list(['`%s` (%s)' % w for w in whole]),
        'LICENCE_OTHER_N': word(len(whole)),
        'LICENCE_MIXED': and_list(['`%s`' % n for n in mixed]),
        'LIMIT_SALE': and_list(['`%s`' % n for n in limits['sale']]),
        'LIMIT_BINARY': and_list(['`%s`' % n for n in limits['binary']]),
        'LIMIT_OTHER': and_list(['`%s`' % n for n in limits['other']]),
    }
    f.update(release_disk())
    return f


def substitute(text, values, where):
    def one(m):
        key = m.group(1)
        if key not in values:
            die('%s: {{%s}} is not a fact or slot this script knows' % (where, key))
        return values[key]
    return re.sub(r'\{\{\s*([A-Za-z_][A-Za-z0-9_]*)\s*\}\}', one, text)


# ── the manifests and the pictures ───────────────────────────────────────

def read_tsv(path):
    rows = [l.split('\t') for l in read(path).splitlines() if l.strip()]
    if not rows:
        die('%s: empty' % rel(path))
    head = rows[0]
    out = []
    for n, r in enumerate(rows[1:], 2):
        if len(r) != len(head):
            die('%s:%d: %d fields, the header has %d' % (rel(path), n, len(r), len(head)))
        out.append(dict(zip(head, r)))
    return out


def image_size(path):
    """(width, height) of a PNG or WebP, from its header."""
    with open(path, 'rb') as f:
        head = f.read(64)
    if head[:8] == b'\x89PNG\r\n\x1a\n':
        return struct.unpack('>II', head[16:24])
    if head[:4] == b'RIFF' and head[8:12] == b'WEBP':
        kind = head[12:16]
        if kind == b'VP8X':
            w = int.from_bytes(head[24:27], 'little') + 1
            h = int.from_bytes(head[27:30], 'little') + 1
            return w, h
        if kind == b'VP8 ':
            w, h = struct.unpack('<HH', head[26:30])
            return w & 0x3fff, h & 0x3fff
        if kind == b'VP8L':
            b = int.from_bytes(head[21:25], 'little')
            return (b & 0x3fff) + 1, ((b >> 14) & 0x3fff) + 1
    die('%s: not a PNG or WebP this script can measure' % rel(path))


def image_animated(path):
    """Whether a WebP is an animation: its VP8X header's animation flag."""
    with open(path, 'rb') as f:
        head = f.read(21)
    return head[:4] == b'RIFF' and head[8:16] == b'WEBPVP8X' and bool(head[20] & 0x02)


class Assets:
    def __init__(self):
        self.art = {r['file']: r for r in read_tsv(os.path.join(ASSETS, 'art', 'art.tsv'))}
        rows = read_tsv(os.path.join(ASSETS, 'shots', 'shots.tsv'))
        self.shot_order = [r['file'][:-len('.webp')] for r in rows]
        self.shots = {r['file'][:-len('.webp')]: r for r in rows}
        self.sizes = {}

    def size(self, relpath):
        if relpath not in self.sizes:
            path = os.path.join(ASSETS, relpath)
            if not os.path.isfile(path):
                die('site/assets/%s: no such file' % relpath)
            self.sizes[relpath] = image_size(path)
        return self.sizes[relpath]

    def animated(self, relpath):
        self.size(relpath)
        return image_animated(os.path.join(ASSETS, relpath))

    def art_alt(self, name):
        if name not in self.art:
            die('site/assets/art/%s: not in art.tsv' % name)
        return self.art[name]['alt']

    def shot(self, name):
        if name not in self.shots:
            die('shot %s: not in site/assets/shots/shots.tsv' % name)
        return self.shots[name]


# ── headings and ids, as GitHub gives them ───────────────────────────────

LINK_RE = re.compile(r'(!?)\[((?:[^\[\]]|\[[^\]]*\])*)\]\(([^()\s]+)\)')
CODE_RE = re.compile(r'(`+)(.+?)(?<!`)\1(?!`)')
FENCE_RE = re.compile(r'^\s*(```|~~~)')
HEAD_RE = re.compile(r'^(#{1,6})\s+(.*?)\s*#*\s*$')


def plain(md):
    md = LINK_RE.sub(lambda m: m.group(2), md)
    return md.replace('`', '').replace('**', '').replace('*', '')


def anchor(text):
    """The id GitHub gives a heading; kdos-doc's mkbook.py and
    testing/anchorcheck.py use the same rule."""
    s = plain(text).strip().lower()
    s = re.sub(r'[^\w\- ]', '', s)
    return s.replace(' ', '-')


class Ids:
    def __init__(self):
        self.seen = {}

    def take(self, text):
        a = anchor(text)
        n = self.seen.get(a, 0)
        self.seen[a] = n + 1
        return a if not n else '%s-%d' % (a, n)


_page_ids = {}


def page_ids(path):
    """Every heading id of a Markdown page, and its explicit <a id> anchors."""
    if path not in _page_ids:
        _page_ids[path] = md_ids(read(path))
    return _page_ids[path]


# ── links ────────────────────────────────────────────────────────────────

def kfs_page(page):
    """The HTML file kfsrender.py writes for PAGE of docs/kfs: kfsgen.py's
    Page id, its directory and stem joined, a part's intro.md its directory
    alone. The two rules must agree, and build_site holds every such link
    against DIR/kfs when the book is there."""
    d, f = os.path.split(page)
    stem = f[:-3]
    s = (stem if not d else d if stem == 'intro' else d + '-' + stem)
    s = re.sub(r'[^A-Za-z0-9_.-]+', '-', s).strip('-')
    return 'index.html' if not d and stem == 'README' else s + '.html'


def page_href(base, slug):
    """A page of the site from a page BASE below the root: its directory."""
    return (base + slug + '/') if slug else (base or './')


class Linker:
    """A target as one output needs it. Files are checked here; a #id of a
    page of the site is left in Site.checks until every page is rendered,
    then held against the ids the pages and README.md came out with."""

    def __init__(self, site, page, fmt, base=''):
        self.site, self.page, self.fmt, self.base = site, page, fmt, base

    def where(self):
        return self.page.where if self.page else 'site/menu.md'

    def __call__(self, target):
        path, _, frag = target.partition('#')
        hashed = ('#' + frag) if frag else ''
        if target.startswith('#'):
            if self.page is None:
                die('%s: link %s: a #id names no page' % (self.where(), target))
            self.site.check(self.where(), target,
                            None if self.fmt == 'readme' else self.page.slug, frag)
            return target
        if re.match(r'(https?|mailto):', target):
            return target
        if path.startswith('page:'):
            slug = path[len('page:'):].strip('/')
            if slug not in self.site.pages:
                die('%s: link %s: no page of site/ is /%s' % (self.where(), target, slug))
            p = self.site.pages[slug]
            if self.fmt == 'readme':
                if not p.readme:
                    if frag:
                        self.site.check(self.where(), target, slug, frag)
                    return p.url + hashed
                if not frag:
                    if not slug:
                        return CANONICAL
                    frag = anchor(p.heading)
                self.site.check(self.where(), target, None, frag)
                return '#' + frag
            if frag:
                self.site.check(self.where(), target, slug, frag)
                if self.page is not None and slug == self.page.slug:
                    return hashed
            return page_href(self.base, slug) + hashed
        if path.startswith('book:'):
            page = path[len('book:'):] or 'README.md'
            src = os.path.join(BOOK, page)
            if not page.endswith('.md') or not os.path.isfile(src):
                die('%s: link %s: docs/kdos/%s is not a page of the book'
                    % (self.where(), target, page))
            if frag and frag not in page_ids(src):
                die('%s: link %s: docs/kdos/%s has no heading #%s'
                    % (self.where(), target, page, frag))
            if self.fmt == 'readme':
                return 'docs/kdos/' + page + hashed
            out = '' if page == 'README.md' else page[:-3] + '.html'
            return self.base + 'book/' + out + hashed
        if path in ('kfs:', 'kfs:kfs.pdf'):
            # The rendered book, from either output: docs/kfs on GitHub has
            # no package pages, since they are made from the recipes when
            # the book is rendered, and no PDF.
            if frag:
                die('%s: link %s: KDOS from Scratch is linked at its contents only'
                    % (self.where(), target))
            out = 'kfs/' + ('kfs.pdf' if path == 'kfs:kfs.pdf' else '')
            return (CANONICAL + out) if self.fmt == 'readme' else self.base + out
        if path.startswith('kfs:'):
            # A hand-written page of the book: on the site, the file
            # kfsrender.py writes for it, named by kfsgen.py's page id;
            # README.md links its source in docs/kfs.
            page = path[len('kfs:'):]
            if frag or not page.endswith('.md') or \
                    not os.path.isfile(os.path.join(KFS, page)):
                die('%s: link %s: docs/kfs/%s is not a page of KDOS from Scratch, linked '
                    'whole' % (self.where(), target, page))
            if self.fmt == 'readme':
                return 'docs/kfs/' + page
            out = 'kfs/' + kfs_page(page)
            self.site.kfs_links.add(out)
            return self.base + out
        if path.startswith('repo:'):
            p = path[len('repo:'):]
            full = os.path.join(ROOT, p)
            if not os.path.exists(full):
                die('%s: link %s: %s does not exist' % (self.where(), target, p))
            if self.fmt == 'readme':
                return p + hashed
            return (TREE if os.path.isdir(full) else BLOB) + p + hashed
        if path.startswith('asset:'):
            p = path[len('asset:'):]
            if not os.path.isfile(os.path.join(ASSETS, p)):
                die('%s: link %s: site/assets/%s does not exist' % (self.where(), target, p))
            return ('site/assets/' if self.fmt == 'readme' else self.base + 'assets/') + p + hashed
        die('%s: link %s: a target is #id, page:, http(s):, mailto:, book:, kfs:, repo: '
            'or asset:' % (self.where(), target))


NOWRAP_CODE = 28


def esc(s):
    """Text for HTML, an attribute value in double quotes included."""
    return html.escape(s, quote=False).replace('"', '&quot;')


def inline_html(text, link, nowrap=False):
    """Inline Markdown as HTML: code spans, links and images, bold, em; with
    NOWRAP, code spans that keep their words whole, for the site."""
    stash = []

    def keep(s):
        stash.append(s)
        return '\x00%d\x00' % (len(stash) - 1)

    # A browser breaks a line after a hyphen, which splits `kdos-doc` into
    # two words that read as two commands. A short span is kept on one line
    # whole, and a longer one breaks only at its spaces: NOWRAP_CODE
    # characters of code fit a 360-pixel screen.
    def code(m):
        body = m.group(2)
        if len(body) > 2 and body[0] == ' ' and body[-1] == ' ':
            body = body[1:-1]
        if not nowrap:
            return keep('<code>%s</code>' % esc(body))
        if len(body) <= NOWRAP_CODE:
            return keep('<code class="nw">%s</code>' % esc(body))
        words = re.split(r'(\s+)', body)
        return keep('<code>%s</code>' % ''.join(
            '<span class="nw">%s</span>' % esc(w) if '-' in w and len(w) <= NOWRAP_CODE
            else esc(w) for w in words))

    def emph(s):
        s = re.sub(r'\*\*(.+?)\*\*', r'<strong>\1</strong>', s)
        return re.sub(r'(?<![\w*])\*(?=\S)(.+?)(?<=\S)\*(?![\w*])', r'<em>\1</em>', s)

    def anchor_tag(m):
        bang, label, target = m.group(1), m.group(2), html.unescape(m.group(3))
        url = esc(link(target))
        if bang:
            return keep('<img src="%s" alt="%s">' % (url, label))
        ext = ' rel="noopener"' if url.startswith('http') else ''
        return keep('<a href="%s"%s>%s</a>' % (url, ext, emph(label)))

    text = CODE_RE.sub(code, text)
    text = esc(text)
    text = LINK_RE.sub(anchor_tag, text)
    text = emph(text)
    while '\x00' in text:
        text = re.sub(r'\x00(\d+)\x00', lambda m: stash[int(m.group(1))], text)
    return text


def inline_md(text, link):
    """Inline Markdown as README Markdown: the same text, targets mapped."""
    stash = []

    def keep(m):
        stash.append(m.group(0))
        return '\x00%d\x00' % (len(stash) - 1)

    text = CODE_RE.sub(keep, text)
    text = LINK_RE.sub(lambda m: '%s[%s](%s)' % (m.group(1), m.group(2), link(m.group(3))),
                       text)
    return re.sub(r'\x00(\d+)\x00', lambda m: stash[int(m.group(1))], text)


# ── blocks ───────────────────────────────────────────────────────────────

LIST_RE = re.compile(r'^(\s*)([-*]|\d+\.)\s+(.*)$')
TABLE_SEP_RE = re.compile(r'^\|?\s*:?-{3,}:?\s*(\|\s*:?-{3,}:?\s*)*\|?\s*$')
DIRECTIVES = ('hero', 'badges', 'facts', 'terminal', 'gallery', 'accents', 'cards',
              'steps', 'note', 'html', 'readme', 'js', 'tiles', 'books', 'strip',
              'actions', 'latest', 'news', 'contents', 'figure', 'artkit')
ACCENT_KEYS = ('default-shot', 'default-caption', 'crt-shot')
HERO_KEYS = ('subtitle', 'pitch', 'button', 'note', 'default-shot')


def cells(line):
    line = line.strip()
    if line.startswith('|'):
        line = line[1:]
    if line.endswith('|') and not line.endswith('\\|'):
        line = line[:-1]
    return [c.strip().replace('\\|', '|') for c in re.split(r'(?<!\\)\|', line)]


def starts_block(line):
    return (line.startswith('#') or line.startswith('```') or line.startswith(':::')
            or line.startswith('|') or LIST_RE.match(line) is not None
            or line.startswith('<!--'))


def parse(lines, where):
    """[(kind, …)] for a run of Markdown lines."""
    out, i = [], 0
    while i < len(lines):
        line = lines[i]
        if not line.strip():
            i += 1
        elif line.startswith('<!--'):
            while '-->' not in lines[i]:
                i += 1
                if i == len(lines):
                    die('%s: a comment is never closed' % where)
            i += 1
        elif line.startswith(':::'):
            words = line[3:].split()
            if not words or words[0] not in DIRECTIVES:
                die('%s: `%s` is not a directive (%s, include)'
                    % (where, line, ', '.join(DIRECTIVES)))
            # html and readme may hold directives of other kinds, one level
            # deep; no other directive holds one.
            j, depth = i + 1, 0
            while j < len(lines) and (depth or lines[j].strip() != ':::'):
                if lines[j].strip() == ':::':
                    depth -= 1
                elif lines[j].startswith(':::'):
                    inner = lines[j][3:].split()[:1]
                    if words[0] not in ('html', 'readme') or depth or \
                            inner and inner[0] in ('html', 'readme'):
                        die('%s: ::: %s holds another directive' % (where, words[0]))
                    depth += 1
                j += 1
            if j == len(lines):
                die('%s: ::: %s is never closed' % (where, words[0]))
            out.append(('directive', words[0], lines[i + 1:j]))
            i = j + 1
        elif line.startswith('```'):
            lang = line[3:].strip()
            j = i + 1
            while j < len(lines) and not lines[j].startswith('```'):
                j += 1
            if j == len(lines):
                die('%s: a code block is never closed' % where)
            out.append(('code', lang, '\n'.join(lines[i + 1:j])))
            i = j + 1
        elif HEAD_RE.match(line) and line.startswith('#'):
            m = HEAD_RE.match(line)
            out.append(('heading', len(m.group(1)), m.group(2)))
            i += 1
        elif line.startswith('|') and i + 1 < len(lines) and TABLE_SEP_RE.match(lines[i + 1]):
            head = cells(line)
            j, rows = i + 2, []
            while j < len(lines) and lines[j].startswith('|'):
                row = cells(lines[j])
                if len(row) != len(head):
                    die('%s: a table row has %d cells, its header %d' % (where, len(row), len(head)))
                rows.append(row)
                j += 1
            out.append(('table', head, rows))
            i = j
        elif LIST_RE.match(line):
            ordered = LIST_RE.match(line).group(2)[0].isdigit()
            items = []
            while i < len(lines):
                m = LIST_RE.match(lines[i])
                if m and m.group(2)[0].isdigit() == ordered:
                    items.append(m.group(3))
                elif lines[i].startswith('  ') and lines[i].strip() and items:
                    items[-1] += ' ' + lines[i].strip()
                else:
                    break
                i += 1
            out.append(('list', ordered, items))
        else:
            para = []
            while i < len(lines) and lines[i].strip() and (not para or not starts_block(lines[i])):
                para.append(lines[i].strip())
                i += 1
            out.append(('para', ' '.join(para)))
    return out


def keyvals(body, allowed, where):
    out = []
    for line in body:
        if not line.strip():
            continue
        m = re.match(r'([a-z-]+):\s*(.*)$', line.strip())
        if not m or m.group(1) not in allowed:
            die('%s: `%s` is not one of %s' % (where, line.strip(), ', '.join(allowed)))
        out.append((m.group(1), m.group(2)))
    return out


def buttons_of(kv):
    """[(label, target)] for the `button: Label | target` lines of KV."""
    out = []
    for k, v in kv:
        if k == 'button':
            label, bar, target = v.partition('|')
            if not bar or not label.strip() or not target.strip():
                die('button: `%s` is not `Label | target`' % v)
            out.append((label.strip(), target.strip()))
    return out


def split_titled(blocks, where, icon=False):
    """[(title, icon, [blocks])] for a body of `### Title` runs."""
    out = []
    for b in blocks:
        if b[0] == 'heading' and b[1] == 3:
            out.append([b[2], None, []])
        elif not out:
            die('%s: text before the first ### heading' % where)
        elif icon and b[0] == 'para' and b[1].startswith('icon:') and not out[-1][2]:
            name, _, rest = b[1][len('icon:'):].strip().partition(' ')
            out[-1][1] = name
            if rest.strip():
                out[-1][2].append(('para', rest.strip()))
        else:
            out[-1][2].append(b)
    if not out:
        die('%s: no ### headings' % where)
    return out


def titled_keys(body, keys, where):
    """[(title, {key: value}, [(key, value)], text)] for a body of `### Title`
    runs, each opening with `key: value` lines and then its text."""
    out = []
    for line in body:
        s = line.strip()
        if s.startswith('### '):
            out.append([s[4:].strip(), {}, [], []])
            continue
        if not s:
            continue
        if not out:
            die('%s: text before the first ### heading' % where)
        m = re.match(r'([a-z-]+):\s*(.*)$', s)
        if m and m.group(1) in keys and not out[-1][3]:
            out[-1][1][m.group(1)] = m.group(2)
            out[-1][2].append((m.group(1), m.group(2)))
        else:
            out[-1][3].append(s)
    if not out:
        die('%s: no ### headings' % where)
    return [(t, d, kv, ' '.join(text)) for t, d, kv, text in out]


# ── include ──────────────────────────────────────────────────────────────

INCLUDE_KEYS = ('file', 'section', 'shift')


def include_lines(body, where):
    """The Markdown ::: include brings in: FILE whole, or the run under its
    heading SECTION without that heading, every heading SHIFT levels down
    (one when it is not given), and each link the file makes relative to
    itself turned into the book:, kfs: or repo: target it names."""
    kv = dict(keyvals(body, INCLUDE_KEYS, where + ' ::: include'))
    name = kv.get('file', '').strip()
    src = os.path.normpath(os.path.join(ROOT, name))
    if not name or not src.startswith(ROOT + os.sep) or not os.path.isfile(src):
        die('%s: ::: include: file: %s is not a file of the checkout' % (where, name or '(none)'))
    shift = kv.get('shift', '1').strip()
    if not shift.isdigit():
        die('%s: ::: include: shift: %s is not a number' % (where, shift))
    shift = int(shift)
    lines = read(src).split('\n')
    if kv.get('section'):
        want, fence, start, level = kv['section'].strip(), False, None, 0
        for n, line in enumerate(lines):
            if FENCE_RE.match(line):
                fence = not fence
            m = None if fence else HEAD_RE.match(line)
            if not m:
                continue
            if start is None and plain(m.group(2)).strip() == want:
                start, level = n + 1, len(m.group(1))
            elif start is not None and len(m.group(1)) <= level:
                lines = lines[start:n]
                break
        else:
            if start is None:
                die('%s: ::: include: %s has no heading `%s`' % (where, name, want))
            lines = lines[start:]
    kdos_dir, kfs_dir = BOOK, os.path.join(ROOT, 'docs', 'kfs')

    def target(t):
        if re.match(r'[a-z]+:', t):
            return t
        path, _, frag = t.partition('#')
        full = os.path.normpath(os.path.join(os.path.dirname(src), path)) if path else src
        hashed = ('#' + frag) if frag else ''
        if full.startswith(kdos_dir + os.sep):
            return 'book:' + os.path.relpath(full, kdos_dir) + hashed
        if full == os.path.join(kfs_dir, 'README.md') and not frag:
            return 'kfs:'
        return 'repo:' + os.path.relpath(full, ROOT) + hashed

    out, fence = [], False
    for line in lines:
        if FENCE_RE.match(line):
            fence = not fence
        elif not fence:
            m = HEAD_RE.match(line)
            if m and line.startswith('#'):
                line = '#' * min(6, len(m.group(1)) + shift) + ' ' + m.group(2)
            line = LINK_RE.sub(lambda m: '%s[%s](%s)' % (m.group(1), m.group(2),
                                                         target(m.group(3))), line)
        out.append(line)
    return out


def expand_includes(lines, where):
    out, i = [], 0
    while i < len(lines):
        if lines[i].strip() == '::: include':
            j = i + 1
            while j < len(lines) and lines[j].strip() != ':::':
                j += 1
            if j == len(lines):
                die('%s: ::: include is never closed' % where)
            out.extend(include_lines(lines[i + 1:j], where))
            i = j + 1
        else:
            out.append(lines[i])
            i += 1
    return out


# ── the pages ────────────────────────────────────────────────────────────

FRONT_KEYS = ('title', 'description', 'readme', 'date', 'icon')
# Directories of the deployed site that are not pages of site/.
RESERVED = ('assets', 'book', 'kfs', '404', 'index')
MONTHS = ('January February March April May June July August September October '
          'November December').split()


def long_date(d):
    y, m, day = (int(x) for x in d.split('-'))
    return '%d %s %d' % (day, MONTHS[m - 1], y)


class Page:
    """One Markdown file of site/: home.md is the root, pages/NAME.md is
    /NAME/, news/TAG.md is /news/TAG/."""

    def __init__(self, site, path, slug):
        self.site, self.path, self.slug = site, path, slug
        self.where = rel(path)
        self.assets, self.values = site.assets, site.values
        self.schemes, self.default, self.pairs = site.schemes, site.default, site.pairs
        self.kind = 'home' if not slug else ('news' if slug.startswith('news/') else 'page')
        text = re.sub(r'^<!--.*?-->[ \t]*$', '', read(path), flags=re.S | re.M)
        text = substitute(text, self.values, self.where)
        lines = text.split('\n')
        self.meta = {}
        if lines and lines[0].strip() == '---':
            if '---' not in lines[1:]:
                die('%s: the front matter is never closed' % self.where)
            end = lines.index('---', 1)
            for line in lines[1:end]:
                if not line.strip():
                    continue
                k, sep, v = line.partition(':')
                if not sep or k.strip() not in FRONT_KEYS:
                    die('%s: front matter `%s` is not one of %s'
                        % (self.where, line.strip(), ', '.join(FRONT_KEYS)))
                self.meta[k.strip()] = v.strip()
            lines = lines[end + 1:]
        for key in ('title', 'description'):
            if not self.meta.get(key):
                die('%s: the front matter has no %s' % (self.where, key))
        self.readme = 0
        if 'readme' in self.meta:
            if not re.fullmatch(r'[1-9]\d*', self.meta['readme']):
                die('%s: readme: %s is not a position from 1' % (self.where, self.meta['readme']))
            self.readme = int(self.meta['readme'])
        self.date = self.meta.get('date')
        if self.kind == 'news':
            if not self.date or not re.fullmatch(r'\d{4}-(0[1-9]|1[0-2])-(0[1-9]|[12]\d|3[01])',
                                                 self.date):
                die('%s: a release page needs date: YYYY-MM-DD' % self.where)
        elif self.date:
            die('%s: only a page of site/news has a date' % self.where)
        self.icon = self.meta.get('icon')
        if self.icon:
            self.assets.size('art/pixel-%s.png' % self.icon)
        self.blocks = parse(expand_includes(lines, self.where), self.where)
        self.depth = slug.count('/') + 1 if slug else 0
        self.base = '../' * self.depth
        self.url = CANONICAL + (slug + '/' if slug else '')
        h1 = [b for b in self.walk('html') if b[0] == 'heading' and b[1] == 1]
        if self.kind == 'home':
            if h1:
                die('%s: the hero is the homepage\'s heading; it has no # heading' % self.where)
            self.heading = 'KDOS'
        else:
            if len(h1) != 1 or self.blocks[0] != h1[0]:
                die('%s: a page opens with its one # heading' % self.where)
            self.heading = plain(h1[0][2]).strip()

    def walk(self, fmt):
        """Every block in document order, format-only directives opened for
        FMT, other directives' bodies parsed."""
        for b in self.blocks:
            if b[0] == 'directive' and b[1] in ('html', 'readme'):
                if b[1] == fmt:
                    yield from parse(b[2], self.where + ' ::: ' + b[1])
            else:
                yield b

    def directives(self, name):
        return [b[2] for b in self.blocks if b[0] == 'directive' and b[1] == name]

    def gallery_groups(self, body):
        groups = []
        for line in body:
            if not line.strip() or line.startswith(('colour:', 'focus:')):
                continue
            if line.startswith('group:'):
                groups.append((line[len('group:'):].strip(), []))
            elif not groups:
                die('%s: ::: gallery: shots before the first group:' % self.where)
            else:
                for name in line.split():
                    self.assets.shot(name)
                    groups[-1][1].append(name)
        return groups

    def colour_shots(self):
        """The shots a gallery's `colour:` lines name, each one it shows."""
        out = set()
        for body in self.directives('gallery'):
            shown = {n for _, names in self.gallery_groups(body) for n in names}
            for line in body:
                if line.startswith('colour:'):
                    for name in line[len('colour:'):].split():
                        if name not in shown:
                            die('%s: ::: gallery: colour: names %s, which it does not show'
                                % (self.where, name))
                        out.add(name)
        return out

    def focus_shots(self):
        """{shot: (x, y, zoom)} from every gallery's and strip's `focus:`
        lines, each naming a shot its directive shows."""
        out = {}
        for kind in ('gallery', 'strip'):
            for body in self.directives(kind):
                if kind == 'gallery':
                    shown = {n for _, names in self.gallery_groups(body) for n in names}
                else:
                    shown = set(self.strip_shots(body)[1])
                for line in body:
                    if not line.startswith('focus:'):
                        continue
                    f = line[len('focus:'):].split()
                    try:
                        x, y, z = float(f[1]), float(f[2]), float(f[3])
                    except (IndexError, ValueError):
                        f = None
                    if not f or len(f) != 4 or not (0 <= x <= 100 and 0 <= y <= 100
                                                    and 1 < z <= 4):
                        die('%s: ::: %s: focus: wants NAME X Y ZOOM, X and Y from 0 to '
                            '100 and ZOOM over 1 and at most 4: %s' % (self.where, kind, line))
                    if f[0] not in shown:
                        die('%s: ::: %s: focus: names %s, which it does not show'
                            % (self.where, kind, f[0]))
                    out[f[0]] = (x, y, z)
        return out

    def shots_of(self, body, default_shot, where):
        """{accent: shot}: each accent's own accent-<name> picture, and
        DEFAULT_SHOT for the default accent when it has none."""
        out = {}
        for s in self.schemes:
            name = 'accent-' + s['name']
            if name in self.assets.shots:
                out[s['name']] = name
            elif s['name'] == self.default and default_shot:
                out[s['name']] = default_shot
            else:
                die('%s: %s: no shot of the %s accent, and no default-shot: for it'
                    % (self.where, where, s['name']))
            self.assets.shot(out[s['name']])
        return out

    def accent_shots(self, body):
        opts = dict(keyvals(body, ACCENT_KEYS, '::: accents'))
        out = self.shots_of(body, opts.get('default-shot'), '::: accents')
        if opts.get('crt-shot'):
            self.assets.shot(opts['crt-shot'])
            out['crt'] = opts['crt-shot']
        return out

    def hero_shots(self, body):
        opts = dict(keyvals(body, HERO_KEYS, '::: hero'))
        return self.shots_of(body, opts.get('default-shot'), '::: hero')

    def accent_caption(self, body):
        """The words under the default accent's picture: default-caption:, or
        that shot's own caption when there is none."""
        opts = dict(keyvals(body, ACCENT_KEYS, '::: accents'))
        return opts.get('default-caption') or \
            self.assets.shot(self.accent_shots(body)[self.default])['caption']

    def strip_shots(self, body):
        kv, names = [], []
        for line in body:
            if re.match(r'\s*link:', line):
                kv.append(line)
            elif line.startswith('focus:'):
                continue
            else:
                names.extend(line.split())
        link = dict(keyvals(kv, ('link',), '::: strip')).get('link')
        if not link or not names:
            die('%s: ::: strip: needs link: and the names of its shots' % self.where)
        for n in names:
            self.assets.shot(n)
        return link, names

    def figure_of(self, body):
        names = [l.strip() for l in body if l.strip() and not l.strip().startswith('caption:')]
        caps = [l.strip()[len('caption:'):].strip() for l in body
                if l.strip().startswith('caption:')]
        if len(names) != 1:
            die('%s: ::: figure: names one shot' % self.where)
        s = self.assets.shot(names[0])
        return names[0], caps[0] if caps else s['caption']

    def shown(self):
        """Every shot this page shows."""
        out = set()
        for body in self.directives('gallery'):
            for _, names in self.gallery_groups(body):
                out.update(names)
        for body in self.directives('accents'):
            out.update(self.accent_shots(body).values())
        for body in self.directives('hero'):
            out.update(self.hero_shots(body).values())
        for body in self.directives('strip'):
            out.update(self.strip_shots(body)[1])
        for body in self.directives('figure'):
            out.add(self.figure_of(body)[0])
        return out


def read_menu(values):
    """site/menu.md: [(label, [(text, target)])], one group per `## Label`."""
    where = rel(MENU)
    text = re.sub(r'<!--.*?-->', '', read(MENU), flags=re.S)
    groups = []
    for line in substitute(text, values, where).split('\n'):
        s = line.strip()
        if not s:
            continue
        if s.startswith('## '):
            groups.append((s[3:].strip(), []))
            continue
        m = re.match(r'-\s+\[([^\]]+)\]\(([^()\s]+)\)$', s)
        if not m or not groups:
            die('%s: `%s` is not `## Label` or `- [Text](target)` under one' % (where, s))
        groups[-1][1].append((m.group(1), m.group(2)))
    if not groups or any(not links for _, links in groups):
        die('%s: no groups, or a group with no links' % where)
    return groups


class Site:
    """Every page of site/, the menu, and the links left to check once all
    are rendered."""

    def __init__(self, values, assets, schemes, default, pairs):
        self.values, self.assets = values, assets
        self.schemes, self.default, self.pairs = schemes, default, pairs
        self.checks = []
        self.kfs_links = set()
        self.pages = {'': Page(self, HOME, '')}
        for path in sorted(glob.glob(os.path.join(PAGES, '*.md'))):
            name = os.path.basename(path)[:-3]
            if not re.fullmatch(r'[a-z0-9][a-z0-9-]*', name) or name in RESERVED:
                die('%s: not a page name (lower case, digits and hyphens, and not %s)'
                    % (rel(path), ', '.join(RESERVED)))
            self.pages[name] = Page(self, path, name)
        for path in sorted(glob.glob(os.path.join(NEWS, '*.md'))):
            name = os.path.basename(path)[:-3]
            if not re.fullmatch(r'v\d+(\.\d+)*', name):
                die('%s: a release page is named by its tag, vN.N' % rel(path))
            self.pages['news/' + name] = Page(self, path, 'news/' + name)
        if self.news() and 'news' not in self.pages:
            die('site/news has releases but there is no site/pages/news.md to list them')
        self.readme = sorted((p for p in self.pages.values() if p.readme), key=lambda p: p.readme)
        if not self.readme or self.readme[0].slug != '' or \
                len({p.readme for p in self.readme}) != len(self.readme):
            die('site/: the front matter readme: positions are not distinct, or the '
                'homepage is not first')
        self.menu = read_menu(values)
        missing = [n for n in assets.shot_order
                   if not any(n in p.shown() for p in self.pages.values())]
        if missing:
            die('site/: shots.tsv lists pictures no page shows: ' + ', '.join(missing))

    def news(self):
        """The release pages, newest first."""
        return sorted((p for p in self.pages.values() if p.kind == 'news'),
                      key=lambda p: (p.date, [int(x) for x in p.slug[6:].split('.')]),
                      reverse=True)

    def check(self, where, target, slug, frag):
        """SLUG None is README.md."""
        self.checks.append((where, target, slug, frag))

    def verify(self, ids, readme_ids):
        bad = set()
        for where, target, slug, frag in self.checks:
            have = readme_ids if slug is None else ids[slug]
            if frag not in have:
                bad.add('%s: link %s: %s has no heading #%s'
                        % (where, target, 'README.md' if slug is None else
                           '/%s/' % slug if slug else 'the homepage', frag))
        if bad:
            die('\n  '.join(['links to headings that do not exist:'] + sorted(bad)))


def md_ids(text):
    """Every heading id GitHub gives a Markdown text, and its <a id> anchors."""
    ids, fence, out = Ids(), False, set()
    for line in text.split('\n'):
        if FENCE_RE.match(line):
            fence = not fence
            continue
        m = None if fence else HEAD_RE.match(line)
        if m and line.startswith('#'):
            out.add(ids.take(m.group(2)))
    out.update(re.findall(r'<a\s+(?:id|name)="([^"]+)"', text))
    return out


CONTENTS_ITEM_RE = re.compile(r'(\d+)\.\s+|-\s+')
CONTENTS_LINK_RE = re.compile(r'\[(.+?)\]\(([^)\s]+)\)(?::\s*(.*))?$')
GENERATED_RE = re.compile(r'Chapters (\d+)–(\d+), the generated package chapters')


def book_stats(which):
    """(parts, chapters, contents) of the KDOS book (WHICH kdos) or KDOS
    from Scratch (kfs), from its README's ## Contents. Contents is a list of
    parts, each {title, target, chapters, generated}: chapters a list of
    (number or None, title, target or None, text), an item read with every
    indented line that continues it, and generated the (first, last)
    numbers of the package chapters the rendered book makes for a part,
    which the README lists without links. The chapter count takes those
    in, so it is the count of the rendered book."""
    path = os.path.join(BOOK if which == 'kdos' else KFS, 'README.md')
    m = re.search(r'^## Contents\n(.*?)(?=^## |\Z)', read(path), re.S | re.M)
    text = re.sub(r'<!--.*?-->', '', m.group(1) if m else '', flags=re.S)
    scheme = 'book:' if which == 'kdos' else 'kfs:'
    parts, item = [], None

    def target(t):
        return None if re.match(r'[a-z]+:|\.\./|#', t) else scheme + t

    def close():
        if item is not None:
            num, body = item
            lm = CONTENTS_LINK_RE.match(body)
            if lm:
                parts[-1]['chapters'].append((num, lm.group(1), target(lm.group(2)),
                                              lm.group(3) or ''))
            else:
                parts[-1]['chapters'].append((num, body, None, ''))

    for line in text.split('\n'):
        h = re.match(r'### (?:\[(.+?)\]\(([^)]*)\)|(.+))$', line)
        if h:
            close()
            item = None
            parts.append({'title': h.group(1) or h.group(3),
                          'target': target(h.group(2)) if h.group(2) else None,
                          'chapters': [], 'generated': None})
            continue
        if not parts or not line.strip() or line.startswith('#'):
            if not line.strip() or line.startswith('#'):
                close()
                item = None
            continue
        c = CONTENTS_ITEM_RE.match(line)
        if c:
            close()
            item = (int(c.group(1)) if c.group(1) else None, line[c.end():].strip())
        elif item is not None and line.startswith(' '):
            item = (item[0], item[1] + ' ' + line.strip())
        else:
            g = GENERATED_RE.match(line)
            if g:
                parts[-1]['generated'] = (int(g.group(1)), int(g.group(2)))
    close()
    numbered = [p for p in parts if p['title'].startswith('Part ')]
    if not numbered:
        die('%s: no ### Part headings under ## Contents' % rel(path))
    if which == 'kfs' and not any(p['generated'] for p in numbered):
        die('%s: no part says "Chapters N–M, the generated package chapters"' % rel(path))
    count = sum(len(p['chapters']) + (p['generated'][1] - p['generated'][0] + 1
                                      if p['generated'] else 0) for p in numbered)
    return len(numbered), count, parts


# ── README.md ────────────────────────────────────────────────────────────

class Readme:
    """README.md: the pages whose front matter names a readme: position, in
    that order, as GitHub-flavoured Markdown. A page after the homepage has
    its headings one level down, so its # heading is a section of the
    README."""

    def __init__(self, site):
        self.site = site

    def inl(self, s):
        return inline_md(s, self.link)

    def html_inl(self, s):
        return inline_html(s, self.link)

    def h(self, level, text):
        return '#' * min(6, level + self.shift) + ' ' + self.inl(text)

    def img(self, src, alt, width=None, height=None, extra=''):
        size = ''
        if width:
            size += ' width="%s"' % width
        if height:
            size += ' height="%s"' % height
        return '<img src="%s" alt="%s"%s%s>' % (esc(src), esc(alt), size, extra)

    def blocks(self, blocks):
        out = []
        for b in blocks:
            out.append(self.block(b))
        return [x for x in out if x is not None]

    def block(self, b):
        kind = b[0]
        if kind == 'heading':
            return self.h(b[1], b[2])
        if kind == 'para':
            return self.inl(b[1])
        if kind == 'list':
            lines = []
            for n, item in enumerate(b[2], 1):
                lines.append(('%d. ' % n if b[1] else '- ') + self.inl(item))
            return '\n'.join(lines)
        if kind == 'code':
            return '```%s\n%s\n```' % (b[1], b[2])
        if kind == 'table':
            return self.table(b[1], b[2])
        if kind == 'directive':
            return getattr(self, 'd_' + b[1])(b[2])
        die('README: no rendering for %s' % kind)

    def table(self, head, rows):
        def row(cs):
            return '| ' + ' | '.join(self.inl(c).replace('|', '\\|') for c in cs) + ' |'
        return '\n'.join([row(head), '|' + '---|' * len(head)] + [row(r) for r in rows])

    def d_hero(self, body):
        kv = keyvals(body, HERO_KEYS, '::: hero')
        get = dict(kv)
        hero = 'readme-hero.png'
        self.p.assets.size('art/' + hero)
        # The README adds the site's own address to the buttons: a reader
        # on GitHub is the one who has not seen it.
        buttons = ' · '.join(['<a href="%s"><b>%s</b></a>' % (esc(self.link(t)), esc(l))
                              for l, t in buttons_of(kv)]
                             + ['<a href="%s"><b>%s</b></a>' % (CANONICAL,
                                                                CANONICAL[8:].rstrip('/'))])
        # The hero picture already says the subtitle, so the README gives
        # the pitch alone under it.
        out = ['<p align="center">\n  <a href="%s">%s</a>\n</p>'
               % (CANONICAL, self.img('site/assets/art/' + hero,
                                      self.p.assets.art_alt(hero), '100%')),
               '<p align="center">\n  %s\n</p>' % self.html_inl(get['pitch']),
               '<p align="center">\n  %s\n</p>' % buttons]
        if get.get('note'):
            out.append('<p align="center"><sub>%s</sub></p>' % self.html_inl(get['note']))
        return '\n\n'.join(out)

    def d_badges(self, body):
        imgs = []
        for name in ' '.join(body).split():
            f = 'badge-%s.png' % name
            w, h = self.p.assets.size('art/' + f)
            imgs.append('  ' + self.img('site/assets/art/' + f, self.p.assets.art_alt(f), w, h))
        return '<p align="center">\n%s\n</p>' % '\n'.join(imgs)

    def d_facts(self, body):
        blocks = parse(body, '::: facts')
        if len(blocks) != 1 or blocks[0][0] != 'table':
            die('::: facts: holds one table and nothing else')
        _, head, rows = blocks[0]
        if any(h.strip() for h in head):
            die('::: facts: the header row is empty; each row is a label and its value')
        return '<table>\n%s\n</table>' % '\n'.join(
            '<tr><th align="left">%s</th><td>%s</td></tr>'
            % (self.html_inl(r[0]), ' '.join(self.html_inl(c) for c in r[1:]))
            for r in rows)

    def d_terminal(self, body):
        return None

    def d_js(self, body):
        return None

    # GitHub shows a README with no script, so each picture carries its
    # caption, which the site's lightbox shows, under it; and each group
    # takes the column count that fills its rows. The README has no accent
    # switcher to show an accent's own picture in, so that picture is in
    # its card of the accents table, which opens it, and not in the
    # gallery a second time.
    @staticmethod
    def gallery_cols(n):
        for cols in (3, 4, 2, 5):
            if n % cols == 0:
                return cols
        return 3

    def gallery_table(self, names, href=None):
        rows, cols = [], self.gallery_cols(len(names))
        for i in range(0, len(names), cols):
            cells_ = []
            for name in names[i:i + cols]:
                s = self.p.assets.shot(name)
                cells_.append(
                    '<td align="center" valign="top" width="%d%%">'
                    '<a href="%s">%s</a><br><sub>%s</sub></td>'
                    % (100 // cols, esc(href or 'site/assets/shots/' + s['file']),
                       self.img('site/assets/shots/' + s['thumb'], s['alt'], '100%'),
                       esc(s['caption'] if href is None else s['title'])))
            rows.append('<tr>\n' + '\n'.join(cells_) + '\n</tr>')
        return '<table>\n' + '\n'.join(rows) + '\n</table>'

    def d_gallery(self, body):
        carded = set()
        for b in self.p.directives('accents'):
            carded.update(n for k, n in self.p.accent_shots(b).items() if n == 'accent-' + k)
        out = []
        for title, names in self.p.gallery_groups(body):
            names = [n for n in names if n not in carded]
            if names:
                out.append(self.h(3, title))
                out.append(self.gallery_table(names))
        return '\n\n'.join(out)

    def d_strip(self, body):
        link, names = self.p.strip_shots(body)
        return self.gallery_table(names, self.link(link))

    def d_figure(self, body):
        name, cap = self.p.figure_of(body)
        s = self.p.assets.shot(name)
        return '<p align="center"><a href="site/assets/shots/%s">%s</a><br><sub>%s</sub></p>' % (
            esc(s['file']), self.img('site/assets/shots/' + s['thumb'], s['alt'], '100%'),
            esc(cap))

    def d_accents(self, body):
        shots = self.p.accent_shots(body)
        cols, rows = 4, []
        for i in range(0, len(self.p.schemes), cols):
            tds = []
            for s in self.p.schemes[i:i + cols]:
                card = 'accent-%s.png' % s['name']
                shot = self.p.assets.shot(shots[s['name']])
                label = s['title'] + (' (default)' if s['name'] == self.p.default else '')
                tds.append('<td align="center" width="25%%"><a href="site/assets/shots/%s">%s</a>'
                           '<br><sub><b>%s</b></sub></td>'
                           % (esc(shot['file']),
                              self.img('site/assets/art/' + card,
                                       self.p.assets.art_alt(card), '100%'),
                              esc(label)))
            rows.append('<tr>\n' + '\n'.join(tds) + '\n</tr>')
        return '<table>\n' + '\n'.join(rows) + '\n</table>'

    def d_cards(self, body):
        out = []
        for title, _, blocks in split_titled(parse(body, '::: cards'), '::: cards', icon=True):
            out.append(self.h(3, title))
            out.extend(self.blocks(blocks))
        return '\n\n'.join(out)

    def d_steps(self, body):
        out = []
        for title, _, blocks in split_titled(parse(body, '::: steps'), '::: steps'):
            out.append(self.h(3, title))
            out.extend(self.blocks(blocks))
        return '\n\n'.join(out)

    def d_tiles(self, body):
        return '\n'.join('- **[%s](%s)**: %s' % (t, self.link(d['link']), self.inl(text))
                         for t, d, _, text in tiles_of(body))

    def d_books(self, body):
        out = []
        for title, d, kv, text in books_of(body):
            out.append(self.h(3, '[%s](%s)' % (title, d['link'])))
            out.append(self.inl(text))
            out.append('*%s*' % book_line(d['cover'], self.p.values))
            links = buttons_of(kv)
            if links:
                out.append(' · '.join('[%s](%s)' % (l, self.link(t)) for l, t in links))
        return '\n\n'.join(out)

    def d_actions(self, body):
        return ' · '.join('**[%s](%s)**' % (l, self.link(t))
                          for l, t in buttons_of(keyvals(body, ('button',), '::: actions')))

    def d_latest(self, body):
        p = self.site.news()[0]
        return '**[%s](%s)**, %s. %s' % (p.heading, self.link('page:' + p.slug),
                                        long_date(p.date), self.inl(p.meta['description']))

    def d_news(self, body):
        return '\n'.join('- **[%s](%s)**, %s. %s' % (p.heading, self.link('page:' + p.slug),
                                                     long_date(p.date),
                                                     self.inl(p.meta['description']))
                         for p in self.site.news())

    def d_contents(self, body):
        which = contents_of(body)
        out = []
        for part in book_stats(which)[2]:
            out.append(self.h(3, '[%s](%s)' % (part['title'], self.link(part['target']))
                              if part['target'] else part['title']))
            items = ['%s %s%s' % ('%d.' % n if n else '-',
                                  '[%s](%s)' % (c, self.link(t)) if t else c,
                                  ': ' + self.inl(d) if d else '')
                     for n, c, t, d in part['chapters']]
            if part['generated']:
                items.append('- ' + generated_line(*part['generated']))
            out.append('\n'.join(items))
        return '\n\n'.join(x for x in out if x)

    def d_artkit(self, body):
        out = []
        for stem in ' '.join(body).split():
            out.append(' · '.join('[%s](site/assets/art/%s-%s.png)' % (s['title'], stem, s['name'])
                                  for s in self.p.schemes))
        return '\n\n'.join(out)

    def d_note(self, body):
        text = '\n\n'.join(self.blocks(parse(body, '::: note')))
        return '\n'.join(['> [!NOTE]'] + ['> ' + l if l else '>' for l in text.split('\n')])

    def render(self):
        names = ' and '.join(p.where for p in self.site.readme)
        head = ('<!-- This file is written by script/site/mksite.py from %s, '
                'which kdos.dev is made from as well.\n'
                '     Edit those and run `make site`; `make sitecheck` fails while '
                'the two differ. -->' % names)
        body = []
        for page in self.site.readme:
            self.p = page
            self.shift = 0 if page.kind == 'home' else 1
            self.link = Linker(self.site, page, 'readme')
            body.extend(self.blocks(list(page.walk('readme'))))
        return head + '\n\n' + '\n\n'.join(body).rstrip() + '\n'


TILE_KEYS = ('icon', 'link')
BOOK_KEYS = ('cover', 'link', 'button')
COVERS = ('book', 'kfs')


def tiles_of(body):
    out = titled_keys(body, TILE_KEYS, '::: tiles')
    for t, d, _, text in out:
        if not d.get('icon') or not d.get('link') or not text:
            die('::: tiles: %s needs icon:, link: and a line of text' % t)
        if LINK_RE.search(text):
            die('::: tiles: %s: a tile is one link, so its text holds none' % t)
    return out


def books_of(body):
    out = titled_keys(body, BOOK_KEYS, '::: books')
    for t, d, _, text in out:
        if d.get('cover') not in COVERS or not d.get('link') or not text:
            die('::: books: %s needs cover: (%s), link: and its text' % (t, ', '.join(COVERS)))
    return out


def book_line(cover, values):
    """What the cover's book holds, counted from its contents."""
    if cover == 'book':
        parts, chapters, _ = book_stats('kdos')
        return '%d parts · %d chapters · on every KDOS machine' % (parts, chapters)
    parts, chapters, _ = book_stats('kfs')
    return '%d parts · %d chapters · an entry for each of the %s packages · HTML and PDF' % (
        parts, chapters, values['PORTS'])


def generated_line(first, last):
    """A part whose chapters the rendered book makes from the recipes."""
    n = last - first + 1
    return 'Chapters %d–%d: %s package chapter%s, one for each shelf of packages' % (
        first, last, word(n), '' if n == 1 else 's')


def contents_of(body):
    which = ' '.join(body).strip()
    if which not in ('kdos', 'kfs'):
        die('::: contents: names kdos or kfs')
    return which


# ── the site's pages ─────────────────────────────────────────────────────

class Html:
    """One page of the site; with PAGE None, the 404 page or a book's bar."""

    def __init__(self, site, page, base=None):
        self.site, self.p = site, page
        # On a page of a book, which book: 'book' or 'kfs'.
        self.book = None
        self.base = page.base if base is None else base
        self.link = Linker(site, page, 'site', self.base)
        self.ids = Ids()
        self.preload = []
        self.gallery_index = 0
        # True while a figure is drawn across a page's heading band.
        self.figure_wide = False
        self.colour_shots = {'accent-' + sc['name'] for sc in site.schemes} | \
            (page.colour_shots() if page else set())
        self.focus = page.focus_shots() if page else {}

    def u(self, path):
        return self.base + path

    def inl(self, s):
        return inline_html(s, self.link, nowrap=True)

    def img(self, src, alt, size, cls='', lazy=True, extra=''):
        w, h = size
        attrs = ' class="%s"' % cls if cls else ''
        attrs += ' loading="lazy" decoding="async"' if lazy else ''
        return '<img src="%s" alt="%s" width="%d" height="%d"%s%s>' % (
            esc(src), esc(alt), w, h, attrs, extra)

    def icon(self, name, cls):
        f = 'pixel-%s.png' % name
        self.site.assets.size('art/' + f)
        url = self.u('assets/art/' + f)
        return ('<span class="%s" aria-hidden="true" style="-webkit-mask-image:url(%s);'
                'mask-image:url(%s)"></span>' % (cls, url, url))

    def blocks(self, blocks):
        return '\n'.join(x for x in (self.block(b) for b in blocks) if x)

    def block(self, b):
        kind = b[0]
        if kind == 'heading':
            hid = self.ids.take(b[2])
            return '<h%d id="%s">%s</h%d>' % (b[1], hid, self.inl(b[2]), b[1])
        if kind == 'para':
            return '<p>%s</p>' % self.inl(b[1])
        if kind == 'list':
            tag = 'ol' if b[1] else 'ul'
            return '<%s>\n%s\n</%s>' % (tag, '\n'.join('<li>%s</li>' % self.inl(i)
                                                     for i in b[2]), tag)
        if kind == 'code':
            # A pane wider than a phone scrolls sideways, and only a pane in
            # the tab order can be scrolled from the keyboard.
            cls = ' class="language-%s"' % esc(b[1]) if b[1] else ''
            return ('<div class="code"><pre tabindex="0"><code%s>%s</code></pre></div>'
                    % (cls, esc(b[2])))
        if kind == 'table':
            return self.table(b[1], b[2])
        if kind == 'directive':
            return getattr(self, 'd_' + b[1])(b[2])
        die('site: no rendering for %s' % kind)

    def table(self, head, rows, cls='table'):
        out = ['<div class="table-wrap"><table class="%s">' % cls]
        if any(h.strip() for h in head):
            out.append('<thead><tr>%s</tr></thead>'
                       % ''.join('<th scope="col">%s</th>' % self.inl(h) for h in head))
        out.append('<tbody>')
        labels = [plain(h).strip() for h in head]
        for r in rows:
            tds = ''.join('<td%s>%s</td>' % (' data-label="%s"' % esc(l) if l else '', self.inl(c))
                          for l, c in zip(labels[1:], r[1:]))
            out.append('<tr><th scope="row">%s</th>%s</tr>' % (self.inl(r[0]), tds))
        out.append('</tbody></table></div>')
        return '\n'.join(out)

    # The accents' own pictures follow the accent: site.js swaps the file
    # named by data-accent-src, {accent} replaced, and the page shows the
    # default's until then.
    def accent_img(self, stem, cls, lazy, alt=None, extra=''):
        f = '%s-%s.png' % (stem, self.site.default)
        for s in self.site.schemes:
            self.site.assets.size('art/%s-%s.png' % (stem, s['name']))
        return self.img(self.u('assets/art/' + f),
                        self.site.assets.art_alt(f) if alt is None else alt,
                        self.site.assets.size('art/' + f), cls, lazy,
                        ' data-accent-src="%s"%s' % (self.u('assets/art/%s-{accent}.png' % stem),
                                                     extra))

    # The hero's pictures are fetched once, already in the reader's accent:
    # the <img> holds an empty picture until HERO_SCRIPT, run as soon as the
    # hero is parsed, names the accent's file, so neither the default's file
    # is fetched nor its colours painted first. The head script has started
    # that file's download at high priority already (self.preload, a file
    # per accent), so it does not wait for the stylesheet that HERO_SCRIPT
    # waits for. A reader without script gets the default's from
    # <noscript>, with EXTRA.
    def hero_img(self, files, alt, size, cls, attr, extra=''):
        self.preload.append(files)
        w, h = size
        return ('<img class="%s js-only" src="%s" alt="%s" width="%d" height="%d" %s>'
                '<noscript>%s</noscript>'
                % (cls, EMPTY_GIF, esc(alt), w, h, attr,
                   self.img(files[self.site.default], alt, size, cls, False, extra)))

    def hero_art(self, stem, cls, extra=''):
        files = {}
        for s in self.site.schemes:
            files[s['name']] = self.u('assets/art/%s-%s.png' % (stem, s['name']))
            self.site.assets.size('art/%s-%s.png' % (stem, s['name']))
        f = '%s-%s.png' % (stem, self.site.default)
        return self.hero_img(files, self.site.assets.art_alt(f),
                             self.site.assets.size('art/' + f), cls,
                             'data-accent-src="%s"' % self.u('assets/art/%s-{accent}.png' % stem),
                             extra)

    def switcher(self):
        btns = []
        for s in self.site.schemes:
            h = s['hex']
            btns.append(
                '<button type="button" class="swatch" data-accent-set="%s" aria-pressed="%s" '
                'title="%s" style="--sw-pri:#%s;--sw-sec:#%s;--sw-deep:#%s">'
                '<span class="sr-only">%s</span></button>'
                % (s['name'], 'true' if s['name'] == self.site.default else 'false',
                   esc(s['title']), h['primary'], h['secondary'], h['deep'], esc(s['title'])))
        return ('<div class="look js-only" role="group" aria-label="Accent">'
                '<span class="look__label" aria-hidden="true">Accent</span>'
                '<span class="look__swatches">%s</span>'
                '<span class="look__name" aria-live="polite"><span data-choice-title>%s</span>'
                '<span class="look__via" data-accent-via></span></span></div>'
                % (''.join(btns), esc(self.site.default.capitalize())))

    def buttons(self, pairs, first_primary=True):
        out = []
        for n, (label, target) in enumerate(pairs):
            href = self.link(target)
            out.append('<a class="btn%s" href="%s"%s>%s</a>'
                       % (' btn--primary' if not n and first_primary else '', esc(href),
                          ' rel="noopener"' if href.startswith('http') else '', esc(label)))
        return ''.join(out)

    # The frame beside the headline shows the desktop in each accent in
    # turn: data-hero-shots holds every accent's picture, which site.js
    # crossfades through, and the one in force before then is the reader's
    # accent, which HERO_SCRIPT names.
    def d_hero(self, body):
        kv = keyvals(body, HERO_KEYS, '::: hero')
        get = dict(kv)
        shots = self.p.hero_shots(body)
        data, files = {}, {}
        for accent, name in shots.items():
            s = self.site.assets.shot(name)
            w, h = self.site.assets.size('shots/' + s['file'])
            data[accent] = {'src': self.u('assets/shots/' + s['file']), 'alt': s['alt']}
            files[accent] = data[accent]['src']
        first = self.site.assets.shot(shots[self.site.default])
        size = self.site.assets.size('shots/' + first['file'])
        order = [s['name'] for s in self.site.schemes]
        # The note's ` · ` items each stay whole, so a narrow screen breaks
        # the line between them and never starts a line with the dot.
        note = ('<p class="hero__note">%s</p>' % ' · '.join(
            '<span class="hero__item">%s</span>' % self.inl(item)
            for item in get['note'].split(' · '))) if get.get('note') else ''
        frame = '\n'.join([
            '<figure class="hero__frame" data-hero-shots="%s" data-hero-order="%s">'
            % (esc(json.dumps(data, sort_keys=True)), ' '.join(order)),
            '<div class="hero__bezel"><div class="hero__screen">%s</div>'
            % self.hero_img(files, first['alt'], size, 'hero__shot', 'data-hero-shot',
                            ' fetchpriority="high"'),
            '<span class="hero__led" aria-hidden="true"></span></div>',
            '<figcaption class="hero__cap"><span class="hero__cmd">'
            '<span aria-hidden="true">$ </span>kdos theme <span data-hero-name>%s</span></span>'
            '<button type="button" class="hero__pause js-only" data-hero-pause>'
            'Pause</button></figcaption>' % esc(self.site.default),
            self.hero_art('penguin', 'hero__penguin'),
            '</figure>'])
        return '\n'.join([
            '<section class="hero" aria-labelledby="hero-title">',
            '<div class="hero__inner wrap">',
            '<div class="hero__text">',
            '<h1 id="hero-title" class="hero__title">%s<span class="hero__subtitle">%s</span></h1>'
            % (self.hero_art('banner', 'hero__banner'), esc(get['subtitle'])),
            '<p class="hero__pitch">%s</p>' % self.inl(get['pitch']),
            '<div class="hero__actions">%s</div>' % self.buttons(buttons_of(kv)),
            note,
            self.switcher(),
            '</div>',
            '<div class="hero__art">%s</div>' % frame,
            '</div>',
            '</section>',
            '<script>%s</script>' % HERO_SCRIPT])

    def d_badges(self, body):
        imgs = []
        for name in ' '.join(body).split():
            f = 'badge-%s.png' % name
            imgs.append('<li>%s</li>' % self.img(self.u('assets/art/' + f),
                                                 self.site.assets.art_alt(f),
                                                 self.site.assets.size('art/' + f), 'badge'))
        return '<ul class="badges" aria-label="Built with">%s</ul>' % ''.join(imgs)

    def d_facts(self, body):
        blocks = parse(body, '::: facts')
        if len(blocks) != 1 or blocks[0][0] != 'table':
            die('::: facts: holds one table and nothing else')
        return self.table(blocks[0][1], blocks[0][2], 'facts')

    def d_terminal(self, body):
        v, prompt = self.site.values, '<span class="term__prompt">kdos@kdos:~ λ</span> '
        out = []
        for cmd in (l.strip() for l in body if l.strip()):
            out.append(prompt + esc(cmd))
            if cmd == 'kdos version':
                out.append('<b>KDOS</b> — Kool Desktop Operating System')
                for k, val in (('release', v['VERSION']), ('kernel', v['LINUX']),
                               ('libc', 'musl'), ('userland', 'GNU'),
                               ('session', 'Plasma %s (Wayland)' % v['PLASMA'])):
                    out.append('  %-8s %s' % (k, esc(val)))
                out.append('  accent   <span data-accent-name>%s</span>' % self.site.default)
            elif cmd == 'kdos theme list':
                for s in self.site.schemes:
                    mark = '*' if s['name'] == self.site.default else ' '
                    out.append('<span data-theme-row="%s">%s %-10s %s</span>'
                               % (s['name'], mark, s['name'], esc(s['theme'])))
            else:
                die('::: terminal: no output is known for `%s`' % cmd)
        out.append(prompt + '<span class="term__cursor" aria-hidden="true"></span>')
        return ('<figure class="term" aria-label="A terminal on KDOS">'
                '<div class="term__bar" aria-hidden="true"><span>~ : bash — Konsole</span></div>'
                '<pre class="term__body" tabindex="0">%s</pre></figure>' % '\n'.join(out))

    # An animation opens in the lightbox as its still, <name>-still.webp at
    # the animation's own size, and plays only when the reader asks
    # (data-still): a picture that moves by itself for more than five
    # seconds needs a way to stop it, and it is the one large file of the
    # gallery. The accents' own pictures, and those the gallery's `colour:`
    # names, keep their colours in Phosphor mode (shot__img--colour), since
    # their colours are what they show.
    def shot_link(self, name, featured=False):
        s = self.site.assets.shot(name)
        full = 'shots/' + s['file']
        fw, fh = self.site.assets.size(full)
        thumb = self.site.assets.size('shots/' + s['thumb'])
        extra = self.focus_attrs(name)
        if featured and not extra:
            extra = (' srcset="%s %dw, %s %dw" sizes="(min-width: 1041px) 590px, 100vw"'
                     % (esc(self.u('assets/shots/' + s['thumb'])), thumb[0],
                        esc(self.u('assets/' + full)), fw))
        anim = ''
        if self.site.assets.animated(full):
            still = s['file'][:-len('.webp')] + '-still.webp'
            if self.site.assets.size('shots/' + still) != (fw, fh):
                die('site/assets/shots/%s: not the size of %s' % (still, s['file']))
            anim = ' data-still="%s"' % esc(self.u('assets/shots/' + still))
        cls = 'shot__img' + (' shot__img--colour' if name in self.colour_shots else '') + \
            (' shot__img--focus' if name in self.focus else '')
        i = self.gallery_index
        self.gallery_index += 1
        return ('<a class="shot" href="%s" data-index="%d" data-w="%d" data-h="%d" '
                'data-title="%s" data-caption="%s"%s>%s</a>'
                % (esc(self.u('assets/' + full)), i, fw, fh, esc(s['title']),
                   esc(s['caption']), anim,
                   self.img(self.u('assets/shots/' + s['thumb']), s['alt'], thumb, cls,
                            extra=extra)))

    # A thumbnail with a `focus:` is drawn zoomed onto its point (the
    # shot__img--focus rule reads --fx, --fy and --zoom), from the full-size
    # file when the zoomed width calls for it, so the window it shows stays
    # sharp; the lightbox and the link still open the whole frame.
    def focus_attrs(self, name):
        if name not in self.focus:
            return ''
        x, y, z = self.focus[name]
        s = self.site.assets.shot(name)
        tw = self.site.assets.size('shots/' + s['thumb'])[0]
        fw = self.site.assets.size('shots/' + s['file'])[0]
        num = lambda v: ('%g' % v)
        return (' style="--fx:%s%%;--fy:%s%%;--zoom:%s" srcset="%s %dw, %s %dw" '
                'sizes="(min-width: 1041px) %dpx, %dvw"'
                % (num(x), num(y), num(z),
                   esc(self.u('assets/shots/' + s['thumb'])), tw,
                   esc(self.u('assets/shots/' + s['file'])), fw,
                   round(380 * z), round(50 * z)))

    @staticmethod
    def grid_shape(n):
        """(columns, featured) that fills every row of a group of N on a wide
        screen: a featured first picture spans two columns and two rows, so
        it takes the room of four. Four columns first, then three, then
        five; a group nothing fills takes four and leaves its last row short."""
        for cols in (4, 3, 5):
            for featured in (False, True):
                if (n + (3 if featured else 0)) % cols == 0 and n >= (2 if featured else 1):
                    return cols, featured
        return 4, False

    def d_gallery(self, body):
        out = ['<div class="gallery" data-gallery>']
        for title, names in self.p.gallery_groups(body):
            hid = self.ids.take(title)
            cols, featured = self.grid_shape(len(names))
            out.append('<h3 id="%s" class="gallery__group">%s</h3>' % (hid, esc(title)))
            out.append('<ul class="gallery__grid" data-cols="%d">' % cols)
            for i, name in enumerate(names):
                s = self.site.assets.shot(name)
                cls = ' class="is-featured"' if featured and i == 0 else ''
                out.append('<li%s><figure>%s<figcaption>%s</figcaption></figure></li>'
                           % (cls, self.shot_link(name, bool(cls)), esc(s['title'])))
            out.append('</ul>')
        out.append('</div>')
        return '\n'.join(out)

    def d_strip(self, body):
        link, names = self.p.strip_shots(body)
        href = esc(self.link(link))
        out = ['<ul class="strip">']
        for name in names:
            s = self.site.assets.shot(name)
            cls = 'shot__img' + (' shot__img--colour' if name in self.colour_shots else '') + \
                (' shot__img--focus' if name in self.focus else '')
            out.append('<li><a class="strip__item" href="%s"><span class="shot">%s</span>'
                       '<span class="strip__title">%s</span></a></li>'
                       % (href, self.img(self.u('assets/shots/' + s['thumb']), s['alt'],
                                         self.site.assets.size('shots/' + s['thumb']), cls,
                                         extra=self.focus_attrs(name)),
                          esc(s['title'])))
        out.append('</ul>')
        return '\n'.join(out)

    def d_figure(self, body):
        name, cap = self.p.figure_of(body)
        s = self.site.assets.shot(name)
        cls = 'shot__img' + (' shot__img--colour' if name in self.colour_shots else '')
        # The thumbnail alone goes soft on a 2x or 3x screen: the full
        # picture is offered for the width the figure is drawn at, 760px
        # under a page's heading and 590px beside a section's text.
        thumb = self.site.assets.size('shots/' + s['thumb'])
        full = self.site.assets.size('shots/' + s['file'])
        srcset = (' srcset="%s %dw, %s %dw" sizes="(min-width: 1041px) %dpx, 100vw"'
                  % (esc(self.u('assets/shots/' + s['thumb'])), thumb[0],
                     esc(self.u('assets/shots/' + s['file'])), full[0],
                     760 if self.figure_wide else 590))
        return ('<figure class="figure"><a class="shot" href="%s">%s</a>'
                '<figcaption>%s</figcaption></figure>'
                % (esc(self.u('assets/shots/' + s['file'])),
                   self.img(self.u('assets/shots/' + s['thumb']), s['alt'], thumb, cls,
                            extra=srcset),
                   self.inl(cap)))

    def d_accents(self, body):
        shots = self.p.accent_shots(body)
        data = {}
        for key, name in shots.items():
            s = self.site.assets.shot(name)
            w, h = self.site.assets.size('shots/' + s['file'])
            data[key] = {'src': self.u('assets/shots/' + s['file']), 'alt': s['alt'],
                         'caption': s['caption'], 'w': w, 'h': h}
        data[self.site.default]['caption'] = self.p.accent_caption(body)
        first = data[self.site.default]
        bezel = 'crt-bezel.png'
        bw, bh = self.site.assets.size('art/' + bezel)
        m = re.search(r'left ([\d.]+) top ([\d.]+) width ([\d.]+) height ([\d.]+)',
                      self.site.assets.art.get(bezel, {}).get('purpose', ''))
        if not m:
            die('art.tsv: %s gives no screen rectangle (left top width height, in %%)' % bezel)
        screen = 'left:%s%%;top:%s%%;width:%s%%;height:%s%%' % m.groups()
        cards = []
        for s in self.site.schemes:
            h = s['hex']
            style = ';'.join('--c-%s:#%s' % (CSS_VAR[k], h[k]) for k in KCOL_FIELDS)
            default = s['name'] == self.site.default
            cards.append(
                '<li><a class="acard" href="%s" data-accent-set="%s" style="%s">'
                '<span class="acard__tab">%s</span>'
                '<span class="acard__theme">%s%s</span>'
                '<span class="acard__chips" aria-hidden="true">'
                '<i style="background:var(--c-pri)"></i><i style="background:var(--c-sec)"></i>'
                '<i style="background:var(--c-urg)"></i></span>'
                '<span class="acard__cmd"><span aria-hidden="true">$ </span>kdos theme %s</span>'
                '</a></li>'
                % (esc(data[s['name']]['src']), s['name'], style, esc(s['label']),
                   esc(s['theme']), ' <small>default</small>' if default else '', s['name']))
        crt = ''
        if 'crt' in data:
            crt = ('<p class="accents__crt js-only"><button type="button" class="btn" '
                   'data-phosphor-toggle aria-pressed="false">Phosphor mode</button></p>')
        return '\n'.join([
            '<div class="accents" data-accent-shots="%s">' % esc(json.dumps(data, sort_keys=True)),
            '<figure class="monitor">',
            '<div class="monitor__frame" style="aspect-ratio:%d/%d">' % (bw, bh),
            '<div class="monitor__screen" style="%s">%s</div>' % (screen, self.img(
                first['src'], first['alt'], (first['w'], first['h']), 'monitor__shot',
                extra=' data-accent-shot')),
            '<img class="monitor__bezel" src="%s" alt="" width="%d" height="%d" '
            'loading="lazy" decoding="async">' % (self.u('assets/art/' + bezel), bw, bh),
            '</div>',
            '<figcaption class="monitor__caption" data-accent-caption>%s</figcaption>'
            % esc(first['caption']),
            '</figure>',
            '<div class="accents__pick">',
            '<ul class="accents__cards">%s</ul>' % ''.join(cards),
            crt,
            '</div>',
            '</div>'])

    def d_cards(self, body):
        out = ['<ul class="cards">']
        for title, icon, blocks in split_titled(parse(body, '::: cards'), '::: cards', icon=True):
            hid = self.ids.take(title)
            ic = self.icon(icon, 'card__icon') if icon else ''
            out.append('<li class="card">%s<h3 id="%s">%s</h3>%s</li>'
                       % (ic, hid, self.inl(title), self.blocks(blocks)))
        out.append('</ul>')
        return '\n'.join(out)

    def d_tiles(self, body):
        out = ['<ul class="tiles">']
        for title, d, _, text in tiles_of(body):
            hid = self.ids.take(title)
            out.append('<li><a class="tile" href="%s">%s<h3 id="%s" class="tile__title">%s</h3>'
                       '<p>%s</p><span class="tile__more" aria-hidden="true">Read more</span>'
                       '</a></li>'
                       % (esc(self.link(d['link'])), self.icon(d['icon'], 'tile__icon'), hid,
                          self.inl(title), self.inl(text)))
        out.append('</ul>')
        return '\n'.join(out)

    def d_books(self, body):
        out = ['<ul class="books">']
        for title, d, kv, text in books_of(body):
            hid = self.ids.take(title)
            href = esc(self.link(d['link']))
            out.append(
                '<li class="bookcard"><a class="bookcard__cover" href="%s" tabindex="-1" '
                'aria-hidden="true">%s</a>'
                '<div class="bookcard__body"><h3 id="%s"><a href="%s">%s</a></h3>'
                '<p class="bookcard__stats">%s</p><p>%s</p>'
                '<div class="bookcard__actions">%s</div></div></li>'
                % (href, self.accent_img('cover-' + d['cover'], 'bookcard__img', True), hid, href,
                   self.inl(title), esc(book_line(d['cover'], self.site.values)), self.inl(text),
                   self.buttons(buttons_of(kv))))
        out.append('</ul>')
        return '\n'.join(out)

    def d_actions(self, body):
        return '<div class="actions">%s</div>' % self.buttons(
            buttons_of(keyvals(body, ('button',), '::: actions')))

    def release_card(self, p, level):
        return ('<a class="release" href="%s">%s<span class="release__meta">'
                '<span class="release__tag">%s</span> <time datetime="%s">%s</time></span>'
                '<h%d class="release__title">%s</h%d><span class="release__text">%s</span></a>'
                % (esc(self.link('page:' + p.slug)), self.icon('news', 'release__icon'),
                   esc(p.slug[len('news/'):]), p.date, long_date(p.date), level,
                   esc(p.heading), level, self.inl(p.meta['description'])))

    def d_latest(self, body):
        return self.release_card(self.site.news()[0], 3)

    def d_news(self, body):
        return '<ol class="newslist">%s</ol>' % ''.join(
            '<li>%s</li>' % self.release_card(p, 3) for p in self.site.news())

    def d_contents(self, body):
        which = contents_of(body)
        out = ['<div class="toc toc--%s">' % which]
        for part in book_stats(which)[2]:
            hid = self.ids.take(part['title'])
            title = esc(part['title'])
            if part['target']:
                title = '<a href="%s">%s</a>' % (esc(self.link(part['target'])), title)
            chapters = part['chapters']
            items = ''.join(
                '<li>%s%s</li>' % ('<a href="%s">%s</a>' % (esc(self.link(t)), esc(c)) if t
                                   else esc(c),
                                   '<span class="toc__text">%s</span>' % self.inl(d) if d else '')
                for _, c, t, d in chapters)
            lists = ''
            if chapters:
                first = chapters[0][0]
                lists = ('<ol start="%d">%s</ol>' % (first, items) if first
                         else '<ul>%s</ul>' % items)
            if part['generated']:
                lists += '<p class="toc__generated">%s</p>' % esc(
                    generated_line(*part['generated']))
            out.append('<section class="toc__part"><h3 id="%s">%s</h3>%s</section>'
                       % (hid, title, lists))
        out.append('</div>')
        return '\n'.join(out)

    def d_artkit(self, body):
        out = ['<div class="artkit">']
        for stem in ' '.join(body).split():
            items = []
            for s in self.site.schemes:
                f = '%s-%s.png' % (stem, s['name'])
                w, h = self.site.assets.size('art/' + f)
                items.append('<li><a href="%s" style="--c-bd:#%s">%s<span>%s · %d×%d PNG</span>'
                             '</a></li>'
                             % (esc(self.u('assets/art/' + f)), s['hex']['deep'],
                                self.img(self.u('assets/art/' + f), self.site.assets.art_alt(f),
                                         (w, h), 'artkit__img'),
                                esc(s['title']), w, h))
            # A row of covers, taller than wide, gets the height to show them.
            w, h = self.site.assets.size('art/%s-%s.png' % (stem, self.site.schemes[0]['name']))
            out.append('<ul class="artkit__row%s">%s</ul>'
                       % (' artkit__row--tall' if h > w else '', ''.join(items)))
        out.append('</div>')
        return '\n'.join(out)

    def d_steps(self, body):
        out = ['<ol class="steps">']
        for title, _, blocks in split_titled(parse(body, '::: steps'), '::: steps'):
            hid = self.ids.take(title)
            out.append('<li class="step"><h3 id="%s">%s</h3>%s</li>'
                       % (hid, self.inl(title), self.blocks(blocks)))
        out.append('</ol>')
        return '\n'.join(out)

    def d_note(self, body):
        return '<aside class="note">%s</aside>' % self.blocks(parse(body, '::: note'))

    def d_js(self, body):
        blocks = parse(body, '::: js')
        if any(b[0] in ('heading', 'directive') for b in blocks):
            die('::: js: holds text, not a heading or a directive')
        return '<div class="js-only">%s</div>' % self.blocks(blocks)

    def pagehead(self, blocks):
        """A page's # heading and the text before its first ##: the band
        under the bar."""
        h1 = blocks[0]
        hid = self.ids.take(h1[2])
        crumb = ''
        if self.p.kind == 'news':
            crumb = '<p class="pagehead__crumb"><a href="%s">News</a></p>' % esc(
                self.link('page:news'))
        date = ''
        if self.p.date:
            date = '<p class="pagehead__date"><time datetime="%s">%s</time></p>' % (
                self.p.date, long_date(self.p.date))
        icon = art = ''
        if self.p.icon:
            icon = self.icon(self.p.icon, 'pagehead__icon')
            art = self.icon(self.p.icon, 'pagehead__art')
        # A picture under the heading is a row of its own across the band,
        # below the text and the large icon: inside the text's column it
        # would stretch the band, and the icon centred on it, to its height.
        lede = blocks[1:]
        figures = [b for b in lede if b[0] == 'directive' and b[1] == 'figure']
        wide = ''
        if figures:
            lede = [b for b in lede if b not in figures]
            self.figure_wide = True
            wide = '<div class="pagehead__wide">%s</div>' % self.blocks(figures)
            self.figure_wide = False
        return ('<header class="pagehead%s"><div class="wrap"><div class="pagehead__main">'
                '%s%s<h1 id="%s">%s</h1>%s<div class="pagehead__lede">%s</div></div>%s%s'
                '</div></header>'
                % (' pagehead--art' if art else '', crumb, icon, hid, self.inl(h1[2]), date,
                   self.blocks(lede), art, wide))

    def body(self):
        """The page between the bar and the footer: what comes before the
        first ## is the hero, or the page's heading band, and each ## opens
        a section."""
        blocks = list(self.p.walk('html'))
        first = next((n for n, b in enumerate(blocks) if b[0] == 'heading' and b[1] == 2),
                     len(blocks))
        out = []
        if self.p.kind == 'home':
            out.extend(self.block(b) for b in blocks[:first])
        else:
            out.append(self.pagehead(blocks[:first]))
        sections = []
        for b in blocks[first:]:
            if b[0] == 'heading' and b[1] == 2:
                sections.append((b, []))
            else:
                sections[-1][1].append(b)
        for h, rest in sections:
            hid = self.ids.take(h[2])
            out.append('<section class="section section--%s" aria-labelledby="%s">'
                       '<div class="wrap"><h2 id="%s">%s</h2>'
                       % (hid, hid, hid, self.inl(h[2])))
            figures = [b for b in rest if b[0] == 'directive' and b[1] == 'figure']
            if figures:
                # A section with pictures sets them beside its text on a
                # wide screen, and under it on a narrow one.
                text = [b for b in rest if b not in figures]
                out.append('<div class="split"><div class="split__text">%s</div>'
                           '<div class="split__media">%s</div></div>'
                           % ('\n'.join(self.block(b) for b in text),
                              '\n'.join(self.block(b) for b in figures)))
            else:
                out.extend(self.block(b) for b in rest)
            out.append('</div></section>')
        return '\n'.join(x for x in out if x)

    # ── the menu: the bar's dropdowns, the phone menu, the footer ──────────

    def current(self, target):
        """'page' when TARGET is this page itself, not a heading of it;
        'true' when this page is under it (a release under News) or is a
        page of the book it names; else None."""
        if self.book:
            return 'true' if (target == 'kfs:' if self.book == 'kfs'
                              else target == 'book:README.md') else None
        if self.p is None or not target.startswith('page:') or '#' in target:
            return None
        slug = target[len('page:'):].strip('/')
        if slug == self.p.slug:
            return 'page'
        return 'true' if slug and self.p.slug.startswith(slug + '/') else None

    def menu_link(self, text, target, cls=''):
        href = self.link(target)
        cur = self.current(target)
        return '<a%s href="%s"%s%s>%s</a>' % (
            ' class="%s"' % cls if cls else '', esc(href),
            ' rel="noopener"' if href.startswith('http') else '',
            ' aria-current="%s"' % cur if cur else '', self.inl(text))

    def menu_bar(self):
        """The bar's menu: a group of one is its link, and a group of more a
        <details> that opens with no script, from the keyboard as well."""
        items = []
        for label, links in self.site.menu:
            if len(links) == 1:
                items.append('<li>%s</li>' % self.menu_link(links[0][0], links[0][1], 'nav__link'))
                continue
            # The group that holds this page, or a heading of it, or the
            # book it is a page of, is marked, the summary named current.
            here = any(self.current(t) for _, t in links) or self.p is not None and any(
                t.startswith('page:') and t[5:].partition('#')[0].strip('/') == self.p.slug
                for _, t in links)
            items.append('<li><details class="dd" data-dd><summary class="nav__link%s"%s>%s'
                         '<span class="dd__caret" aria-hidden="true"></span></summary>'
                         '<ul class="dd__panel">%s</ul></details></li>'
                         % (' is-here' if here else '',
                            ' aria-current="true"' if here else '', esc(label),
                            ''.join('<li>%s</li>' % self.menu_link(t, g) for t, g in links)))
        return '<ul class="nav__list">%s</ul>' % ''.join(items)

    def menu_phone(self):
        out = []
        singles = [l[0] for _, l in self.site.menu if len(l) == 1]
        if singles:
            out.append('<ul class="menu__top">%s</ul>' % ''.join(
                '<li>%s</li>' % self.menu_link(t, g) for t, g in singles))
        for label, links in self.site.menu:
            if len(links) > 1:
                out.append('<div class="menu__group"><p class="menu__label">%s</p><ul>%s</ul></div>'
                           % (esc(label), ''.join('<li>%s</li>' % self.menu_link(t, g)
                                                  for t, g in links)))
        return ''.join(out)

    def menu_foot(self):
        cols = [('KDOS', [('Home', 'page:')] + [l[0] for _, l in self.site.menu if len(l) == 1])]
        cols += [(label, links) for label, links in self.site.menu if len(links) > 1]
        return '<nav class="foot__nav" aria-label="Every page">%s</nav>' % ''.join(
            '<div class="foot__col"><p class="foot__label">%s</p><ul>%s</ul></div>'
            % (esc(label), ''.join('<li>%s</li>' % self.menu_link(t, g) for t, g in links))
            for label, links in cols)


# ── the stylesheet's palette, and the script that sets it before paint ───

def mix(a, b, t):
    """Hex colour a moved a fraction t of the way to b."""
    pa = [int(a[i:i + 2], 16) for i in (0, 2, 4)]
    pb = [int(b[i:i + 2], 16) for i in (0, 2, 4)]
    return ''.join('%02x' % int(round(x + (y - x) * t)) for x, y in zip(pa, pb))


def rgba(h, alpha):
    return 'rgb(%d %d %d / %s)' % (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16), alpha)


def derived(s):
    """The colours the stylesheet uses beyond libkcolor's nine, each made
    from them: quieter text, rules, the glow, the scanlines, and the tint
    Phosphor mode gives a picture (sepia's hue moved to the accent's)."""
    h = s['hex']
    light = luminance(h['deep']) > 0.5
    r, g, b = (int(h['primary'][i:i + 2], 16) / 255.0 for i in (0, 2, 4))
    hue, _, sat = colorsys.rgb_to_hls(r, g, b)
    return {
        'muted': mix(h['text'], h['deep'], 0.25),
        'line': mix(h['primary'], h['deep'], 0.72),
        'line-soft': mix(h['primary'], h['deep'], 0.86),
        'glow': rgba(h['primary'], '0.35'),
        'scan': rgba('000000', '0.06' if light else '0.3'),
        'crt-hue': '%ddeg' % round(hue * 360 - 39),
        'crt-sat': '%.2f' % (3 * sat if max(r, g, b) - min(r, g, b) > 0.05 else 0),
    }


# The pairs the stylesheet sets text in on a derived colour or in one, each
# held to WCAG AA in every accent: the quieter text on the page, on a card
# and on the alternate sections' ground, and text, quieter text and links on
# the line-soft ground of inline code, of KDOS's row of the comparison and
# of a hovered or open item in the bar along the top.
def check_derived(schemes):
    for s in schemes:
        h, d = s['hex'], derived(s)
        pairs = [(d['muted'], 'muted text', h[bg], bg) for bg in ('deep', 'variant', 'backdrop')]
        pairs += [(fg, fname, d['line-soft'], 'line-soft')
                  for fg, fname in ((h['text'], 'text'), (d['muted'], 'muted text'),
                                    (h['primary'], 'primary'))]
        for fg, fname, bg, bname in pairs:
            c = contrast(fg, bg)
            if c < 4.5:
                die('accent %s: %s on %s is %.2f:1, under 4.5:1' % (s['name'], fname, bname, c))


def palette_css(schemes, default, scope=None):
    """The accents' custom properties, on <html data-accent>; with SCOPE, on
    that element under it, so a book's own properties of the same names
    are left alone."""
    out = []
    for s in schemes:
        sel = ':root[data-accent="%s"]' % s['name']
        if scope:
            sel += ' ' + scope
        if s['name'] == default:
            sel = (scope or ':root') + ', ' + sel
        light = luminance(s['hex']['deep']) > 0.5
        decls = ['--%s: #%s' % (CSS_VAR[k], s['hex'][k]) for k in KCOL_FIELDS]
        for k, v in derived(s).items():
            decls.append('--%s: %s' % (k, ('#' + v) if re.fullmatch(r'[0-9a-f]{6}', v) else v))
        decls.append('color-scheme: %s' % ('light' if light else 'dark'))
        out.append('%s {\n  %s;\n}' % (sel, ';\n  '.join(decls)))
    return '\n'.join(out)


def head_script(schemes, default, pairs, preload=()):
    """Sets <html data-accent data-phosphor> from the query string or the
    stored choice before the first paint, so a returning reader never sees
    the default flash first. site.js holds the same rules for later
    changes. PRELOAD is the pictures HERO_SCRIPT will give the hero, each
    as {accent: file}: the head script fetches the accent's now, since
    HERO_SCRIPT runs only once the stylesheet has loaded and the browser's
    preload scanner cannot see a file it names."""
    names = [s['name'] for s in schemes]
    return ('(function(d){var A=%s,P=%s,H=%s,a="%s",p="off",q=location.search,m,e;'
            'try{var s=localStorage.getItem("kdos-accent");if(A.indexOf(s)>=0)a=s;'
            'if(localStorage.getItem("kdos-phosphor")==="on")p="on"}catch(x){}'
            'm=q.match(/[?&]accent=([a-z]+)/);if(m&&A.indexOf(m[1])>=0)a=m[1];'
            'm=q.match(/[?&]phosphor=(on|off|1|0)/);if(m)p=(m[1]==="on"||m[1]==="1")?"on":"off";'
            'e=p==="on"&&P.indexOf(a)>=0?"phosphor":a;'
            'd.setAttribute("data-choice",a);d.setAttribute("data-accent",e);'
            'd.setAttribute("data-phosphor",p);d.className+=" js";'
            'H.forEach(function(h){if(!h[e])return;var l=document.createElement("link");'
            'l.rel="preload";l.as="image";l.href=h[e];l.setAttribute("fetchpriority","high");'
            'document.head.appendChild(l)})})(document.documentElement);'
            % (json.dumps(names), json.dumps(pairs), json.dumps(list(preload), sort_keys=True),
               default))


# A transparent pixel: the hero pictures' src until HERO_SCRIPT names theirs.
EMPTY_GIF = 'data:image/gif;base64,R0lGODlhAQABAIAAAAAAAP///yH5BAEAAAAALAAAAAABAAEAAAIBRAA7'

# Run inline right after the hero, before its first paint: the hero's
# pictures, its frame's screenshot, accent name and swatches as the head
# script's <html data-accent> and <html data-choice> say. site.js does the
# same for the whole page once it has loaded, and for every later change.
# The picker's label names the accent chosen, capitalised as facts() titles
# it (data-choice-title), with + CRT after it while Phosphor mode replaces it
# (data-accent-via); a command names the accent in force where the page
# shows a terminal (data-accent-name, data-hero-name).
HERO_SCRIPT = (
    '(function(d){var r=d.documentElement,a=r.getAttribute("data-accent"),'
    'c=r.getAttribute("data-choice")||a,h=d.querySelector(".hero"),fr,hs={},'
    't=function(n){return n.charAt(0).toUpperCase()+n.slice(1)},'
    'f=function(s,g){[].forEach.call(h.querySelectorAll(s),g)};if(!h)return;'
    'fr=h.querySelector("[data-hero-shots]");'
    'try{hs=JSON.parse(fr.getAttribute("data-hero-shots"))}catch(x){}'
    'f("[data-accent-src]",function(i){i.src=i.getAttribute("data-accent-src").replace("{accent}",a)});'
    'f("[data-hero-shot]",function(i){var s=hs[a];if(s){i.src=s.src;i.alt=s.alt}});'
    'f("[data-accent-name],[data-hero-name]",function(e){e.textContent=a});'
    'f("[data-choice-title]",function(e){e.textContent=t(c)});'
    'f("[data-accent-via]",function(e){e.textContent=a!==c?" + CRT":""});'
    'f("[data-accent-set]",function(e){e.setAttribute("aria-pressed",'
    'e.getAttribute("data-accent-set")===c?"true":"false")})})(document);')


# ── output ───────────────────────────────────────────────────────────────

def digest(*paths):
    h = hashlib.sha256()
    for p in paths:
        with open(p, 'rb') as f:
            h.update(f.read())
    return h.hexdigest()[:10]


def write(path, text):
    os.makedirs(os.path.dirname(path) or '.', exist_ok=True)
    with open(path, 'w', encoding='utf-8') as f:
        f.write(text)


def bar_css(site):
    return palette_css(site.schemes, site.default, '.kdbar') + '\n' + read(BAR_STYLE)


def copy_assets(out, site):
    dst = os.path.join(out, 'assets')
    for sub in ('art', 'fonts', 'shots'):
        src = os.path.join(ASSETS, sub)
        os.makedirs(os.path.join(dst, sub), exist_ok=True)
        for name in sorted(os.listdir(src)):
            if name.endswith('.tsv') or not os.path.isfile(os.path.join(src, name)):
                continue
            shutil.copyfile(os.path.join(src, name), os.path.join(dst, sub, name))
    shutil.copyfile(STYLE, os.path.join(dst, 'site.css'))
    shutil.copyfile(SCRIPT, os.path.join(dst, 'site.js'))
    write(os.path.join(dst, 'bar.css'), bar_css(site))
    shutil.copyfile(os.path.join(ASSETS, 'art', 'favicon.ico'), os.path.join(out, 'favicon.ico'))


def render_template(slots, where):
    text = re.sub(r'<!--.*?-->\n?', '', read(TEMPLATE), flags=re.S)
    return substitute(text, slots, where)


STUB_MARK = 'This page of the KDOS book is at'
STUB = '''<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>{title}</title>
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="robots" content="noindex">
<link rel="canonical" href="{canon}">
<meta http-equiv="refresh" content="0; url={href}">
<script>location.replace({js}+location.hash)</script>
</head>
<body>
<p>{mark} <a href="{href}">{canon}</a>.</p>
</body>
</html>
'''


def html_files(top):
    """Every .html file under TOP, as paths relative to it, a link left out:
    the KDOS book's index.html is its README.html."""
    out = []
    for d, dirs, files in os.walk(top):
        dirs.sort()
        for name in sorted(files):
            if name.endswith('.html'):
                out.append(os.path.relpath(os.path.join(d, name), top))
    return out


def book_stubs(out):
    """A stub at the site's root for each book page, sending the reader on
    to book/, fragment and all."""
    book = os.path.join(out, 'book')
    pages = html_files(book)
    made = 0
    for p in pages:
        if p == 'index.html':
            continue
        stub = os.path.join(out, p)
        if os.path.exists(stub) and STUB_MARK not in read(stub):
            continue
        href = os.path.relpath(os.path.join(book, p), os.path.dirname(stub))
        m = re.search(r'<title>(.*?)</title>', read(os.path.join(book, p)), re.S)
        title = html.unescape(m.group(1).strip()) if m else p
        canon = CANONICAL + 'book/' + p
        # The book's README.html is the same page as book/, which is the
        # address it names as canonical: the stub sends there in one step.
        if p == 'README.html':
            href, canon = 'book/', CANONICAL + 'book/'
        write(stub, STUB.format(title=esc(title), canon=esc(canon), href=esc(href),
                                js=json.dumps(href), mark=STUB_MARK))
        made += 1
    return pages, made


KFS_LINK_RE = re.compile(r'href="%skfs/([^"#]*)(?:#([^"]*))?"' % re.escape(CANONICAL))


def check_book_kfs_links(out, book_pages):
    """Every link of the KDOS book into KDOS from Scratch on this site, as
    mkbook.py --site writes it from kfsgen.py's page ids, names a page of
    DIR/kfs and an id that page has: the two books are rendered by
    different scripts, and a link one makes and the other does not is a
    dead link on the site."""
    kfs = os.path.join(out, 'kfs')
    ids = {}
    bad = []
    for p in book_pages:
        text = read(os.path.join(out, 'book', p))
        for m in KFS_LINK_RE.finditer(text):
            page = m.group(1) or 'index.html'
            path = os.path.join(kfs, page)
            if page not in ids:
                ids[page] = set(re.findall(r'\sid="([^"]+)"', read(path))) \
                    if os.path.isfile(path) else None
            if ids[page] is None or (m.group(2) and m.group(2) not in ids[page]):
                bad.append('book/%s: kfs/%s%s' % (p, page, '#' + m.group(2) if m.group(2) else ''))
    if bad:
        die('links from the KDOS book into KDOS from Scratch that land nowhere:\n  '
            + '\n  '.join(bad))


# ── the books' bar ───────────────────────────────────────────────────────
#
# Each page of both books, rendered by their own scripts, gets the site's
# bar as its first element, made from site/menu.md like the site's own, so
# a reader moves between the site and the books with the same menu. The
# bar scrolls away with the page rather than staying on top of it, so a
# #fragment opened in a book lands with its heading in sight. The bar opens
# with a link past it to the page's first heading, marks the book being
# read in its menu, and gives the page's <head> the description and Open
# Graph card a page of the site has. Everything the bar adds sits between
# BAR_OPEN and BAR_CLOSE, and a run takes out what an earlier one added
# before adding it again.

BAR_OPEN = '<!-- kdos.dev bar -->'
BAR_CLOSE = '<!-- /kdos.dev bar -->'
BAR_RE = re.compile(re.escape(BAR_OPEN) + r'.*?' + re.escape(BAR_CLOSE) + r'\n?', re.S)
BODY_RE = re.compile(r'<body\b[^>]*>')


def bar_markup(site, base, book=None, skip=None):
    """The bar for a page of BOOK ('book' or 'kfs') at BASE below the root,
    with a link past it to the id SKIP. It is not a landmark of its own: a
    book page may have its own <header>, and two banners would be one too
    many; its two menus are each a navigation landmark."""
    r = Html(site, None, base)
    r.book = book
    return ('%s\n<div class="kdbar-space" aria-hidden="true"></div>\n'
            '<div class="kdbar">%s<div class="kdbar__inner">'
            '<a class="kdbar__brand" href="%s"><img src="%s" alt="" width="32" height="32">'
            '<span>KDOS</span></a>'
            '<nav class="kdbar__nav" aria-label="kdos.dev">%s</nav>'
            '<details class="kdbar__menu" data-dd><summary><span class="kdbar__icon" '
            'aria-hidden="true"></span>Menu</summary>'
            '<nav class="kdbar__panel" aria-label="kdos.dev">%s</nav></details>'
            '</div></div>\n%s\n'
            % (BAR_OPEN,
               '<a class="kdbar-skip" href="#%s">Skip to the text</a>' % esc(skip) if skip else '',
               esc(page_href(base, '')), esc(base + 'assets/art/favicon-32.png'),
               r.menu_bar(), r.menu_phone(), BAR_CLOSE))


def bar_head(site, base, version, card=''):
    return ('%s\n%s<script>%s</script>\n<link rel="stylesheet" href="%sassets/bar.css?v=%s">\n'
            '<script src="%sassets/site.js?v=%s" defer></script>\n%s\n'
            % (BAR_OPEN, card, head_script(site.schemes, site.default, site.pairs), base,
               version[0], base, version[1], BAR_CLOSE))


def book_card(site, text, url):
    """The description and the Open Graph and Twitter card of a book page,
    from its <title> and its first paragraph, so a shared link shows what
    a page of the site shows."""
    t = re.search(r'<title>(.*?)</title>', text, re.S)
    title = re.sub(r'\s+', ' ', html.unescape(t.group(1))).strip() if t else 'KDOS'
    para = re.search(r'<main\b.*?<p>(.*?)</p>|<p>(.*?)</p>', text, re.S)
    words = re.sub(r'\s+', ' ', html.unescape(re.sub(r'<[^>]+>', '', next(
        (g for g in (para.groups() if para else ()) if g), '')))).strip()
    if len(words) > 200:
        words = words[:200].rsplit(' ', 1)[0].rstrip(',;:') + '…'
    og = 'social-card.png'
    w, h = site.assets.size('art/' + og)
    meta = [('name', 'description', words), ('property', 'og:type', 'article'),
            ('property', 'og:site_name', 'KDOS'), ('property', 'og:title', title),
            ('property', 'og:description', words), ('property', 'og:url', url),
            ('property', 'og:image', CANONICAL + 'assets/art/' + og),
            ('property', 'og:image:width', str(w)), ('property', 'og:image:height', str(h)),
            ('property', 'og:image:alt', site.assets.art_alt(og)),
            ('name', 'twitter:card', 'summary_large_image'), ('name', 'twitter:title', title),
            ('name', 'twitter:description', words)]
    return ''.join('<meta %s="%s" content="%s">\n' % (k, n, esc(v)) for k, n, v in meta if v)


HEADING_ID_RE = re.compile(r'<h[1-6][^>]*\sid="([^"]+)"')
MAIN_RE = re.compile(r'<main\b([^>]*)>')
TITLE_RE = re.compile(r'<title>(.*?)</title>', re.S)

# A KDOS book page's <title> is its chapter's name alone, which says nothing
# of KDOS in a tab, a search result or a shared card: the site's copy adds
# the book's name, as KDOS from Scratch's own pages already do, and names the
# front page by the book alone. A title that already ends in it is left.
BOOK_NAME = 'The KDOS book'


def book_title(text):
    def name(m):
        t = re.sub(r'\s+', ' ', html.unescape(m.group(1))).strip()
        if t.lower() == BOOK_NAME.lower():
            t = BOOK_NAME
        elif not t.endswith(' · ' + BOOK_NAME):
            t = '%s · %s' % (t, BOOK_NAME)
        return '<title>%s</title>' % esc(t)
    return TITLE_RE.sub(name, text, 1)


def skip_target(text, start):
    """(text, id) for the bar's Skip link: the first heading with an id
    after START, or else the page's <main>, given an id when it has none, so
    a page whose headings carry no ids still lets the keyboard past the bar."""
    first = HEADING_ID_RE.search(text, start)
    if first:
        return text, first.group(1)
    m = MAIN_RE.search(text, start)
    if not m:
        return text, None
    found = re.search(r'\sid="([^"]+)"', m.group(1))
    if found:
        return text, found.group(1)
    return text[:m.start()] + '<main id="kdbar-text"%s>' % m.group(1) + text[m.end():], \
        'kdbar-text'


def inject_bars(out, site):
    version = (hashlib.sha256(bar_css(site).encode('utf-8')).hexdigest()[:10], digest(SCRIPT))
    done = 0
    for top in ('book', 'kfs'):
        root = os.path.join(out, top)
        if not os.path.isdir(root):
            continue
        for p in html_files(root):
            path = os.path.join(root, p)
            if os.path.islink(path):
                continue
            text = BAR_RE.sub('', read(path))
            # The title changes length, so <body> is found after it.
            if top == 'book':
                text = book_title(text)
            b = BODY_RE.search(text)
            if '</head>' not in text or not b:
                die('%s/%s: no </head> or <body> to put the bar in' % (top, p))
            base = '../' * (os.path.join(top, p).count('/'))
            text, skip = skip_target(text, b.end())
            url = CANONICAL + top + '/' + ('' if p in ('index.html', 'README.html') else p)
            head = bar_head(site, base, version, book_card(site, text, url))
            bar = bar_markup(site, base, top, skip)
            text = text[:b.end()] + '\n' + bar + text[b.end():]
            text = text.replace('</head>', head + '</head>', 1)
            # The bar must open the body and its card close the head: put
            # anywhere else, it breaks a tag open or moves the card out of
            # <head>, where no link preview reads it.
            b = BODY_RE.search(text)
            if not b or not text.startswith('\n' + BAR_OPEN, b.end()) or \
                    not 0 <= text.find(head + '</head>') < b.start():
                die('%s/%s: the bar is not where it belongs' % (top, p))
            write(path, text)
            done += 1
    return done


def sitemap(out, site, book_pages):
    """Every page of the site and of both books, each once: a book's
    index.html is its directory, and the KDOS book's README.html is the
    same page as its index.html."""
    urls = [site.pages[s].url for s in sorted(site.pages)]
    for p in book_pages:
        if p == 'README.html' and 'index.html' in book_pages:
            continue
        urls.append(CANONICAL + 'book/' + ('' if p == 'index.html' else p))
    kfs = os.path.join(out, 'kfs')
    if os.path.isdir(kfs):
        for p in html_files(kfs):
            urls.append(CANONICAL + 'kfs/' + ('' if p == 'index.html' else p))
    seen, body = set(), []
    for u in urls:
        if u not in seen:
            seen.add(u)
            body.append('  <url><loc>%s</loc></url>' % esc(u))
    write(os.path.join(out, 'sitemap.xml'),
          '<?xml version="1.0" encoding="UTF-8"?>\n'
          '<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n'
          + '\n'.join(body) + '\n</urlset>\n')
    return len(body)


FEED = 'news/feed.xml'
ATOM_NS = 'http://www.w3.org/2005/Atom'


def atom_feed(site):
    """/news/feed.xml: every release page as an Atom entry, newest first.
    A release page states only the day it was published, so each entry is
    stamped at midnight UTC of that day, and the feed's own <updated> is the
    newest entry's: the file changes only when a release does, never with
    the day the site was built. An entry's id is its page's address, which a
    tag never changes, so a reader that has seen a release never shows it as
    new again."""
    news = site.news()
    if not news:
        return None

    def stamp(p):
        return p.date + 'T00:00:00Z'

    entries = []
    for p in news:
        entries.append(
            '  <entry>\n'
            '    <title>%s</title>\n'
            '    <id>%s</id>\n'
            '    <link rel="alternate" type="text/html" href="%s"/>\n'
            '    <published>%s</published>\n'
            '    <updated>%s</updated>\n'
            '    <summary>%s</summary>\n'
            '  </entry>\n'
            % (esc(p.heading), esc(p.url), esc(p.url), stamp(p), stamp(p),
               esc(plain(p.meta['description']))))
    text = ('<?xml version="1.0" encoding="utf-8"?>\n'
            '<feed xmlns="%s">\n'
            '  <title>KDOS news</title>\n'
            '  <subtitle>%s</subtitle>\n'
            '  <id>%snews/</id>\n'
            '  <link rel="self" type="application/atom+xml" href="%s%s"/>\n'
            '  <link rel="alternate" type="text/html" href="%snews/"/>\n'
            '  <updated>%s</updated>\n'
            '  <author><name>%s</name></author>\n'
            '  <icon>%sassets/art/favicon-32.png</icon>\n'
            % (ATOM_NS, esc(plain(site.pages['news'].meta['description'])), CANONICAL,
               CANONICAL, FEED, CANONICAL, stamp(news[0]), esc(site.values['AUTHOR']),
               CANONICAL)
            + ''.join(entries) + '</feed>\n')
    check_feed(text, news)
    return text


def check_feed(text, news):
    """The feed parses as XML, is Atom, and holds one entry per release page
    in the order site.news() gives: a feed a reader rejects, or one that
    lost a release, fails the run that wrote it, --check included."""
    import xml.etree.ElementTree as ET
    try:
        root = ET.fromstring(text.encode('utf-8'))
    except ET.ParseError as e:
        die('%s: not well-formed XML: %s' % (FEED, e))
    if root.tag != '{%s}feed' % ATOM_NS:
        die('%s: the root is %s, not an Atom <feed>' % (FEED, root.tag))
    ids = [e.findtext('{%s}id' % ATOM_NS) for e in root.findall('{%s}entry' % ATOM_NS)]
    if ids != [p.url for p in news]:
        die('%s: its entries %s are not the release pages %s, newest first'
            % (FEED, ids, [p.url for p in news]))
    for e in root.findall('{%s}entry' % ATOM_NS):
        for tag in ('title', 'updated', 'summary'):
            if not (e.findtext('{%s}%s' % (ATOM_NS, tag)) or '').strip():
                die('%s: the entry %s has no <%s>' % (FEED, e.findtext('{%s}id' % ATOM_NS), tag))


# The terminal names the address asked for once site.js has read it from
# location.pathname into each data-404-path; {path} is what it says before.
NOT_FOUND = '''<header class="pagehead"><div class="wrap"><div class="pagehead__main">
<h1 id="not-found">404: nothing here</h1>
<div class="pagehead__lede"><p>The page you asked for is not on kdos.dev.</p></div>
</div></div></header>
<section class="section section--not-found" aria-label="Where to go instead">
<div class="wrap notfound">
<div class="notfound__text">
<div class="term term--small"><pre class="term__body" tabindex="0"><span class="term__prompt">kdos@kdos:~ λ</span> cd <span data-404-path>{path}</span>
bash: cd: <span data-404-path>{path}</span>: No such file or directory
<span class="term__prompt">kdos@kdos:~ λ</span> <span class="term__cursor" aria-hidden="true"></span></pre></div>
<p>The KDOS book is at <a href="/book/">/book/</a> and <em>KDOS from Scratch</em> at
<a href="/kfs/">/kfs/</a>, or start again from <a href="/">the homepage</a>.</p>
</div>
{penguin}
</div>
</section>'''


def out_path(slug):
    return (slug + '/' if slug else '') + 'index.html'


def render_pages(site):
    """{path under DIR: html} for every page of the site and its 404 page."""
    og = 'social-card.png'
    ow, oh = site.assets.size('art/' + og)

    def slots_for(r, base, title, description, canon, body_html, robots, kind, slug):
        s = dict(site.values)
        s.update({
            'base': base,
            'home': page_href(base, ''),
            'title': esc(title),
            'description': esc(plain(description)),
            'canonical': canon,
            'robots': robots,
            'og_type': 'article' if kind == 'news' else 'website',
            'og_image': CANONICAL + 'assets/art/' + og,
            'og_image_w': str(ow),
            'og_image_h': str(oh),
            'og_image_alt': esc(site.assets.art_alt(og)),
            'palette': palette_css(site.schemes, site.default),
            'head_script': head_script(site.schemes, site.default, site.pairs, r.preload),
            'default_accent': site.default,
            'theme_color': '#' + [x for x in site.schemes
                                  if x['name'] == site.default][0]['hex']['deep'],
            'css': base + 'assets/site.css?v=' + digest(STYLE),
            'js': base + 'assets/site.js?v=' + digest(SCRIPT),
            'menu': r.menu_bar(),
            'menu_phone': r.menu_phone(),
            'menu_foot': r.menu_foot(),
            'page_kind': kind,
            'page_slug': slug,
            'body': body_html,
            'crt_pairs': ' '.join(site.pairs),
            'feed': ('<link rel="alternate" type="application/atom+xml" title="KDOS news" '
                     'href="%s%s">' % (base, FEED)) if site.news() else '',
        })
        return s

    out = {}
    for slug in sorted(site.pages):
        p = site.pages[slug]
        r = Html(site, p)
        body = r.body()
        out[out_path(slug)] = render_template(
            slots_for(r, p.base, p.meta['title'], p.meta['description'], p.url, body,
                      'index,follow', p.kind, slug or 'home'), 'site/template.html')
    # The 404 page is served at whatever address was asked for, so its own
    # links and assets are rooted at the site's root, not relative.
    r = Html(site, None, '/')
    out['404.html'] = render_template(
        slots_for(r, '/', 'Not found · KDOS', site.pages[''].meta['description'], CANONICAL,
                  NOT_FOUND.format(path='/that/page', penguin=r.accent_img(
                      'penguin', 'notfound__penguin', False, alt='')),
                  'noindex', 'page', 'not-found'),
        'site/template.html')
    return out


def build_site(out, site, pages, feed):
    for name, text in pages.items():
        write(os.path.join(out, name), text)
    if feed:
        write(os.path.join(out, FEED), feed)
    copy_assets(out, site)
    write(os.path.join(out, 'robots.txt'),
          'User-agent: *\nAllow: /\n\nSitemap: %ssitemap.xml\n' % CANONICAL)
    stubs, book = 0, []
    if os.path.isdir(os.path.join(out, 'book')):
        clash = [s for s in site.pages if s and os.path.isdir(os.path.join(out, 'book', s))]
        if clash:
            die('site/pages: %s is also a directory of the KDOS book, whose root stubs '
                'would land in it' % ', '.join(clash))
        book, stubs = book_stubs(out)
        if os.path.isdir(os.path.join(out, 'kfs')):
            check_book_kfs_links(out, book)
    if os.path.isdir(os.path.join(out, 'kfs')):
        lost = sorted(p for p in site.kfs_links if not os.path.isfile(os.path.join(out, p)))
        if lost:
            die('links of the site into KDOS from Scratch that land nowhere: ' + ', '.join(lost))
    bars = inject_bars(out, site)
    return stubs, bars, sitemap(out, site, book)


OFFSITE = re.compile(r'(https?:)?//')


def check_requests(pages, site):
    """No page of the site, and nothing the bar adds to the books, loads
    anything from another host: a script, stylesheet, font or picture is
    a file of the site. Links a reader follows, and the canonical and
    OpenGraph addresses, are not requests."""
    pages = dict(pages)
    pages['the books\' bar'] = bar_head(site, '', ('', '')) + bar_markup(site, '')
    for name, text in pages.items():
        for tag in re.finditer(r'<(script|link|img|iframe|source|video|audio)\b[^>]*>', text):
            t = tag.group(0)
            if t.startswith('<link') and re.search(r'rel="(canonical|alternate)"', t):
                continue
            for m in re.finditer(r'\b(src|href|srcset)="([^"]*)"', t):
                for url in (u.strip().split(' ')[0] for u in m.group(2).split(',')):
                    if OFFSITE.match(url):
                        die('%s: <%s> loads %s from another host' % (name, tag.group(1), url))
        for m in re.finditer(r'url\(\s*[\'"]?([^\'")]*)', text):
            if OFFSITE.match(m.group(1)):
                die('%s: url(%s) is on another host' % (name, m.group(1)))
    for path, css in ((STYLE, read(STYLE)), (BAR_STYLE, bar_css(site))):
        for m in re.finditer(r'url\(\s*[\'"]?([^\'")]*)', css):
            if OFFSITE.match(m.group(1)):
                die('%s: url(%s) is on another host' % (rel(path), m.group(1)))
        if '@import' in css:
            die('%s: @import' % rel(path))
    if re.search(r'\b(fetch|XMLHttpRequest|WebSocket|EventSource|sendBeacon)\b', read(SCRIPT)):
        die('site/site.js: asks the network for something')


def main():
    ap = argparse.ArgumentParser(description="Write README.md and kdos.dev's pages "
                                             'from site/.')
    ap.add_argument('--out', default=None, help='the site directory (default build/site)')
    ap.add_argument('--check', action='store_true',
                    help='write no README.md; exit 1 with a diff when it differs')
    a = ap.parse_args()
    rc = 0
    try:
        schemes, default = read_schemes()
        check_art_inputs(schemes, default)
        check_contrast(schemes)
        check_derived(schemes)
        pairs = crt_pairs()
        values = facts(schemes, default)
        assets = Assets()
        site = Site(values, assets, schemes, default, pairs)
        pages = render_pages(site)
        feed = atom_feed(site)
        readme = Readme(site).render()
        bar_markup(site, '')
        site.verify({slug: set(re.findall(r'\sid="([^"]+)"', pages[out_path(slug)]))
                     for slug in site.pages}, md_ids(readme))
        check_requests(pages, site)
        if a.check:
            have = read(README) if os.path.exists(README) else ''
            if have != readme:
                sys.stdout.writelines(difflib.unified_diff(
                    have.splitlines(True), readme.splitlines(True),
                    'README.md', 'README.md (from site/)'))
                print('mksite: README.md is not what site/ makes; run `make site`',
                      file=sys.stderr)
                rc = 1
        else:
            write(README, readme)
        out = a.out if a.out else (None if a.check else os.path.join(ROOT, 'build', 'site'))
        if out:
            stubs, bars, urls = build_site(out, site, pages, feed)
            print('mksite: %s: %d pages, %d redirect stubs, %d book pages with the bar, '
                  '%d sitemap entries, %d feed entries'
                  % (out, len(site.pages), stubs, bars, urls, len(site.news()) if feed else 0))
        if not a.check:
            print('mksite: README.md written')
        elif not rc:
            print('mksite: README.md matches site/')
    except SiteError as e:
        print('mksite: ' + str(e), file=sys.stderr)
        return 1
    return rc


if __name__ == '__main__':
    sys.exit(main())
