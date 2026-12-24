#!/usr/bin/env python3
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   genkeymaps — the console keymap for every XKB layout, key by key
# ---------------------------------
#
#   genkeymaps.py [--fs build/fs]            rewrite kb_keymaps.c beside it
#   genkeymaps.py [--fs build/fs] --check    exit 1 when kb_keymaps.c differs
#   genkeymaps.py [--fs build/fs] --report   one line per row, with its score
#
# Run by hand after a build that moves kbd or xkeyboard-config; kb_keymaps.c
# is committed and the build never runs this. It needs a built tree and
# docker: it chroots into the read-only tree in an alpine container with no
# network, so the XKB keymaps are compiled by the tree's libxkbcommon from
# the tree's xkeyboard-config, and every console map is read by the tree's
# `loadkeys -m -u`, the call and the -u the initramfs makes at the LUKS
# prompt. --inner is that call.
#
# For every layout and every variant of evdev.lst, the character XKB types on
# each key of the typing block at each level (plain, Shift, AltGr,
# Shift+AltGr) is compared with the character each candidate console map puts
# on the same kernel keycode at the same level. A character is judged at its
# primary position: its lowest level, the main block before the 102nd and the
# Japanese keys. AltGr levels count only when the console map has AltGr on
# the key XKB uses for ISO_Level3_Shift. The row takes the map with the
# fewest misses, a miss being a printable ASCII character, or a non-ASCII
# one the layout types on the plain or Shift level (the umlauts, £, §), that
# it types differently; both weigh the same, so French takes `fr-pc` (`~`
# only) over the 7-bit `fr` (no ASCII, but é è à ç ù and five more). Equal
# misses keep the map with fewer of them ASCII, then the map CURATED names
# for the layout, then a map named after it, then `us`, and only then the
# map with the fewest keys and the fewest AltGr characters typed
# differently: a map of another country that matches a few more AltGr keys
# is not worth the console a person does not recognise.
#
# A LAYOUT IS LATIN when XKB puts at least 20 of a..z on its plain and Shift
# levels. A non-Latin layout types a script the console does not start in,
# so it is not scored: it takes the CURATED map of its variant or of its
# layout, else `us`, and the row says it is not Latin. No name is guessed
# from the layout's: kbd's `et` is Estonian where XKB's is Amharic, and its
# `la-latin1` Latin American where XKB's `la` is Lao.
#
# Candidates are the map names under keymaps/i386 outside include/, each
# measured as `loadkeys` loads it by name: a name kbd ships twice (cz, es, trf)
# is the first file of its alphabetically sorted walk of the keymaps
# tree, the same file the initramfs loads, so the table judges the map that
# is really typed on.
#
# Each row of kb_keymaps.c records, beside the map, the printable ASCII
# characters that map types differently from the layout or that the layout
# has no key for, and the non-ASCII characters it types alike;
# kb_keymap_misses reads them to say whether a passphrase set in the session
# can be typed at the boot prompt.

import argparse
import ctypes
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
OUT = os.path.join(HERE, 'kb_keymaps.c')

# Kernel keycodes of the typing block: digits row, three letter rows, space,
# the 102nd key (86), and the Japanese RO (89) and Yen (124) keys.
KEYS = list(range(2, 14)) + list(range(16, 28)) + list(range(30, 42)) + \
    list(range(43, 54)) + [57, 86, 89, 124]
LEVELS = ['plain', 'shift', 'altgr', 'shift_altgr']
K_ALTGR = 0xf701
XKB_ISO_LEVEL3_SHIFT = 0xfe03
ASCII = [chr(c) for c in range(0x20, 0x7f)]

