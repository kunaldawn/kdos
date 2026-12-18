#!/usr/bin/env python3
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   clicheck — KDOS's command lines keep one convention, and their
#   completions offer the verbs the programs have
# ---------------------------------
#
#     clicheck.py [--root DIR] [--only convention|completion|options] [--keep DIR]
#     clicheck.py --self-test
#
# It compiles kpkg, the kdos-tools binary (kdos, ksvc, service,
# kdos-bootctl), kdos-pack and kdos-appbox (kdos-appbox, kdos-box) with the
# host's cc, and kdos-boxsock where pkg-config finds wayland-client and the
# security-context protocol, into a temporary directory (--keep DIR keeps
# them there), and then makes three checks. Exit status 1 when any finds
# anything, 2 when it cannot build what it checks.
#
# THE CONVENTION. Every program it builds answers the same way:
#
#   - `help`, `--help` and `-h` print the usage on standard output, nothing
#     on standard error, and exit 0: asking for help is not a mistake, and a
#     script tests a program's presence by the status;
#   - a usage error (no command, an unknown command or option, a missing
#     operand) prints on standard error, nothing on standard output, and
#     exits 2, so a pipeline never reads a usage text as an answer;
#   - kpkg's install, remove, fetch and binhost keep exit 1 for a missing
#     operand. They are what an installed release's `kdos update` runs, and
#     the statuses it reads are a contract with every machine in the field
#     (plan.v0.3.md, "the v0.2 client contract").
#
# `kdos <unknown>` is not held to it: its documented status is 1, and only
# the subcommands' own usage errors are 2 (kdos-command.md, Synopsis).
#
# THE COMPLETIONS. For kdos, kdos update, kdos app, kpkg, ksvc, kdos-appbox,
# kdos-box and kdos-bootctl, the verbs the program has (its dispatch, or the
# usage it prints) are compared with the words its bash completion offers in
# that position, and, for the three with one, its zsh completion; for kdos,
# with the subcommand table of docs/kdos/04-programs/kdos-command.md too. A
# verb on one side only is drift: a completion that does not offer a verb
# hides it, and one that offers a verb the program does not have offers a
# typo. The few words a program takes but does not print in its usage, the
# supervisor's verbs ksvc gives the init scripts, are named in WORDS below.
#
# THE OPTIONS, read from the source rather than a binary: each `kdos update`
# verb's options, as the function that parses that verb compares its
# arguments, against the word list of that verb's arm in the bash
# completion, and kinstall's options (installer/main.c main()) against its
# completion's last word list. An option on one side only is drift.
#
# --self-test runs the convention and completion checks against a stub
# program and lists made to be wrong, and the options check against copies of
# the sources with one option planted or removed, and fails unless each wrong
# one is reported: a check that cannot fail is not a check.
# ---------------------------------

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

STD = ["-O2", "-std=gnu11", "-D_GNU_SOURCE", "-Wall", "-Wextra"]
LIBS = "src/libs"
INC = ["-I" + LIBS + "/" + l for l in
       ("libkbase", "libkcolor", "libktui", "libkxdg", "libkpkg", "libkbuild",
        "libkproc", "libksig", "libkpack")]


def globs(root, *pats):
    out = []
    for p in pats:
        d, _, suffix = p.rpartition("/")
        full = os.path.join(root, d)
        if suffix == "*.c":
            out += sorted(os.path.join(full, f) for f in os.listdir(full)
                          if f.endswith(".c"))
        else:
            out.append(os.path.join(root, p))
    return out


# Each program, the sources it is built from (selftest.sh's lines), and the
# names it is linked under.
BUILDS = [
    ("kdos-kpkg", ["-Isrc/system/kdos-kpkg"],
     ["src/system/kdos-kpkg/*.c", LIBS + "/libkbase/*.c", LIBS + "/libkpkg/*.c",
      LIBS + "/libksig/*.c", LIBS + "/libksig/monocypher/*.c"], [],
     ["kpkg"]),
    ("kdos-tools", ["-Isrc/system/kdos-tools"],
     ["src/system/kdos-tools/*.c", LIBS + "/libkbase/*.c",
      LIBS + "/libkcolor/*.c", LIBS + "/libkpkg/*.c", LIBS + "/libkxdg/*.c",
      LIBS + "/libkproc/*.c", LIBS + "/libksig/*.c",
      LIBS + "/libksig/monocypher/*.c", LIBS + "/libkpack/*.c",
      LIBS + "/libkbuild/kb_json.c"], ["-ldl"],
     ["kdos", "ksvc", "service", "kdos-bootctl"]),
    ("kdos-pack", [],
     ["src/system/kdos-pack/main.c", LIBS + "/libkbase/*.c",
      LIBS + "/libksig/*.c", LIBS + "/libksig/monocypher/*.c",
      LIBS + "/libkpkg/*.c", LIBS + "/libkpack/*.c"], [], []),
    ("kdos-appbox", ["-Isrc/system/kdos-appbox"],
     ["src/system/kdos-appbox/*.c", LIBS + "/libkbase/*.c",
      LIBS + "/libktui/*.c", LIBS + "/libkcolor/*.c", LIBS + "/libkxdg/*.c"],
     [], ["kdos-box"]),
]

