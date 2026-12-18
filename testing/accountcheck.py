#!/usr/bin/env python3
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   accountcheck — the accounts and groups of a root, against the repository
# ---------------------------------
#
#   python3 testing/accountcheck.py [--root build/fs] [--tree .]
#   python3 testing/accountcheck.py --self-test
#
# Every account a tree carries is one the repository records, and none of
# them but root and plasma-setup can log in:
#
#   unrecorded     an account of ROOT/etc/passwd or a group of
#                  ROOT/etc/group that is in neither fs/etc/passwd nor
#                  fs/etc/group and that no `useradd` or `groupadd` in a
#                  package hook (ports/core/*/*/postinstall.sh,
#                  src/*/*/postinstall.sh) or a boot script (fs/etc/init.d)
#                  creates. A `useradd` also records the group of the same
#                  name, which it makes for the account. Something else wrote
#                  it: an upstream `make install` that runs useradd in the
#                  build chroot writes the chroot's own /etc/passwd, which is
#                  the image's, and no package removal takes the account away.
#   login shell    an account below uid 1000 whose shell is not nologin or
#                  false. The shell is what `su` and the console's `login`
#                  run, so such an account is a login waiting for a
#                  password.
#   password       an account below uid 1000 whose /etc/shadow hash is not
#                  locked (`!` or `*` first), an empty one included, which
#                  lets anybody in. Checked only where ROOT/etc/shadow is
#                  readable, which is root's on a built tree and anybody's
#                  in the repository's fs/.
#   hook shell     a `useradd` in a package hook that passes no
#                  `-s /sbin/nologin`. useradd's default shell is /bin/bash,
#                  so the account it makes has a login shell.
#
# root (the administrator) and plasma-setup (the first-boot wizard's session
# account, which 62_plasma-setup.sh makes at boot and SDDM logs in) are the
# two accounts below uid 1000 with a shell; they are named in LOGIN_ACCOUNTS.
#
# Exit status 1 on any finding, each printed on a FAIL line. testing/
# preflight.sh runs it on fs/ and 70_image's 087_gates.sh on the image stage,
# where an unrecorded account stops the image. --self-test plants each fault
# in a fixture tree and fails unless every one is reported and the clean
# entries are not.

import argparse
import glob
import os
import shlex
import sys
import tempfile

LOGIN_ACCOUNTS = {"root", "plasma-setup"}
NOLOGIN = {"nologin", "false"}
SYSTEM_UID_MAX = 999

# The options of shadow's useradd and groupadd that take a value. Every
# other option is a switch, and the first word that is neither is the name.
USERADD_ARG = {"-b", "--base-dir", "-c", "--comment", "-d", "--home-dir",
               "-e", "--expiredate", "-f", "--inactive", "-F", "-g", "--gid",
               "-G", "--groups", "-k", "--skel", "-K", "--key", "-p",
               "--password", "-P", "--prefix", "-R", "--root", "-s",
               "--shell", "-u", "--uid", "-Z", "--selinux-user",
               "--selinux-range"}
GROUPADD_ARG = {"-g", "--gid", "-K", "--key", "-p", "--password", "-P",
                "--prefix", "-R", "--root", "-U", "--users"}
SEPARATORS = {";", "&&", "||", "|", "&", "(", ")", "then", "do", "else"}


def read_table(path):
    """The colon-separated lines of an account file, or None if unreadable."""
    try:
        with open(path, encoding="utf-8", errors="replace") as f:
            lines = f.read().splitlines()
    except (FileNotFoundError, PermissionError):
        return None
    rows = []
    for line in lines:
        if not line or line.startswith("#"):
            continue
        rows.append(line.split(":"))
    return rows


def logical_lines(path):
    """The script's lines with backslash continuations joined, comments out."""
    with open(path, encoding="utf-8", errors="replace") as f:
        text = f.read().replace("\\\n", " ")
    for line in text.splitlines():
        s = line.strip()
        if s and not s.startswith("#"):
            yield s