# The preferred maps: a tie between equal scores keeps these, and a layout
# that is not Latin takes its own row here, or `us`.
CURATED = {
    ('us', 'dvorak'): 'dvorak', ('us', 'dvorak-l'): 'dvorak-l',
    ('us', 'dvorak-r'): 'dvorak-r', ('us', 'dvp'): 'dvorak-programmer',
    ('us', 'intl'): 'us-acentos', ('us', 'colemak'): 'en-latin9',
    ('us', 'colemak_dh'): 'mod-dh-ansi-us', ('gb', 'dvorak'): 'dvorak-uk',
    ('gb', 'dvorakukp'): 'dvorak-ukp', ('gb', 'colemak_dh'): 'mod-dh-iso-uk',
    ('de', 'nodeadkeys'): 'de-latin1-nodeadkeys', ('de', 'neo'): 'neo',
    ('de', 'dvorak'): 'dvorak-de', ('ch', 'fr'): 'fr_CH-latin1',
    ('fr', 'bepo'): 'fr-bepo', ('fr', 'bepo_latin9'): 'fr-bepo-latin9',
    ('fr', 'afnor'): 'fr-afnor', ('fr', 'latin9'): 'fr-latin9',
    ('fr', 'dvorak'): 'dvorak-fr', ('es', 'dvorak'): 'dvorak-es',
    ('latam', 'dvorak'): 'dvorak-la', ('no', 'dvorak'): 'dvorak-no',
    ('se', 'dvorak'): 'dvorak-sv-a1', ('ca', 'fr-dvorak'): 'dvorak-ca-fr',
    ('ee', 'nodeadkeys'): 'et-nodeadkeys', ('rs', 'latin'): 'sr-latin',
    ('ru', 'bak'): 'bashkir', ('ru', 'tt'): 'ttwin_alt-UTF-8',
    ('sk', 'qwerty'): 'sk-qwerty', ('bg', 'phonetic'): 'bg_pho-utf8',
    ('tr', 'f'): 'trf', ('tr', 'alt'): 'tralt',
    ('us', ''): 'us', ('gb', ''): 'uk', ('de', ''): 'de-latin1',
    ('fr', ''): 'fr-latin1', ('dk', ''): 'dk-latin1', ('no', ''): 'no-latin1',
    ('pt', ''): 'pt-latin1', ('ch', ''): 'sg-latin1', ('si', ''): 'slovene',
    ('hr', ''): 'croat', ('latam', ''): 'la-latin1', ('br', ''): 'br-abnt2',
    ('se', ''): 'sv-latin1', ('ee', ''): 'et', ('ca', ''): 'cf',
    ('rs', ''): 'sr-cy', ('kz', ''): 'kazakh', ('kg', ''): 'kyrgyz',
    ('ir', ''): 'fa', ('jp', ''): 'jp106', ('sk', ''): 'sk-qwertz',
    ('tr', ''): 'trq', ('bg', ''): 'bg_bds-utf8', ('tj', ''): 'tj_alt-UTF8',
    ('ru', ''): 'ru', ('ua', ''): 'ua', ('by', ''): 'by', ('gr', ''): 'gr',
    ('il', ''): 'il', ('mk', ''): 'mk', ('ge', ''): 'ge',
}


def host(args):
    fs = os.path.abspath(args.fs)
    if not os.path.isfile(os.path.join(fs, 'usr/share/X11/xkb/rules/'
                                       'evdev.lst')):
        print('genkeymaps: %s is not a built tree' % fs, file=sys.stderr)
        return 2
    cmd = ['docker', 'run', '--rm', '--network', 'none',
           '-v', fs + ':/fs:ro', '-v', HERE + ':/fs/tmp:ro',
           '--tmpfs', '/fs/root', 'alpine:3', 'chroot', '/fs',
           '/usr/bin/env', '-i', 'PATH=/usr/bin:/usr/sbin:/bin',
           'HOME=/root', 'TMPDIR=/root', '/usr/bin/python3', '-I',
           '/tmp/genkeymaps.py', '--inner'] + \
        (['--report'] if args.report else [])
    p = subprocess.run(cmd, capture_output=True, text=True)
    if p.returncode != 0:
        sys.stderr.write(p.stderr)
        return 2
    if args.report:
        sys.stdout.write(p.stdout)
        return 0
    if args.check:
        with open(OUT, encoding='utf-8') as f:
            if f.read() != p.stdout:
                print('genkeymaps: %s differs from the tree; run '
                      'genkeymaps.py' % OUT, file=sys.stderr)
                return 1
        return 0
    with open(OUT, 'w', encoding='utf-8') as f:
        f.write(p.stdout)
    return 0