# ── the convention ────────────────────────────────────────────────────────

# (program, words) the program must answer as help, and as a usage error.
HELP = {
    "kpkg": [["--help"], ["-h"], ["help"]],
    "ksvc": [["--help"], ["-h"], ["help"]],
    "service": [["--help"], ["-h"], ["help"]],
    "kdos-pack": [["--help"], ["-h"], ["help"]],
    "kdos-appbox": [["--help"], ["-h"], ["help"]],
    "kdos-box": [["--help"], ["-h"], ["help"]],
    "kdos-boxsock": [["--help"], ["-h"]],
    "kdos": [["--help"], ["-h"], ["help"], ["search", "--help"]],
}
USAGE = {
    "kpkg": [[], ["frobnicate"], ["--frobnicate"], ["--root"], ["info"],
             ["meta"], ["recipe-hash"], ["verify"], ["index"], ["keygen"],
             ["sign"], ["verify-index"], ["verify-pkg"], ["delta"],
             ["apply-delta"], ["store"], ["check"], ["-f", "list"]],
    "ksvc": [[], ["frobnicate"], ["--frobnicate"], ["status"], ["start"],
             ["--user"], ["stop-supervised"], ["check"],
             ["status", "bad/name"]],
    "service": [[], ["frobnicate"], ["frobnicate", "sshd"], ["restart"]],
    "kdos-pack": [[], ["frobnicate"], ["--frobnicate"], ["build"], ["info"],
                  ["verify"], ["sign"], ["index"], ["keygen"], ["uuid"],
                  ["image"], ["imagehash"], ["delta"], ["apply"],
                  ["restamp"], ["extract-meta"]],
    "kdos-appbox": [[], ["frobnicate"], ["--frobnicate"], ["--box"], ["run"],
                    ["open"], ["install"], ["uninstall"], ["export"],
                    ["import"], ["keeper"], ["update"],
                    ["update", "--all", "app.x"]],
    "kdos-box": [[], ["frobnicate"]],
    "kdos-boxsock": [[], ["--frobnicate"], ["-x", "app.x"],
                     ["app.x", "app.x.y", "z"], ["-s", "bogus", "app.x"]],
    "kdos": [["search"], ["search", "--frobnicate", "x"]],
}
# kpkg's verbs that an installed release's `kdos update` runs: a missing
# operand keeps exit 1, the usage still goes to stderr.
FROZEN = {"kpkg": [["install"], ["remove"], ["fetch"], ["binhost"]]}


def run(bindir, prog, words, home):
    env = {"PATH": bindir + ":/usr/bin:/bin", "HOME": home,
           "XDG_RUNTIME_DIR": os.path.join(home, "run"),
           "XDG_CONFIG_HOME": os.path.join(home, ".config"),
           "KPKG_CONF": "/nonexistent", "PKGDB_DIR": os.path.join(home, "db"),
           "PORT_REPO": os.path.join(home, "ports"), "LC_ALL": "C.UTF-8"}
    try:
        p = subprocess.run([os.path.join(bindir, prog)] + words, env=env,
                           stdin=subprocess.DEVNULL, capture_output=True,
                           timeout=30)
    except subprocess.TimeoutExpired:
        return None, b"", b""
    return p.returncode, p.stdout, p.stderr


