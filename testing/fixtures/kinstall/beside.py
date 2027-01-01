#!/usr/bin/env python3
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   testing/fixtures/kinstall/beside.py <harness> <scratch dir>
#
# kinstall's beside plan over disk images: the free space it finds, the
# partitions it plans, the table it writes and what it refuses, each asked of
# the harness's `beside`, whose code is the install's own and whose sfdisk is
# the host's. What it writes is compared sector by sector with what was there.
# ---------------------------------
import os, random, struct, subprocess, sys, json, zlib
# A probed disk's path is short, so the images are named from their directory.
kc = os.path.abspath(sys.argv[1])
os.chdir(sys.argv[2])
out = '.'
MIB = 2048                     # 512-byte units in a MiB
WINESP = 'C12A7328-F81F-11D2-BA4B-00A0C93EC93B'
MSR = 'E3C9E316-0B5C-4DB8-817D-F92DF00215AE'
DATA = 'EBD0A0A2-B9E5-4433-87C0-68B6B72699C7'
WINRE = 'DE94BBA4-06D1-4D40-A16A-BFD50179D6AC'
os.environ['KINSTALL_TABLE_BACKUP'] = out + '/table.sfdisk'
bad = []
# The checks ask for lvm by name and its physical volumes; this one has none.
os.makedirs(out + '/bin', exist_ok=True)
open(out + '/bin/lvm', 'w').write('#!/bin/sh\nexit 0\n')
os.chmod(out + '/bin/lvm', 0o755)
os.environ['PATH'] = os.getcwd() + '/bin:' + os.environ['PATH']

def sh(*a, stdin=None):
    return subprocess.run(a, input=stdin, capture_output=True, text=True)

def answers(name, **k):
    k = dict(dict(plan='beside', hostname='h', username='ann', password='x',
                  swap='none', luks=0), **k)
    p = '%s/%s.conf' % (out, name)
    open(p, 'w').write(''.join('%s = %s\n' % i for i in k.items()))
    return p

def disk(name, gib, c_end_gib, boot=b'\xebR\x90NTFS    ', drop=None, label='gpt'):
    """A Windows disk: ESP, MSR, C:, free space, recovery at the end. Every
    partition's first and last MiB, and the MBR's boot code, hold random
    bytes, so a write one sector outside the free space shows."""
    p = '%s/%s.img' % (out, name)
    if os.path.exists(p):
        os.unlink(p)
    total = gib * 1024 * MIB
    with open(p, 'wb') as f:
        f.truncate(total * 512)
    parts = [(2048, 100 * MIB, WINESP, 'EFI system partition'), (206848, 16 * MIB, MSR, ''),
             (239616, c_end_gib * 1024 * MIB - 239616, DATA, 'Basic data partition'),
             (total - 514 * MIB, 512 * MIB, WINRE, '')]
    if label == 'dos':
        text = 'label: dos\nstart=2048, size=%d, type=7\n' % (c_end_gib * 1024 * MIB)
        parts = []
    else:
        text = 'label: gpt\n' + ''.join('%d : start=%d, size=%d, type=%s, name="%s"\n' % ((i + 1,) + q) for i, q in enumerate(parts) if i + 1 != drop)
    r = sh('sfdisk', '-q', p, stdin=text)
    if r.returncode:
        sys.exit('  the fixture disk could not be made: ' + r.stderr)
    rnd = random.Random(name)
    with open(p, 'r+b') as f:
        f.write(rnd.randbytes(440))
        for i, (st, n, t, _) in enumerate(parts):
            if i + 1 == drop:
                continue
            f.seek(st * 512); f.write(rnd.randbytes(1 << 20))
            f.seek((st + n) * 512 - (1 << 20)); f.write(rnd.randbytes(1 << 20))
            if t == DATA:
                f.seek(st * 512); f.write(boot)
    return p