# ---- inside the chroot ------------------------------------------------------

class RuleNames(ctypes.Structure):
    _fields_ = [('rules', ctypes.c_char_p), ('model', ctypes.c_char_p),
                ('layout', ctypes.c_char_p), ('variant', ctypes.c_char_p),
                ('options', ctypes.c_char_p)]


class Xkb:
    def __init__(self):
        x = ctypes.CDLL('libxkbcommon.so.0')
        x.xkb_context_new.restype = ctypes.c_void_p
        x.xkb_context_new.argtypes = [ctypes.c_int]
        x.xkb_context_set_log_level.argtypes = [ctypes.c_void_p,
                                                ctypes.c_int]
        x.xkb_keymap_new_from_names.restype = ctypes.c_void_p
        x.xkb_keymap_new_from_names.argtypes = [
            ctypes.c_void_p, ctypes.POINTER(RuleNames), ctypes.c_int]
        x.xkb_keymap_unref.argtypes = [ctypes.c_void_p]
        x.xkb_keymap_mod_get_index.restype = ctypes.c_uint32
        x.xkb_keymap_mod_get_index.argtypes = [ctypes.c_void_p,
                                               ctypes.c_char_p]
        x.xkb_state_new.restype = ctypes.c_void_p
        x.xkb_state_new.argtypes = [ctypes.c_void_p]
        x.xkb_state_unref.argtypes = [ctypes.c_void_p]
        x.xkb_state_update_mask.restype = ctypes.c_int
        x.xkb_state_update_mask.argtypes = [ctypes.c_void_p] + \
            [ctypes.c_uint32] * 6
        x.xkb_state_key_get_utf32.restype = ctypes.c_uint32
        x.xkb_state_key_get_utf32.argtypes = [ctypes.c_void_p,
                                              ctypes.c_uint32]
        x.xkb_state_key_get_level.restype = ctypes.c_uint32
        x.xkb_state_key_get_level.argtypes = [ctypes.c_void_p,
                                              ctypes.c_uint32,
                                              ctypes.c_uint32]
        x.xkb_state_key_get_one_sym.restype = ctypes.c_uint32
        x.xkb_state_key_get_one_sym.argtypes = [ctypes.c_void_p,
                                                ctypes.c_uint32]
        self.x = x
        self.ctx = x.xkb_context_new(0)
        if not self.ctx:
            raise SystemExit('genkeymaps: xkb_context_new failed')
        x.xkb_context_set_log_level(self.ctx, 10)

    def table(self, layout, variant):
        """({(kernel keycode, level): codepoint}, the AltGr keycode or
        None), or (None, None) when the keymap does not compile."""
        x = self.x
        names = RuleNames(b'evdev', b'pc105', layout.encode(),
                          variant.encode() if variant else None, None)
        km = x.xkb_keymap_new_from_names(self.ctx, ctypes.byref(names), 0)
        if not km:
            return None, None
        bit = {}
        for m in ('Shift', 'Mod5', 'LevelThree'):
            i = x.xkb_keymap_mod_get_index(km, m.encode())
            bit[m] = 0 if i == 0xffffffff else (1 << i)
        masks = [0, bit['Shift'], bit['Mod5'] | bit['LevelThree'],
                 bit['Shift'] | bit['Mod5'] | bit['LevelThree']]
        st = x.xkb_state_new(km)
        out = {}
        altgr = None
        # The AltGr a person presses: Right Alt (kernel 100) first, then any
        # other real key with ISO_Level3_Shift. The LVL3 slot (kernel 84) is
        # xkeyboard-config's virtual key and no keyboard has it.
        for kc in [100] + [k for k in range(1, 128) if k not in (84, 100)]:
            if x.xkb_state_key_get_one_sym(st, kc + 8) == \
                    XKB_ISO_LEVEL3_SHIFT:
                altgr = kc
                break
        for lv, mask in enumerate(masks):
            x.xkb_state_update_mask(st, mask, 0, 0, 0, 0, 0)
            for kc in KEYS:
                if x.xkb_state_key_get_level(st, kc + 8, 0) != lv:
                    continue
                cp = x.xkb_state_key_get_utf32(st, kc + 8)
                if cp >= 0x20 and cp != 0x7f:
                    out[(kc, lv)] = cp
        x.xkb_state_unref(st)
        x.xkb_keymap_unref(km)
        return out, altgr