def convention(bindir, progs, help_, usage, frozen):
    """Every probe that answers otherwise than the convention says, as a
    line naming the program, the words and what came back."""
    bad = []
    home = tempfile.mkdtemp(prefix="clicheck-home.")
    os.makedirs(os.path.join(home, "run"), mode=0o700)
    try:
        for prog in progs:
            for words in help_.get(prog, []):
                rc, out, err = run(bindir, prog, words, home)
                if rc != 0 or not out.strip() or err.strip():
                    bad.append(f"{prog} {' '.join(words)}: help must be "
                               f"stdout and 0; got exit {rc}, "
                               f"{len(out.splitlines())} lines out, "
                               f"{len(err.splitlines())} on stderr")
            for words, want in ([(w, 2) for w in usage.get(prog, [])] +
                                [(w, 1) for w in frozen.get(prog, [])]):
                rc, out, err = run(bindir, prog, words, home)
                if rc != want or out.strip() or not err.strip():
                    first = (out or err).decode(errors="replace")
                    first = first.strip().split("\n")[0][:80]
                    bad.append(f"{prog} {' '.join(words) or '(no words)'}: "
                               f"a usage error must be stderr and {want}; "
                               f"got exit {rc}, "
                               f"{len(out.splitlines())} lines out, "
                               f"{len(err.splitlines())} on stderr: {first}")
    finally:
        shutil.rmtree(home, ignore_errors=True)
    return bad


# ── the completions ───────────────────────────────────────────────────────

def words_of(text):
    return {w for w in text.split() if not w.startswith("-") and
            not w.startswith("$")}


def read(path):
    """A file's text, or None when there is no such file: a completion file
    that is gone is drift like a verb that is gone."""
    try:
        with open(path, encoding="utf-8") as f:
            return f.read()
    except FileNotFoundError:
        return None


def bash_words(path, pattern):
    """The words of the `compgen -W "..."` the pattern's group captures, the
    options and variables left out."""
    text = read(path)
    m = text and re.search(pattern, text)
    return words_of(m.group(1)) if m else None


def zsh_words(path, array):
    """The names of a zsh `array=( 'name:description' ... )`."""
    text = read(path)
    m = text and re.search(r"(?ms)^" + re.escape(array) + r"=\(\n(.*?)^\)", text)
    if not m:
        return None
    return set(re.findall(r"^\s*'([^:']+):", m.group(1), re.M))


def dispatch_words(path):
    """The verbs kdos_dispatch() compares its command word with."""
    with open(path, encoding="utf-8") as f:
        src = f.read()
    body = src[src.index("static int kdos_dispatch(const char *cmd, int argc"
                         ", char **argv)\n{"):]
    return {w for w in re.findall(r'!strcmp\(cmd, "([a-z][a-z-]*)"\)', body)}


def doc_table_words(path):
    """The subcommands of kdos-command.md's "Finding a subcommand" table."""
    text = read(path)
    if not text or "## Finding a subcommand" not in text:
        return None
    part = text.split("## Finding a subcommand", 1)[1].split("\n## ", 1)[0]
    part = part.split("\n### ", 1)[0]
    return set(re.findall(r"^\| \[`([a-z][a-z-]*)`\]", part, re.M))


def help_text(bindir, prog, words):
    home = tempfile.mkdtemp(prefix="clicheck-home.")
    try:
        _, out, err = run(bindir, prog, words, home)
    finally:
        shutil.rmtree(home, ignore_errors=True)
    return (out + err).decode(errors="replace")


def strip_brackets(s):
    prev = None
    while prev != s:
        prev = s
        s = re.sub(r"\[[^\[\]]*\]|<[^<>]*>", "", s)
    return s


def usage_verbs(prog, text):
    """The verbs a program's usage text names, read the way it lays them
    out."""
    if prog == "kpkg" or prog == "ksvc":
        sect = text.split("Commands:", 1)[1].split("\n\n", 1)[0]
        return set(re.findall(r"^  ([a-z][a-z-]*)\b", sect, re.M))
    if prog in ("kdos-appbox", "kdos-box", "kdos app"):
        out = set()
        for line in text.splitlines():
            m = re.match(r"^\s*(?:usage: |Usage: )?" + re.escape(prog) +
                         r" ([a-z][a-z-]*)(.*)$", line)
            if not m:
                continue
            out.add(m.group(1))
            rest = m.group(2)
            alt = re.match(r"^ \| ([a-z][a-z-]*)\b", rest)
            if alt and prog != "kdos app":
                out.add(alt.group(1))
            also = re.search(r"also: ([a-z, -]+)$", rest)
            if also:
                out |= {w.strip() for w in also.group(1).split(",")}
            alt2 = re.search(r"\s([a-z-]+) \| ([a-z-]+)\s+<", rest)
            if alt2:
                out |= {alt2.group(1), alt2.group(2)}
        return out
    if prog in ("kdos update", "kdos-bootctl"):
        m = re.search(r"\{(.*)\}", text, re.S)
        inner = strip_brackets(m.group(1).replace("\n", " "))
        return {p.split()[0] for p in inner.split("|") if p.split()}
    raise KeyError(prog)


