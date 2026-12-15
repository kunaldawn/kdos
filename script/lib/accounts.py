#!/usr/bin/env python3
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   script/lib/accounts.py — the numbers the image's accounts keep
# ---------------------------------
#
#   accounts.py check   [--tree DIR]
#   accounts.py apply   --root DIR [--table FILE] [--dry-run]
#   accounts.py compare OLD NEW
#   accounts.py carried --manifest FILE SLOT MERGED
#
#   check    read ports/accounts and exit 1 on a line that is not
#            `user|group <name> <number>`, a name or a number a kind holds
#            twice, or an entry of fs/etc/passwd or fs/etc/group the table
#            leaves out or numbers otherwise
#   apply    give every account of DIR/etc/passwd and DIR/etc/group the
#            number the table gives it (ports/accounts by default), and
#            re-own every file under DIR whose owner or group was a number
#            that moved. Exit 1, changing nothing, on an account the table
#            does not name. --dry-run prints what it would do
#   compare  OLD and NEW are roots: exit 1 on an account both name that NEW
#            numbers otherwise than OLD, and on an account only NEW names
#            whose number OLD gives to another
#   carried  MERGED is SLOT after an update's carry merged the running
#            machine's accounts into it: exit 1 on a number MERGED gives to
#            two accounts, and on an entry of the image manifest FILE whose
#            owner or group is a different account under MERGED than under
#            SLOT
#
# THE RENUMBERING READS EVERY OWNER BEFORE IT WRITES ONE. The table may
# swap two accounts' numbers, so a file re-owned early must not be read
# again as the other account's: each inode is changed once, from the owner
# the walk recorded, and a hard link's other names are skipped.
#
# chown(2) clears a file's setuid and setgid bits and its capabilities, so
# both are put back after it. A POSIX ACL names accounts by number and is not
# rewritten: a file of the root that carries one stops the renumbering before
# anything is written.
#
# Only DIR's own filesystem is walked: a mount below it (/proc, /sys, /dev,
# the bound /ports and /kdos of a build chroot) is skipped.

import argparse
import os
import stat
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.normpath(os.path.join(HERE, "..", ".."))

CAP = "security.capability"
ACLS = ("system.posix_acl_access", "system.posix_acl_default")


def die(msg):
    print(f"accounts: {msg}", file=sys.stderr)
    sys.exit(1)


def read_table(path):
    """{'user': {name: id}, 'group': {name: id}} and a list of faults."""
    kinds = {"user": {}, "group": {}}
    owner = {"user": {}, "group": {}}
    faults = []
    try:
        lines = open(path, encoding="utf-8").read().splitlines()
    except OSError as e:
        return kinds, [f"{path}: {e.strerror}"]
    for n, line in enumerate(lines, 1):
        words = line.split()
        if not words or words[0].startswith("#"):
            continue
        where = f"{os.path.basename(path)}:{n}"
        if len(words) != 3 or words[0] not in kinds or not words[2].isdigit():
            faults.append(f"{where}: not `user|group <name> <number>`")
            continue
        kind, name, num = words[0], words[1], int(words[2])
        if num > 65533:
            faults.append(f"{where}: {kind} {name}: {num} is not an account number")
            continue
        if name in kinds[kind]:
            faults.append(f"{where}: {kind} {name} is named on an earlier line too")
            continue
        if num in owner[kind]:
            faults.append(f"{where}: {kind} {name} takes {num}, which is {owner[kind][num]}'s")
            continue
        kinds[kind][name] = num
        owner[kind][num] = name
    return kinds, faults


def read_db(path, idfield):
    """The lines of a passwd or group file, each as its list of fields."""
    rows = []
    try:
        text = open(path, encoding="utf-8").read()
    except OSError as e:
        die(f"{path}: {e.strerror}")
    for line in text.splitlines():
        if not line or line.startswith("#"):
            rows.append(line)
            continue
        f = line.split(":")
        if len(f) <= idfield or not f[idfield].isdigit():
            die(f"{path}: not an account line: {line}")
        rows.append(f)
    return rows


def entries(rows):
    return [r for r in rows if isinstance(r, list)]


def passwd_of(root):
    return read_db(os.path.join(root, "etc", "passwd"), 2)


def group_of(root):
    return read_db(os.path.join(root, "etc", "group"), 2)


def cmd_check(args):
    table = os.path.join(args.tree, "ports", "accounts")
    kinds, faults = read_table(table)
    fs = os.path.join(args.tree, "fs")
    for kind, rows in (("user", passwd_of(fs)), ("group", group_of(fs))):
        for f in entries(rows):
            want = kinds[kind].get(f[0])
            if want is None:
                faults.append(f"fs/etc/{'passwd' if kind == 'user' else 'group'}: "
                              f"{kind} {f[0]} is not in ports/accounts")
            elif want != int(f[2]):
                faults.append(f"fs/etc/{'passwd' if kind == 'user' else 'group'}: "
                              f"{kind} {f[0]} is {f[2]}, ports/accounts says {want}")
    for f in faults:
        print(f"accounts: {f}")
    if faults:
        return 1
    print(f"accounts: {len(kinds['user'])} users and {len(kinds['group'])} groups, "
          f"one number each; fs/etc agrees")
    return 0