def commands(line, tool):
    """Each `tool` invocation on a line, as (switches and values, name)."""
    lex = shlex.shlex(line, posix=True, punctuation_chars=True)
    lex.whitespace_split = True
    try:
        words = list(lex)
    except ValueError:
        return
    takes = USERADD_ARG if tool == "useradd" else GROUPADD_ARG
    i = 0
    while i < len(words):
        if words[i] != tool:
            i += 1
            continue
        i += 1
        opts = {}
        name = None
        while i < len(words) and words[i] not in SEPARATORS:
            w = words[i]
            if w.startswith("--") and "=" in w:
                k, v = w.split("=", 1)
                opts[k] = v
            elif w in takes and i + 1 < len(words):
                opts[w] = words[i + 1]
                i += 1
            elif w.startswith("-"):
                opts[w] = True
            elif name is None:
                name = w
            i += 1
        yield opts, name


def recorded(tree):
    """Accounts and groups the repository records, and the hook findings."""
    users, groups, findings = set(), set(), []
    for row in read_table(os.path.join(tree, "fs/etc/passwd")) or []:
        users.add(row[0])
    for row in read_table(os.path.join(tree, "fs/etc/group")) or []:
        groups.add(row[0])
    hooks = sorted(glob.glob(os.path.join(tree, "ports/core/*/*/postinstall.sh"))
                   + glob.glob(os.path.join(tree, "src/*/*/postinstall.sh")))
    boot = sorted(glob.glob(os.path.join(tree, "fs/etc/init.d/*")))
    for path in hooks + boot:
        if not os.path.isfile(path):
            continue
        rel = os.path.relpath(path, tree)
        for line in logical_lines(path):
            if "useradd" in line:
                for opts, name in commands(line, "useradd"):
                    if not name:
                        continue
                    users.add(name)
                    groups.add(name)
                    if path in hooks:
                        shell = opts.get("-s", opts.get("--shell"))
                        if not isinstance(shell, str) or \
                                os.path.basename(shell) not in NOLOGIN:
                            findings.append(
                                f"hook shell: {rel} makes '{name}' with no "
                                f"-s /sbin/nologin; useradd gives it /bin/bash")
            if "groupadd" in line:
                for _opts, name in commands(line, "groupadd"):
                    if name:
                        groups.add(name)
    return users, groups, findings


def check(root, tree):
    users, groups, findings = recorded(tree)
    passwd = read_table(os.path.join(root, "etc/passwd"))
    group = read_table(os.path.join(root, "etc/group"))
    if passwd is None or group is None:
        return [f"unreadable: {root}/etc/passwd or {root}/etc/group"], False
    system = set()
    for row in passwd:
        if len(row) < 7:
            findings.append(f"malformed: passwd line for '{row[0]}'")
            continue
        name, uid, shell = row[0], row[2], row[6]
        if name not in users:
            findings.append(
                f"unrecorded: account '{name}' (uid {uid}) is in no fs/etc/passwd "
                f"and no hook's useradd; remove it from the tree (userdel) or record it")
        if not uid.isdigit() or int(uid) > SYSTEM_UID_MAX:
            continue
        system.add(name)
        if name not in LOGIN_ACCOUNTS and os.path.basename(shell) not in NOLOGIN:
            findings.append(
                f"login shell: system account '{name}' (uid {uid}) has {shell}, "
                f"not /sbin/nologin")
    for row in group:
        if row[0] not in groups:
            gid = row[2] if len(row) > 2 else "?"
            findings.append(
                f"unrecorded: group '{row[0]}' (gid {gid}) is in no fs/etc/group "
                f"and no hook's groupadd or useradd")
    shadow = read_table(os.path.join(root, "etc/shadow"))
    if shadow is not None:
        for row in shadow:
            if row[0] in system and row[0] not in LOGIN_ACCOUNTS:
                pw = row[1] if len(row) > 1 else ""
                if not pw.startswith(("!", "*")):
                    findings.append(
                        f"password: system account '{row[0]}' has an unlocked "
                        f"/etc/shadow hash ('{pw[:3]}...'), not '!'")
    return findings, shadow is not None


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        f.write(text)