COMP = "fs/usr/share/bash-completion/completions"
ZSH = "fs/usr/share/zsh/site-functions"

# For each program: how to ask it for its verbs, the bash completion's word
# list, the zsh array, the verbs it has that its usage does not print, and
# the words its usage prints in a verb's place that are a verb's argument
# (`kdos-bootctl splash phosphor|snow|modern`).
SPECS = [
    ("kdos update", ["update", "--help"], "kdos",
     r'update\)\n\s*if \[ "\$COMP_CWORD" -eq 2 \]; then\n\s*COMPREPLY=\(\$\(compgen -W "([^"]*)"',
     ("_kdos", "_kdos_update_commands"),
     set(), set()),
    ("kdos app", ["app", "--help"], "kdos",
     r'app\) COMPREPLY=\(\$\(compgen -W "([^"]*)"', ("_kdos", "_kdos_app_commands"),
     set(), set()),
    ("kpkg", ["--help"], "kpkg",
     r'if \[ "\$at" -eq 0 \]; then\n\s*COMPREPLY=\(\$\(compgen -W "([^"]*)"',
     ("_kpkg", "_kpkg_commands"), set(), set()),
    ("ksvc", ["--help"], "ksvc", r'verbs="([^"]*)"', ("_ksvc", "_ksvc_commands"),
     set(), set()),
    ("kdos-appbox", ["--help"], "kdos-appbox",
     r'if \[ "\$at" -eq 0 \]; then\n\s*COMPREPLY=\(\$\(compgen -W "([^"]*)"',
     None, set(), set()),
    ("kdos-box", ["--help"], "kdos-box",
     r'COMPREPLY=\(\$\(compgen -W "(list create[^"]*)"', None, {"help"},
     set()),
    ("kdos-bootctl", ["--help"], "kdos-bootctl",
     r'COMPREPLY=\(\$\(compgen -W "(status select[^"]*)"', None, set(),
     {"modern", "snow"}),
]
# ksvc's completion offers the supervisor's verbs under the name ksvc; they
# are in its own variable, after `verbs`, and in the zsh _ksvc_internal.
KSVC_INTERNAL = {"supervise", "stop-supervised", "check"}


def diff(label, have, want_name, want):
    out = []
    if have is None:
        return [f"{label}: no word list found where this check looks"]
    for w in sorted(want - have):
        out.append(f"{label} does not offer '{w}', which {want_name} has")
    for w in sorted(have - want):
        out.append(f"{label} offers '{w}', which {want_name} does not have")
    return out


def completion(root, bindir):
    bad = []
    tools = os.path.join(root, "src/system/kdos-tools/kdos.c")
    verbs = dispatch_words(tools)
    doc = doc_table_words(os.path.join(root, "docs/kdos/04-programs/kdos-command.md"))
    bash = bash_words(os.path.join(root, COMP, "kdos"),
                      r'-eq 1 \]; then\n\s*COMPREPLY=\(\$\(compgen -W "([^"]*)"')
    zsh = zsh_words(os.path.join(root, ZSH, "_kdos"), "_kdos_commands")
    bad += diff("kdos-command.md's subcommand table", doc, "kdos_dispatch()", verbs)
    bad += diff("bash completion of kdos", bash, "kdos_dispatch()", verbs)
    bad += diff("zsh completion of kdos", zsh, "kdos_dispatch()", verbs)
    for prog, ask, comp, pattern, z, extra, args in SPECS:
        name = prog.split()[0]
        if not os.path.exists(os.path.join(bindir, name)):
            continue
        text = help_text(bindir, name, ask)
        try:
            want = usage_verbs(prog, text)
        except (KeyError, IndexError, AttributeError):
            bad.append(f"{prog}: its usage cannot be read for verbs")
            continue
        want = (want | extra) - args
        have = bash_words(os.path.join(root, COMP, comp), pattern)
        if prog == "ksvc" and have is not None:
            have |= KSVC_INTERNAL & bash_words(
                os.path.join(root, COMP, comp),
                r'verbs="\$verbs ([^"]*)"')
            want |= KSVC_INTERNAL
        bad += diff(f"bash completion of {prog}", have, f"`{name} "
                    f"{' '.join(ask)}`", want)
        if z:
            zw = zsh_words(os.path.join(root, ZSH, z[0]), z[1])
            if prog == "ksvc" and zw is not None:
                zw |= zsh_words(os.path.join(root, ZSH, z[0]),
                                "_ksvc_internal") or set()
            bad += diff(f"zsh completion of {prog}", zw,
                        f"`{name} {' '.join(ask)}`", want)
    return bad