def console_map(name):
    """{level name: [keysym by keycode]}, or None when it does not load."""
    p = subprocess.run(['loadkeys', '-m', '-u', name], capture_output=True,
                       text=True)
    if p.returncode != 0:
        return None
    maps = {}
    for m in re.finditer(r'(\w+)_map\[NR_KEYS\] = \{([^}]*)\}', p.stdout):
        maps[m.group(1)] = [int(v, 16) for v in
                            re.findall(r'0x[0-9a-f]+', m.group(2))]
    return maps if maps.get('plain') else None


def vt_char(v):
    if v is None:
        return None
    if v < 0xf000:
        return v
    typ, val = (v >> 8) & 0x0f, v & 0xff
    if typ in (0, 0x0b) and val >= 0x20 and val != 0x7f:
        return val
    return None


def candidates(root):
    out = set()
    for d, subs, files in os.walk(os.path.join(root, 'i386')):
        subs[:] = [x for x in subs if x != 'include']
        for f in files:
            m = re.match(r'(.+)\.map(\.gz|\.bz2|\.xz|\.zst)?$', f)
            if m:
                out.add(m.group(1))
    return sorted(out)


def evdev_rows(path):
    rows = []
    sect = None
    with open(path, encoding='utf-8') as f:
        for line in f:
            s = line.strip()
            if s.startswith('!'):
                sect = s[1:].strip()
                continue
            if not s or sect not in ('layout', 'variant'):
                continue
            name, _, rest = s.partition(' ')
            if sect == 'layout':
                rows.append((name, ''))
            else:
                lay = rest.strip().split(':', 1)[0]
                rows.append((lay, name))
    return rows


def score(xt, xaltgr, primary, vt):
    plain = vt['plain']
    has_altgr = xaltgr is not None and xaltgr < len(plain) and \
        plain[xaltgr] == K_ALTGR

    def console(kc, lv):
        if lv >= 2 and not has_altgr:
            return None
        arr = vt.get(LEVELS[lv])
        return vt_char(arr[kc]) if arr and kc < len(arr) else None

    abad, ubad, nbad, kbad = [], 0, 0, 0
    same = []
    for cp, (kc, lv) in primary.items():
        if console(kc, lv) == cp:
            if cp >= 0x80:
                same.append(cp)
            continue
        if cp < 0x80:
            abad.append(cp)
        elif lv < 2:
            ubad += 1
        else:
            nbad += 1
    for (kc, lv), cp in xt.items():
        if (lv < 2 or xaltgr is not None) and cp < 0x80 and \
                console(kc, lv) != cp:
            kbad += 1
    return (len(abad), ubad, kbad, nbad), sorted(same)


def rank(name, curated, layout):
    if name == curated:
        return 0
    if name in (layout, layout + '-latin1') or \
            name.startswith(layout + '-') or name.startswith(layout + '_'):
        return 1
    return 2 if name == 'us' else 3