def mountpoints(root):
    """Every mount point strictly below root, as the kernel lists them."""
    found = set()
    try:
        text = open("/proc/self/mounts", encoding="utf-8").read()
    except OSError:
        return found
    base = os.path.realpath(root)
    for line in text.splitlines():
        f = line.split()
        if len(f) < 2:
            continue
        mp = f[1].encode().decode("unicode_escape")
        if mp != base and mp.startswith(base.rstrip("/") + "/"):
            found.add(mp)
    return found


def walk(root, skip):
    """Every path under root, the root itself included, without following a
    link or entering a mount point: one the kernel lists, or a directory on
    another device than root. An overlay reports its own device for every
    directory in it, so only a mount differs."""
    dev = os.lstat(root).st_dev
    yield root
    stack = [root]
    while stack:
        d = stack.pop()
        try:
            it = os.scandir(d)
        except OSError as e:
            die(f"cannot read {d}: {e.strerror}")
        with it:
            for e in it:
                yield e.path
                if (e.is_dir(follow_symlinks=False) and e.path not in skip and
                        e.stat(follow_symlinks=False).st_dev == dev):
                    stack.append(e.path)


def xattr(path, name):
    try:
        return os.getxattr(path, name, follow_symlinks=False)
    except (OSError, AttributeError):
        return None


def cmd_apply(args):
    root = os.path.abspath(args.root)
    kinds, faults = read_table(args.table)
    if faults:
        for f in faults:
            print(f"accounts: {f}", file=sys.stderr)
        return 1
    pw, gr = passwd_of(root), group_of(root)
    missing = [f"user {f[0]}" for f in entries(pw) if f[0] not in kinds["user"]]
    missing += [f"group {f[0]}" for f in entries(gr) if f[0] not in kinds["group"]]
    if missing:
        die(f"{', '.join(missing)} not in {args.table}: give each the next free "
            f"number there")
    umap, gmap, moved = {}, {}, []
    gname = {}
    for f in entries(gr):
        old, new = int(f[2]), kinds["group"][f[0]]
        gname[old] = f[0]
        if old != new:
            gmap[old] = new
            moved.append(f"group {f[0]} {old}->{new}")
    for f in entries(pw):
        old, new = int(f[2]), kinds["user"][f[0]]
        if int(f[3]) not in gname:
            die(f"user {f[0]}'s group {f[3]} has no line in {root}/etc/group")
        if old != new:
            umap[old] = new
            moved.append(f"user {f[0]} {old}->{new}")
    if not umap and not gmap:
        print(f"accounts: every account of {root} has its number already")
        return 0

    # A number no account of the root names is left as it is, and stops the
    # run when the table gives it to one of the root's accounts: a file owned
    # by it would become that account's.
    olduid = {int(f[2]) for f in entries(pw)}
    oldgid = set(gname)
    newuid = {kinds["user"][f[0]] for f in entries(pw)}
    newgid = {kinds["group"][f[0]] for f in entries(gr)}
    skip = mountpoints(root)
    seen, plan, acl, stray = set(), [], [], []
    for p in walk(root, skip):
        try:
            st = os.lstat(p)
        except OSError as e:
            die(f"cannot stat {p}: {e.strerror}")
        key = (st.st_dev, st.st_ino)
        if key in seen:
            continue
        seen.add(key)
        if not stat.S_ISLNK(st.st_mode) and any(xattr(p, a) is not None for a in ACLS):
            acl.append(p)
        if st.st_uid in umap or st.st_gid in gmap:
            plan.append((p, st))
        if ((st.st_uid not in olduid and st.st_uid in newuid) or
                (st.st_gid not in oldgid and st.st_gid in newgid)):
            stray.append(f"{p} ({st.st_uid}:{st.st_gid})")
    if stray:
        die(f"{len(stray)} file(s) are owned by a number no account names, which "
            f"the table gives to an account: {' '.join(stray[:5])}")
    if acl:
        die(f"{len(acl)} file(s) carry a POSIX ACL, whose entries are numbers: "
            f"{' '.join(acl[:5])}")

    print(f"accounts: {len(moved)} renumbered: {', '.join(moved)}")
    for p, st in plan:
        uid, gid = umap.get(st.st_uid, st.st_uid), gmap.get(st.st_gid, st.st_gid)
        print(f"accounts:   {os.path.relpath(p, root)} {st.st_uid}:{st.st_gid} -> {uid}:{gid}")
    if args.dry_run:
        print(f"accounts: {len(plan)} path(s) would be re-owned (dry run)")
        return 0

    for p, st in plan:
        uid, gid = umap.get(st.st_uid, st.st_uid), gmap.get(st.st_gid, st.st_gid)
        link = stat.S_ISLNK(st.st_mode)
        cap = None if link else xattr(p, CAP)
        os.chown(p, uid, gid, follow_symlinks=False)
        if not link:
            if stat.S_IMODE(os.lstat(p).st_mode) != stat.S_IMODE(st.st_mode):
                os.chmod(p, stat.S_IMODE(st.st_mode))
            if cap is not None:
                os.setxattr(p, CAP, cap, follow_symlinks=False)

    for name, rows, kind in (("passwd", pw, "user"), ("group", gr, "group")):
        out = []
        for r in rows:
            if isinstance(r, list):
                r = list(r)
                r[2] = str(kinds[kind][r[0]])
                if kind == "user":
                    r[3] = str(kinds["group"][gname[int(r[3])]])
                r = ":".join(r)
            out.append(r)
        path = os.path.join(root, "etc", name)
        st = os.stat(path)
        tmp = path + ".accounts"
        with open(tmp, "w", encoding="utf-8") as fh:
            fh.write("\n".join(out) + "\n")
        os.chmod(tmp, stat.S_IMODE(st.st_mode))
        os.chown(tmp, st.st_uid, st.st_gid)
        os.replace(tmp, path)
    print(f"accounts: {len(plan)} path(s) re-owned; /etc/passwd and /etc/group renumbered")
    return 0