# ── the options ───────────────────────────────────────────────────────────

def c_function(text, name):
    """The body of the C function `name`, braces included."""
    m = re.search(r'^[A-Za-z][^\n;]*\b' + re.escape(name) + r'\([^;{]*\)\s*\{', text, re.M)
    if not m:
        raise SystemExit('clicheck: no function %s() found' % name)
    i = m.end() - 1
    depth = 0
    for j in range(i, len(text)):
        if text[j] == '{':
            depth += 1
        elif text[j] == '}':
            depth -= 1
            if depth == 0:
                return text[i:j + 1]
    raise SystemExit('clicheck: %s() does not close' % name)


def src_words(pattern, text):
    return {w for w in re.findall(pattern, text) if not w.startswith('-')}


def options_of(text):
    return set(re.findall(r'str(?:n)?cmp\([^,()]+,\s*"(--[a-z][a-z0-9-]*=?)"', text))


def compgen_after(text, anchor):
    """The words of the first `compgen -W "..."` after the line matching anchor."""
    m = re.search(anchor, text)
    if not m:
        raise SystemExit('clicheck: no completion block matches %r' % anchor)
    g = re.search(r'compgen -W "([^"]*)"', text[m.end():])
    if not g:
        raise SystemExit('clicheck: no word list after %r' % anchor)
    return set(g.group(1).split())


def shell_block(text, label, indent):
    """The lines of a case arm `<indent><label>)` up to the next arm at that indent."""
    lines = text.split('\n')
    out, inside = [], False
    arm = re.compile('^' + ' ' * indent + r'[A-Za-z*][\w|*-]*\)')
    for line in lines:
        if inside and arm.match(line):
            break
        if line.startswith(' ' * indent + label + ')'):
            inside = True
        if inside:
            out.append(line)
    if not out:
        raise SystemExit('clicheck: no case arm %s)' % label)
    return '\n'.join(out)


UPDATE_PARSERS = {
    'fetch': 'cmd_fetch', 'apply': 'cmd_apply', 'install': 'cmd_install',
    'groups': 'cmd_groups', 'notes': 'cmd_notes', 'removable': 'cmd_removable',
    'remove': 'cmd_remove',
}


def kdos_update(texts):
    upd = texts['update.c']
    disp = c_function(upd, 'kdt_update')
    have = src_words(r'strcmp\(what, "([^"]+)"\)', disp)
    block = shell_block(texts['comp/kdos'], 'update', 8)
    out = []
    # Each verb's options: `check` parses inline in kdt_update, the rest in
    # a function of their own; `theme` takes none.
    arms = {}
    label = None
    for line in block.split('\n'):
        m = re.match(r'^\s*([a-z][a-z|]*)\)', line)
        if m and set(m.group(1).split('|')) <= have:
            label = m.group(1).split('|')
        if label:
            for g in re.findall(r'compgen -W "([^"]*)"', line):
                for verb in label:
                    arms.setdefault(verb, set()).update(w for w in g.split() if w.startswith('--'))
    for verb in sorted(have):
        if verb == 'theme':
            continue
        body = disp[disp.index('"check"'):] if verb == 'check' else c_function(upd, UPDATE_PARSERS.get(verb, 'cmd_' + verb))
        if verb == 'check':
            body = body[:body.index('return cmd_check_human')]
        out.append(('kdos update ' + verb, 'options', options_of(body), arms.get(verb, set())))
    return out


def kinstall(texts):
    src = c_function(texts['installer/main.c'], 'main')
    have = set(re.findall(r'strcmp\(a, "(--[a-z][a-z0-9-]*)"\)', src))
    lists = re.findall(r'compgen -W "([^"]*)"', texts['comp/kinstall'])
    comp = {w for w in lists[-1].split() if w.startswith('--')} if lists else set()
    return [('kinstall', 'options', have, comp)]