def run(img, conf, verb, ss=512, payload=5 << 20, env=None):
    return sh('env', *(env or []), kc, 'beside', img, str(ss), str(payload), conf, verb)

def snapshot(img):
    """Every byte of a sparse image, as its written extents."""
    d, fd, at = {}, os.open(img, os.O_RDONLY), 0
    end = os.fstat(fd).st_size
    while at < end:
        try:
            a = os.lseek(fd, at, os.SEEK_DATA)
        except OSError:
            break
        b = os.lseek(fd, a, os.SEEK_HOLE)
        os.lseek(fd, a, os.SEEK_SET)
        for o in range(a - a % 512, b, 512):
            s = os.pread(fd, 512, o)
            if s.strip(b'\0'):
                d[o // 512] = s
        at = b
    os.close(fd)
    return d

def changed(was, now):
    return sorted(k for k in was.keys() | now.keys() if was.get(k) != now.get(k))

def fields(text):
    return dict(l.split('=', 1) for l in text.splitlines() if '=' in l and ' : ' not in l)

def script(text):
    return [l for l in text.splitlines() if ' : ' in l]

def want(what, ok, got):
    if not ok:
        bad.append('  %s:\n%s' % (what, got))

two = answers('two')
# TWO SLOTS in 30 GiB of free space between C: and the recovery partition.
w = disk('win', 64, 32)
r = run(w, two, 'plan')
gap0, gap1 = 32 * 1024 * MIB, (64 * 1024 - 514) * MIB
want('the free space is not the run between C: and the recovery partition',
     r.stdout.startswith('gap=%d+%d windows=1 why=\ncheck=ok\nab=1 ' % (gap0, gap1 - gap0)), r.stdout + r.stderr)
want('the plan offers BIOS boot code on another system\'s disk', 'bios=-1' in r.stdout, r.stdout)
want('the partitions planned are not a KDOS ESP and an LVM volume in the lowest free entries',
     script(r.stdout) == ['5 : start=%d, size=%d, type=%s, name="KDOS EFI"' % (gap0, 512 * MIB, WINESP),
                          '6 : start=%d, size=%d, type=E6D6D379-F507-44C2-A23C-238F2A3DF928, name="KDOS"' % (gap0 + 512 * MIB, gap1 - gap0 - 512 * MIB)], r.stdout)
was, table = snapshot(w), sh('sfdisk', '-d', w).stdout
r = run(w, two, 'write')
want('the write failed', r.returncode == 0 and r.stdout == 'ok\n', r.stdout + r.stderr)
now = sh('sfdisk', '-d', w).stdout
want('the other partitions\' lines changed in the table', all(l in now.splitlines() for l in table.splitlines()) and now.count('start=') == 6, now)
# EVERY BYTE OUTSIDE THE FREE SPACE BUT THE TWO NEW ENTRIES. LBA 0 with its
# boot code included; the headers carry the checksums and the entry array's
# sector 3 holds entries 5 to 8, at both ends of the disk.
total = 64 * 1024 * MIB
got = changed(was, snapshot(w))
want('a sector outside the free space and the table changed', got == [1, 3, total - 33 + 1, total - 1], got)
kept = open(os.environ['KINSTALL_TABLE_BACKUP']).read()
want('the copy of the old table is not the old table', kept.splitlines() == [l for l in table.splitlines() if l], kept)
# A RETRY of the step finds its own partitions and leaves them.
w = disk('retry', 64, 32)
r = run(w, two, 'retry')
want('a retry of the partition step does not pass over what it wrote',
     r.stdout == 'ok\n' and sh('sfdisk', '-d', w).stdout.count('start=') == 6, r.stdout)
# THE UNDO of a failed install: the table is the old one again.
w = disk('undo', 64, 32)
table = sh('sfdisk', '-d', w).stdout
was = snapshot(w)
r = run(w, two, 'undo')
want('a failed install does not give its space back', r.stdout == 'ok\n' and sh('sfdisk', '-d', w).stdout == table and changed(was, snapshot(w)) == [], r.stdout + sh('sfdisk', '-d', w).stdout + str(changed(was, snapshot(w))))
# ONE ROOT, A SWAP PARTITION AND A HOLE IN THE ENTRIES: entry 2 is free and
# is the first taken.
w = disk('hole', 48, 32, drop=2)
r = run(w, answers('one', swap='partition', swap_mb=1024, lvm=0), 'plan')
s = script(r.stdout)
want('one root with a swap partition is not planned as ESP 2, swap 5, root 6', 'check=ok' in r.stdout and [l.split()[0] for l in s] == ['2', '5', '6'] and '0657FD6D' in s[1] and '0FC63DAF' in s[2], r.stdout)
r = run(w, out + '/one.conf', 'write')
want('one root with a swap partition is not written', r.stdout == 'ok\n', r.stdout + r.stderr)
want('BitLocker is not told from NTFS', 'windows=2' in run(disk('bl', 64, 32, b'\xebX\x90-FVE-FS-'), two, 'plan').stdout, '')
# WHAT IS REFUSED, each before anything is written.
def refused(what, img, text, conf=two, **k):
    was = snapshot(img)
    r = run(img, conf, 'plan', **k)
    want('%s is not refused with "%s"' % (what, text), ('check=' in r.stdout) and text in fields(r.stdout)['check'], r.stdout + r.stderr)
    want('%s: the plan wrote to the disk' % what, changed(was, snapshot(img)) == [], '')
refused('a full disk', disk('full', 48, 47), 'the largest unallocated space')
refused('an MBR disk', disk('mbr', 64, 32, label='dos'), 'has an MBR partition table')
refused('legacy BIOS firmware', disk('bios', 64, 32), 'started in legacy BIOS mode', env=['KI_HARNESS_BIOS=1'])
refused('a swap that does not fit', disk('sw', 48, 38), 'swap does not fit', conf=answers('bigswap', swap='file', swap_mb=9000))
h = disk('hybrid', 64, 32)
with open(h, 'r+b') as f:
    f.seek(446 + 16); f.write(bytes([0x80, 0, 2, 0, 7, 0, 0, 0]) + struct.pack('<II', 239616, 4096))
refused('a hybrid MBR', h, 'has a hybrid MBR')
h = disk('damaged', 64, 32)
with open(h, 'r+b') as f:
    f.seek(1024 + 40); f.write(b'\x01')
refused('a damaged table', h, 'has a damaged partition table')
h = disk('torn', 64, 32)
with open(h, 'r+b') as f:
    f.seek((total - 33) * 512 + 40); f.write(b'\x01')
refused('a damaged backup table', h, 'has a damaged backup partition table')
h = disk('overlap', 64, 32)
def retable(img, entry, last):
    """Entry `entry` made to end at `last`, in both copies, checksums right."""
    with open(img, 'r+b') as f:
        f.seek(1024); ent = bytearray(f.read(16384))
        ent[(entry - 1) * 128 + 40:(entry - 1) * 128 + 48] = struct.pack('<Q', last)
        for lba, at in ((1, 2), (total - 1, total - 33)):
            f.seek(lba * 512); hd = bytearray(f.read(92))
            hd[88:92] = struct.pack('<I', zlib.crc32(ent)); hd[16:20] = bytes(4)
            hd[16:20] = struct.pack('<I', zlib.crc32(hd))
            f.seek(lba * 512); f.write(hd); f.seek(at * 512); f.write(ent)
retable(h, 2, 239616 + 4096)
refused('partitions that overlap', h, 'has partitions that overlap')
# THE DISK CHANGED AFTER IT WAS LOOKED AT: another program put a partition
# into the space, and nothing is written.
a, b = disk('seen', 64, 32), disk('later', 64, 32)
sh('sfdisk', '-q', '--append', b, stdin='start=%d, size=2048, type=L\n' % (gap0 + 40 * MIB))
was = snapshot(b)
r = run(a, two, 'onto:' + b)
want('a table changed since the probe is written over', r.returncode == 1 and 'changed since it was looked at' in r.stdout and changed(was, snapshot(b)) == [], r.stdout)
# A DISK GROWN UNDER ITS TABLE: the free space ends where the table's own
# range does, since sfdisk refuses a partition past it.
g = disk('grown', 48, 16, drop=4)
os.truncate(g, 64 << 30)
r = run(g, two, 'plan')
want('the free space of a grown disk runs past its table\'s range', fields(r.stdout).get('gap', '').split(' ')[0] == '%d+%d' % (16 * 1024 * MIB, (32 * 1024 - 1) * MIB), r.stdout)
r = run(g, two, 'write')
want('a grown disk is not written', r.stdout == 'ok\n', r.stdout + r.stderr)
# AN ENTRY ALREADY THERE COMES BACK DIFFERENT: the write is a failure even
# though the new partitions are in place. The sfdisk standing in for the real
# one renames partition 3 after its --append.
real = sh('sh', '-c', 'command -v sfdisk').stdout.strip()
with open(out + '/bin/sfdisk', 'w') as f:
    f.write('#!/bin/sh\nfor last; do :; done\n%s "$@" || exit\ncase "$*" in *--append*) %s -q --part-label "$last" 3 other;; esac\n' % (real, real))
os.chmod(out + '/bin/sfdisk', 0o755)
r = run(disk('altered', 64, 32), two, 'write')
os.unlink(out + '/bin/sfdisk')
want('another partition altered by the write passes', r.returncode == 1 and 'did not come out as planned' in r.stdout, r.stdout + r.stderr)
# 4096-BYTE SECTORS: the table counts in them and sysfs does not.
def gpt4k(path, gib, parts):
    n = gib << 18
    ent = b''.join(bytes(range(16)) + bytes([i + 1]) * 16 + struct.pack('<QQQ', a, b, 0) + bytes(72) for i, (a, b) in enumerate(parts)).ljust(16384, b'\0')
    hd = struct.pack('<8sIIIIQQQQ16sQIII', b'EFI PART', 0x10000, 92, 0, 0, 1, n - 1, 6, n - 6, b'G' * 16, 2, 128, 128, zlib.crc32(ent))
    bk = hd[:24] + struct.pack('<QQ', n - 1, 1) + hd[40:72] + struct.pack('<Q', n - 5) + hd[80:]
    hd, bk = (h[:16] + struct.pack('<I', zlib.crc32(h)) + h[20:] for h in (hd, bk))
    with open(path, 'wb') as f:
        f.truncate(n * 4096); f.seek(4096); f.write(hd); f.seek(8192); f.write(ent)
        f.seek((n - 5) * 4096); f.write(ent); f.seek((n - 1) * 4096); f.write(bk)
k = out + '/k4.img'
gpt4k(k, 64, [(256, 256 + 25600 - 1), (32 << 18, (33 << 18) - 1)])
r = run(k, two, 'plan', ss=4096)
want('a 4096-byte-sector disk is planned in the wrong sectors', script(r.stdout)[:1] == ['3 : start=25856, size=131072, type=%s, name="KDOS EFI"' % WINESP], r.stdout)
# The probe's JSON says what a front end shows beside the choice.
d = json.loads(run(disk('json', 64, 32, b'\xebX\x90-FVE-FS-'), two, 'probe').stdout)['disks'][0]
want('the probe does not offer the free space', d.get('free') == {'bytes': (gap1 - gap0) * 512, 'fits': True, 'ab_fits': True, 'problem': None} and d.get('windows') is True and d.get('bitlocker') is True, d.get('free'))
if bad:
    print('\n'.join(bad)); sys.exit(1)