def numbers(rows):
    """{name: (id, primary gid or None)} of a passwd or group file."""
    return {f[0]: (int(f[2]), int(f[3]) if len(f) > 3 and f[3].isdigit() else None)
            for f in entries(rows)}


def cmd_compare(args):
    faults = []
    for what, old, new in (("user", passwd_of(args.old), passwd_of(args.new)),
                           ("group", group_of(args.old), group_of(args.new))):
        o, n = numbers(old), numbers(new)
        held = {v[0]: k for k, v in o.items()}
        for name, (num, gid) in sorted(n.items()):
            if name in o:
                if o[name][0] != num:
                    faults.append(f"{what} {name} is {o[name][0]} on the old root and {num} on the new")
                elif what == "user" and o[name][1] != gid:
                    faults.append(f"user {name}'s group is {o[name][1]} on the old root and {gid} on the new")
            elif num in held:
                faults.append(f"{what} {name}, only on the new root, takes {num}, "
                              f"which is {held[num]}'s on the old")
    for f in faults:
        print(f"accounts: {f}")
    if faults:
        print(f"accounts: {len(faults)} account(s) numbered otherwise than {args.old}")
        return 1
    print(f"accounts: every account of {args.old} keeps its number, and no new one takes a number of it")
    return 0


def cmd_carried(args):
    faults = []
    sp, sg = numbers(passwd_of(args.slot)), numbers(group_of(args.slot))
    mp, mg = numbers(passwd_of(args.merged)), numbers(group_of(args.merged))
    names = {}
    for what, db in (("uid", mp), ("gid", mg)):
        by = {}
        for name, (num, _) in db.items():
            by.setdefault(num, []).append(name)
        for num, who in sorted(by.items()):
            if len(who) > 1:
                faults.append(f"{what} {num} is {' and '.join(who)} after the carry")
        names[what] = {num: who[0] for num, who in by.items()}
    before = {"uid": {v[0]: k for k, v in sp.items()},
              "gid": {v[0]: k for k, v in sg.items()}}
    try:
        lines = open(args.manifest, encoding="utf-8").read().splitlines()
    except OSError as e:
        die(f"{args.manifest}: {e.strerror}")
    nowned = 0
    for line in lines:
        f = line.split()
        if not f or f[0] not in ("d", "f", "l"):
            continue
        if f[0] == "l":
            uid, gid, path = f[1], f[2], f[4]
        else:
            uid, gid, path = f[2], f[3], f[-1]
        if not (uid.isdigit() and gid.isdigit()):
            continue
        for what, num in (("uid", int(uid)), ("gid", int(gid))):
            if num == 0:
                continue
            nowned += 1
            was, now = before[what].get(num), names[what].get(num)
            if was != now:
                faults.append(f"/{path}: {what} {num} is {was or 'nobody'} in the image "
                              f"and {now or 'nobody'} after the carry")
    for f in faults:
        print(f"accounts: {f}")
    if faults:
        return 1
    print(f"accounts: no number held twice after the carry; the {nowned} owner(s) "
          f"other than root in the manifest are the image's accounts")
    return 0


def main():
    ap = argparse.ArgumentParser(prog="accounts.py")
    sub = ap.add_subparsers(dest="cmd", required=True)
    c = sub.add_parser("check")
    c.add_argument("--tree", default=TREE)
    a = sub.add_parser("apply")
    a.add_argument("--root", required=True)
    a.add_argument("--table", default=os.path.join(TREE, "ports", "accounts"))
    a.add_argument("--dry-run", action="store_true")
    m = sub.add_parser("compare")
    m.add_argument("old")
    m.add_argument("new")
    r = sub.add_parser("carried")
    r.add_argument("--manifest", required=True)
    r.add_argument("slot")
    r.add_argument("merged")
    args = ap.parse_args()
    return {"check": cmd_check, "apply": cmd_apply, "compare": cmd_compare,
            "carried": cmd_carried}[args.cmd](args)


if __name__ == "__main__":
    sys.exit(main())