def cstr(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') \
        .replace('?', '\\?') + '"'


def inner(args):
    share = '/usr/share'
    names = candidates(os.path.join(share, 'keymaps'))
    vts = {}
    for n in names:
        m = console_map(n)
        if m:
            vts[n] = m
    xkb = Xkb()
    rows = []
    for lay, var in evdev_rows(os.path.join(share, 'X11/xkb/rules/'
                                            'evdev.lst')):
        xt, xaltgr = xkb.table(lay, var)
        if xt is None:
            continue
        letters = {chr(cp) for (kc, lv), cp in xt.items() if lv < 2}
        latin = sum(ch in letters for ch in
                    'abcdefghijklmnopqrstuvwxyz') >= 20
        primary = {}
        for (kc, lv), cp in sorted(xt.items(),
                                   key=lambda t: (t[0][1], t[0][0] in
                                                  (86, 89, 124), t[0][0])):
            if lv >= 2 and xaltgr is None:
                continue
            primary.setdefault(cp, (kc, lv))
        cur = CURATED.get((lay, var)) or CURATED.get((lay, ''))
        if not latin:
            vt = next((n for n in (CURATED.get((lay, var)),
                                   CURATED.get((lay, '')))
                       if n in vts), 'us')
            rows.append((lay, var, vt, False, '', '', None))
            continue
        best = None
        for n in sorted(vts):
            sc, same = score(xt, xaltgr, primary, vts[n])
            key = (sc[0] + sc[1], sc[0], rank(n, cur, lay)) + sc[2:] + \
                (len(n), n)
            if best is None or key < best[0]:
                best = (key, n, same)
        key, vt, same = best
        bad = sorted((set(ASCII) - {chr(cp) for cp in primary}) |
                     set(differs(xt, xaltgr, primary, vts[vt])))
        rows.append((lay, var, vt, True, ''.join(bad),
                     ''.join(chr(c) for c in same), (key[1], key[0] - key[1]) + key[3:5]))
    if args.report:
        for lay, var, vt, latin, bad, same, sc in rows:
            print('%s\t%s\t%s\t%s\t%s\t%s' % (lay, var, vt,
                                              'latin' if latin else 'other',
                                              bad, '' if sc is None else
                                              ' '.join(map(str, sc))))
        return 0
    emit(rows)
    return 0


def differs(xt, xaltgr, primary, vt):
    plain = vt['plain']
    has_altgr = xaltgr is not None and xaltgr < len(plain) and \
        plain[xaltgr] == K_ALTGR
    out = []
    for cp, (kc, lv) in primary.items():
        if cp >= 0x80:
            continue
        c = None
        if lv < 2 or has_altgr:
            arr = vt.get(LEVELS[lv])
            c = vt_char(arr[kc]) if arr and kc < len(arr) else None
        if c != cp:
            out.append(chr(cp))
    return out


def emit(rows):
    w = sys.stdout.write
    w('''/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kb_keymaps — the console keymap for every XKB layout and variant
 *
 * WRITTEN BY genkeymaps.py FROM A BUILT TREE; DO NOT EDIT. Its header says
 * how each row is chosen and what its fields mean; `genkeymaps.py --check`
 * fails while this file differs from what the tree's kbd and
 * xkeyboard-config give. kb_keymap.c reads it.
 * ---------------------------------
 */

#include "kbase.h"

extern const KbKeymap kb_keymap_rows[];
extern const size_t kb_keymap_nrows;

const KbKeymap kb_keymap_rows[] = {
''')
    for lay, var, vt, latin, bad, same, _ in rows:
        w('\t{ %s, %s, %s, %d, %s, %s },\n'
          % (cstr(lay), cstr(var), cstr(vt), 1 if latin else 0, cstr(bad),
             cstr(same)))
    w('''};

const size_t kb_keymap_nrows = sizeof(kb_keymap_rows) / sizeof(kb_keymap_rows[0]);
''')


def main():
    ap = argparse.ArgumentParser(description='the console keymap for every '
                                 'XKB layout, key by key')
    ap.add_argument('--fs', default=os.path.join(TREE, 'build', 'fs'))
    ap.add_argument('--check', action='store_true')
    ap.add_argument('--report', action='store_true')
    ap.add_argument('--inner', action='store_true')
    args = ap.parse_args()
    sys.exit(inner(args) if args.inner else host(args))


if __name__ == '__main__':
    main()