OPTION_FILES = {
    'update.c': 'src/system/kdos-tools/update.c',
    'installer/main.c': 'src/system/kdos-installer/main.c',
    'comp/kdos': COMP + '/kdos',
    'comp/kinstall': COMP + '/kinstall',
}


def option_texts(root):
    return {k: read(os.path.join(root, v)) for k, v in OPTION_FILES.items()}


def options(texts):
    bad = []
    for check in (kdos_update, kinstall):
        for prog, where, have, comp in check(texts):
            for w in sorted(have - comp):
                bad.append(f"{prog}: the bash completion does not offer '{w}', "
                           f"which the source accepts")
            for w in sorted(comp - have):
                bad.append(f"{prog}: the bash completion offers '{w}', which "
                           f"the source does not accept")
    return bad


OPTION_CASES = [
    ('comp/kdos', '"--json --fetch --out"', '"--json --out"', "'--fetch'"),
    ('update.c', '"--binhost-only"', '"--binhost-onlyx"', "'--binhost-onlyx'"),
    ('comp/kinstall', '--no-mouse --ascii', '--no-mouse --ascii --colour', "'--colour'"),
]

# ── building ──────────────────────────────────────────────────────────────

def pkg(*args):
    try:
        p = subprocess.run(["pkg-config"] + list(args), capture_output=True,
                           text=True)
    except FileNotFoundError:
        return None
    return p.stdout.strip() if p.returncode == 0 else None


def build(root, out):
    cc = os.environ.get("CC", "cc").split()
    for name, extra, srcs, libs, links in BUILDS:
        cmd = (cc + STD + INC + extra + ["-o", os.path.join(out, name)] +
               globs(root, *srcs) + libs)
        p = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
        if p.returncode:
            sys.stderr.write(p.stderr)
            sys.exit(f"clicheck: {name} does not compile")
        for l in links:
            os.symlink(name, os.path.join(out, l))
    data = pkg("--variable=pkgdatadir", "wayland-protocols")
    scanner = pkg("--variable=wayland_scanner", "wayland-scanner")
    flags = pkg("--cflags", "--libs", "wayland-client")
    xml = data and os.path.join(data, "staging/security-context/security-context-v1.xml")
    if not (scanner and flags is not None and xml and os.path.exists(xml)):
        return False
    proto = os.path.join(out, "proto")
    os.makedirs(proto)
    subprocess.run([scanner, "client-header", xml,
                    os.path.join(proto, "security-context-v1-client-protocol.h")],
                   check=True)
    subprocess.run([scanner, "private-code", xml,
                    os.path.join(proto, "security-context-v1-protocol.c")],
                   check=True)
    cmd = (cc + STD + ["-I" + LIBS + "/libkbase", "-I" + proto, "-o",
                       os.path.join(out, "kdos-boxsock"),
                       "src/system/kdos-boxsock/main.c",
                       os.path.join(proto, "security-context-v1-protocol.c")] +
           globs(root, LIBS + "/libkbase/*.c") + flags.split())
    p = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
    if p.returncode:
        sys.stderr.write(p.stderr)
        sys.exit("clicheck: kdos-boxsock does not compile")
    return True


# ── the proof ─────────────────────────────────────────────────────────────

STUB = """#!/bin/sh
case "$1" in
  --help|-h|help) echo "usage: stub run|stop" >&2; exit 0 ;;
  run|stop) echo ok; exit 0 ;;
  "") echo "usage: stub run|stop"; exit 1 ;;
  *) echo "stub: unknown command" >&2; exit 2 ;;
esac
"""