def self_test():
    with tempfile.TemporaryDirectory() as tree:
        write(f"{tree}/fs/etc/passwd",
              "root:x:0:0:root:/root:/bin/bash\n"
              "sshd:x:996:996:sshd:/var/lib/sshd:/sbin/nologin\n"
              "kdos:x:1000:1000:KDOS User:/home/kdos:/bin/bash\n")
        write(f"{tree}/fs/etc/group", "root:x:0:\nsshd:x:996:\nkdos:x:1000:\n")
        write(f"{tree}/ports/core/net/good/postinstall.sh",
              '#!/bin/sh\n# a comment naming useradd bogus\n'
              'grep -q "^good:" "$root/etc/group" || groupadd -R "$root" -r good\n'
              'grep -q "^good:" "$root/etc/passwd" ||\n'
              '\tuseradd -R "$root" -r -g good -d /nonexistent \\\n'
              '\t\t-s /sbin/nologin good\n'
              'groupadd -R "$root" -r spare\n')
        write(f"{tree}/ports/core/net/bad/postinstall.sh",
              '#!/bin/sh\nuseradd -R "$root" -r -M hookbash\n')
        write(f"{tree}/fs/etc/init.d/62_x.sh",
              '#!/bin/sh\nuseradd --system --shell /bin/sh plasma-setup\n')
        root = f"{tree}/root"
        write(f"{root}/etc/passwd",
              "root:x:0:0:root:/root:/bin/bash\n"
              "sshd:x:996:996:sshd:/var/lib/sshd:/sbin/nologin\n"
              "kdos:x:1000:1000:KDOS User:/home/kdos:/bin/bash\n"
              "good:x:990:990::/nonexistent:/sbin/nologin\n"
              "hookbash:x:989:989::/home/hookbash:/bin/bash\n"
              "plasma-setup:x:988:988::/run/plasma-setup:/bin/sh\n"
              "lwsws:x:980:980::/home/lwsws:/bin/bash\n")
        write(f"{root}/etc/group",
              "root:x:0:\nsshd:x:996:\nkdos:x:1000:\ngood:x:990:\nspare:x:987:\n"
              "hookbash:x:989:\nplasma-setup:x:988:\nlwsws:x:980:\n")
        write(f"{root}/etc/shadow",
              "root:$6$a$b:1::::::\nsshd:!:1::::::\nkdos:$6$c$d:1::::::\n"
              "good:$6$open$x:1::::::\nhookbash:!:1::::::\nplasma-setup:!:1::::::\n"
              "lwsws::1::::::\n")
        findings, _ = check(root, tree)
        want = [
            ("hook shell", "'hookbash'"),
            ("unrecorded: account", "'lwsws'"),
            ("unrecorded: group", "'lwsws'"),
            ("login shell", "'hookbash'"),
            ("login shell", "'lwsws'"),
            ("password", "'good'"),
            ("password", "'lwsws'"),
        ]
        bad = 0
        for kind, who in want:
            if not any(f.startswith(kind) and who in f for f in findings):
                print(f"FAIL self-test: no '{kind}' finding for {who}")
                bad = 1
        for clean in ("'root'", "'sshd'", "'kdos'", "'spare'", "'plasma-setup'",
                      "'bogus'"):
            for f in findings:
                if clean in f:
                    print(f"FAIL self-test: clean entry {clean} reported: {f}")
                    bad = 1
        if len(findings) != len(want):
            print(f"FAIL self-test: {len(findings)} findings, want {len(want)}:")
            for f in findings:
                print(f"  {f}")
            bad = 1
        clean_findings, _ = check(f"{tree}/fs", tree)
        if [f for f in clean_findings if not f.startswith("hook shell")]:
            print(f"FAIL self-test: the repository's own fs/ is reported: {clean_findings}")
            bad = 1
        if not bad:
            print(f"accountcheck self-test: {len(want)} planted faults reported, "
                  f"no clean entry")
        return bad


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--root", default="build/fs")
    ap.add_argument("--tree", default=".")
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args()
    if a.self_test:
        return self_test()
    findings, shadow = check(a.root, a.tree)
    for f in findings:
        print(f"FAIL {f}")
    if not findings:
        print(f"accountcheck: every account and group of {a.root} is recorded; "
              f"no system account has a login shell"
              + ("" if shadow else f" ({a.root}/etc/shadow unreadable: hashes not checked)")
              + ("; every system account's hash is locked" if shadow else ""))
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())