def self_test():
    """Each check, fed what it exists to catch, must report it."""
    fails = []
    d = tempfile.mkdtemp(prefix="clicheck-proof.")
    try:
        stub = os.path.join(d, "stub")
        with open(stub, "w") as f:
            f.write(STUB)
        os.chmod(stub, 0o755)
        bad = convention(d, ["stub"], {"stub": [["--help"]]},
                         {"stub": [[], ["frob"]]}, {})
        if not any("stub --help: help must be stdout" in b for b in bad):
            fails.append("help printed on stderr was not reported")
        if not any("stub (no words)" in b for b in bad):
            fails.append("a bare invocation answered on stdout with 1 was "
                         "not reported")
        if any("stub frob" in b for b in bad):
            fails.append("a correct usage error was reported")
        got = diff("bash completion of stub", {"run"}, "stub", {"run", "stop"})
        if got != ["bash completion of stub does not offer 'stop', which "
                   "stub has"]:
            fails.append(f"a verb missing from a completion: {got}")
        got = diff("bash completion of stub", {"run", "stpo"}, "stub", {"run"})
        if got != ["bash completion of stub offers 'stpo', which stub does "
                   "not have"]:
            fails.append(f"a verb the program lacks: {got}")
        if diff("x", None, "y", set()) == []:
            fails.append("a word list that is not found passed")
        if usage_verbs("kdos update", "usage: kdos update {check|fetch [--from "
                       "URL|DIR]|apply}\n") != {"check", "fetch", "apply"}:
            fails.append("a bracketed '|' was read as a verb separator")
        if usage_verbs("kdos-box", "usage: kdos-box list\n       kdos-box "
                       "snapshot <n>   also: snapshots, rollback\n       "
                       "kdos-box start | restart <name>\n") != {
                "list", "snapshot", "snapshots", "rollback", "start",
                "restart"}:
            fails.append("an `also:` or `a | b` usage line lost a verb")
        z = os.path.join(d, "_z")
        with open(z, "w") as f:
            f.write("_z_cmds=(\n  'one:first'\n  'two:second, with: a colon'\n)\n")
        if zsh_words(z, "_z_cmds") != {"one", "two"}:
            fails.append("a zsh array was not read")
        texts = option_texts(ROOT)
        base = options(texts)
        if base:
            fails.append("the tree's options drift: " + "; ".join(base))
        for key, old, new, want in OPTION_CASES:
            if old not in texts[key]:
                fails.append(f"{key} no longer holds {old!r}; the case needs "
                             f"updating")
                continue
            got = options(dict(texts, **{key: texts[key].replace(old, new, 1)}))
            if not any(want in g for g in got):
                fails.append(f"{key} changed ({old!r} -> {new!r}) and no "
                             f"drift named {want}")
    finally:
        shutil.rmtree(d, ignore_errors=True)
    for f in fails:
        print(f"  FAIL  {f}")
    print("clicheck --self-test: " + ("every planted fault is reported"
                                      if not fails else "a planted fault "
                                      "went unreported"))
    return 1 if fails else 0


def main():
    ap = argparse.ArgumentParser(description="KDOS command-line convention "
                                 "and completion drift")
    ap.add_argument("--root", default=ROOT)
    ap.add_argument("--only", choices=["convention", "completion", "options"])
    ap.add_argument("--keep", metavar="DIR")
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args()
    if a.self_test:
        return self_test()
    root = os.path.abspath(a.root)
    if a.keep:
        os.makedirs(a.keep, exist_ok=True)
        out = a.keep
        for e in os.listdir(out):
            p = os.path.join(out, e)
            shutil.rmtree(p) if os.path.isdir(p) and not os.path.islink(p) \
                else os.unlink(p)
    else:
        out = tempfile.mkdtemp(prefix="clicheck.")
    try:
        boxsock = build(root, out)
        progs = ["kpkg", "ksvc", "service", "kdos-pack", "kdos-appbox",
                 "kdos-box", "kdos"] + (["kdos-boxsock"] if boxsock else [])
        bad = []
        if a.only in (None, "convention"):
            print("==> one command-line convention: help on stdout and 0, "
                  "usage errors on stderr and 2")
            if not boxsock:
                print("  kdos-boxsock: skipped — no wayland-client or "
                      "security-context protocol here")
            cb = convention(out, progs, HELP, USAGE, FROZEN)
            print(f"  {len(progs)} programs: " +
                  ("clean" if not cb else f"{len(cb)} answers off convention"))
            bad += cb
        if a.only in (None, "options"):
            print("==> every option a verb parses is the one its completion "
                  "offers")
            cb = options(option_texts(root))
            print("  kdos update's verbs, kinstall: " +
                  ("clean" if not cb else f"{len(cb)} differences"))
            bad += cb
        if a.only in (None, "completion"):
            print("==> every completion offers the verbs its program has")
            cb = completion(root, out)
            print("  kdos, kdos update, kdos app, kpkg, ksvc, kdos-appbox, "
                  "kdos-box, kdos-bootctl: " +
                  ("clean" if not cb else f"{len(cb)} differences"))
            bad += cb
        for b in bad:
            print(f"  FAIL  {b}")
        return 1 if bad else 0
    finally:
        if not a.keep:
            shutil.rmtree(out, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
