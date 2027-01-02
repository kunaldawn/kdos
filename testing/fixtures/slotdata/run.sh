#!/bin/bash
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   run.sh — the data trees two slots share, over two fixture roots
#
#   run.sh <dir with kdos, kdos-bootctl and kdos-kpkg> <new work directory>
#
# data.c moves a person's files as root before anything else runs, so each
# promise it makes is a case here: a source is never changed, a copy cut by a
# power loss is never used and is gone on with, a full /home loses nothing, a
# slow copy does not hold the boot, nothing in the store is overwritten, and
# an image never erases a file only its slot holds.
#
# `mount` and `umount` are stand-ins: the read-only mount of the other slot is
# a copy of its directory, and a bind is a line of the mount table. rsync is
# the real one, behind a stand-in that can be told to be slow, to fail or to
# take the machine down with it.

set -e
BIN=$(cd "$1" && pwd)
mkdir "$2"
W=$(cd "$2" && pwd)
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
RSYNC=$(command -v rsync) || { echo "  skipped — no rsync on this host"; exit 0; }

die() { echo "  $*"; exit 1; }

mkdir -p "$W/bin" "$W/esp"
cat > "$W/bin/mount" <<'STUB'
#!/bin/sh
echo "mount $*" >> "$SD_LOG"
if [ "$1" = --bind ]; then
    echo "/dev/home ${3#"$SD_ROOT"} ext4 rw 0 0" >> "$KDOS_MOUNTS"
    exit 0
fi
[ -z "$SD_LOCKED" ] || exit 32
for d; do :; done
cp -a "$SD_OTHER/." "$d/"
STUB
cat > "$W/bin/umount" <<'STUB'
#!/bin/sh
echo "umount $*" >> "$SD_LOG"
find "${1:?}" -mindepth 1 -delete
STUB
# SD_RSYNC: `cut` copies part of the second tree and kills the whole boot,
# `slow` waits first, `fail` fails on one path.
cat > "$W/bin/rsync" <<STUB
#!/bin/bash
echo "rsync \$*" >> "\$SD_LOG"
case "\$SD_RSYNC" in
cut)
    if [ "\$(grep -c '^rsync.*data-slot/' "\$SD_LOG")" = 4 ]; then
        "$RSYNC" --exclude=z-last "\$@"
        touch "\$SD_LOG.cut"
        kill -9 "\$PPID" "\$(cat "\$SD_PID")"
        exit 1
    fi ;;
slow) sleep 3 ;;
fail) case "\$*" in *data-slot/srv/*) exit 23 ;; esac ;;
esac
exec "$RSYNC" "\$@"
STUB
chmod +x "$W/bin/"*

CASE=0
# A root with no store: what 0.4 leaves in a slot.
old_slot() {
    mkdir "$1"
    mkdir -p "$1/etc" "$1/srv/www" "$1/opt/tool/bin" "$1/var/lib/libvirt/images" \
        "$1/var/lib/samba/usershares" "$1/var/lib/fprint/kd" "$1/var/lib/boltd/devices" \
        "$1/usr/local/bin" "$1/var/lib/kpkg/db"
    printf 'VERSION="0.4"\nBUILD_ID="aaaa"\n' > "$1/etc/kdos-release"
    printf '/dev/x / ext4 defaults 0 1\n' > "$1/etc/fstab"
    printf 'page\n' > "$1/srv/www/index.html"
    printf 'odd\n' > "$1/srv/www/a b%c"$'\n'"d"
    printf 'last\n' > "$1/srv/z-last"
    ln -s www "$1/srv/site"
    printf 'tool\n' > "$1/opt/tool/bin/tool"
    chmod 750 "$1/opt/tool/bin/tool"
    ln "$1/opt/tool/bin/tool" "$1/opt/tool/bin/twin"
    truncate -s 20M "$1/var/lib/libvirt/images/vm.img"
    printf 'disk' | dd of="$1/var/lib/libvirt/images/vm.img" bs=1 seek=9000000 conv=notrunc 2>/dev/null
    head -c 300000 /dev/urandom > "$1/var/lib/libvirt/z-last"
    chmod 711 "$1/var/lib/libvirt/images"
    printf 'share\n' > "$1/var/lib/samba/usershares/docs"
    printf 'print\n' > "$1/var/lib/fprint/kd/finger"
    printf 'dock\n' > "$1/var/lib/boltd/devices/dock"
    printf 'old kdos\n' > "$1/usr/local/bin/kdos"
    printf 'mine\n' > "$1/usr/local/bin/mytool"
    printf '1.0 1\n./\n./usr/\n./usr/local/\n./usr/local/bin/\n./usr/local/bin/kdos\n' \
        > "$1/var/lib/kpkg/db/kdos-tools"
}

# The slot the new version is in, as an image fill and an arm leave it.
new_slot() {
    mkdir "$1"
    mkdir -p "$1/etc" "$1/usr/share/kdos" "$1/usr/local/bin" "$1/var/lib/kdos" "$1/var/lib/kpkg/db" \
        "$1/var/lib/libvirt/images" "$1/var/lib/libvirt/newdir" "$1/var/lib/samba/private" \
        "$1/var/lib/boltd" "$1/home" "$1/run"
    chmod 700 "$1/var/lib/samba/private"
    cp "$REPO/fs/usr/share/kdos/shared-data" "$1/usr/share/kdos/"
    printf 'VERSION="0.5"\n' > "$1/etc/kdos-release"
    printf '/dev/x / ext4 defaults 0 1\n/dev/home /home ext4 defaults 0 2\n' > "$1/etc/fstab"
    printf 'new kdos\n' > "$1/usr/local/bin/kdos"
    printf '1.1 1\n./\n./usr/local/bin/\n./usr/local/bin/kdos\n' > "$1/var/lib/kpkg/db/kdos-tools"
}

# Everything about a tree a copy could change.
listing() {
    ( cd "$1"
      find . -mindepth 1 -printf '%P %y %m %U %G %s %T@ %l %n\0' | LC_ALL=C sort -z | sha256sum
      find . -type f -print0 | LC_ALL=C sort -z | xargs -0r sha256sum | sha256sum )
}

# A start: the mount table is the kernel's, so each begins with /home alone.
table() { printf '/dev/x / ext4 rw 0 0\n/dev/home /home ext4 rw 0 0\n' > "$W/mounts"; }
boot() { table; again "$@"; }
again() {
    : > "$W/log"
    env PATH="$W/bin:$PATH" SD_LOG="$W/log" SD_ROOT="$NEW" SD_OTHER="$OLD" \
        SD_RSYNC="$SD_RSYNC" SD_PID="$W/pid" SD_LOCKED="$SD_LOCKED" \
        KDOS_MOUNTS="$W/mounts" KDOS_BOOTSTATE="$W/esp/bootstate" \
        KDOS_CMDLINE="$W/cmdline" KDOS_SYSROOT="$NEW" KDOS_DATA_FREE="$FREE" \
        KDOS_DATA_WAIT="$WAIT" \
        bash -c 'echo $$ > "$SD_PID"; exec "$@"' _ "$BIN/kdos-bootctl" carry-data "$@" > "$W/out" 2>&1
}
said() { grep -qF -- "$1" "$W/out" || { echo "  $2; it said:"; cat "$W/out"; exit 1; }; }
slots() { sed -i "s/^active .*/active   = $1/; s/^try .*/try      = $2/" "$W/esp/bootstate"; }
fresh() {
    CASE=$((CASE + 1)); OLD="$W/old$CASE"; NEW="$W/new$CASE"; D="$NEW/home/.kdos/data"
    old_slot "$OLD"; new_slot "$NEW"; before=$(listing "$OLD")
    slots a b; SD_RSYNC=; SD_LOCKED=; FREE=; WAIT=60
}
untouched() { [ "$(listing "$OLD")" = "$before" ] || die "$1: the other slot was changed"; }

printf 'kdos_slot=b\n' > "$W/cmdline"
set_slot() { KDOS_BOOTSTATE="$W/esp/bootstate" "$BIN/kdos-bootctl" set-slot "$@" >/dev/null; }
set_slot a AAAA-1111
set_slot b BBBB-2222

# ── the first start after an update from 0.4 ──
fresh
boot || { cat "$W/out"; die "the first start failed"; }
untouched "the first start"
[ "$(cat "$D/srv/www/index.html")" = page ] && [ "$(readlink "$D/srv/site")" = www ] \
    && [ "$(cat "$D/srv/www/a b%c"$'\n'"d")" = odd ] && [ "$(stat -c %a "$D/opt/tool/bin/tool")" = 750 ] \
    && [ "$D/opt/tool/bin/tool" -ef "$D/opt/tool/bin/twin" ] \
    && cmp -s "$OLD/var/lib/libvirt/images/vm.img" "$D/var/lib/libvirt/images/vm.img" \
    && [ "$(cat "$D/var/lib/samba/usershares/docs")" = share ] \
    || die "the other slot's data is not in the store as it was"
[ "$(stat -c %b "$D/var/lib/libvirt/images/vm.img")" -lt 1000 ] || die "a sparse disk image was filled out"
[ "$(stat -c %a "$D/var/lib/libvirt/images")" = 711 ] && [ -d "$D/var/lib/libvirt/newdir" ] \
    && [ "$(stat -c %a "$D/var/lib/samba/private")" = 700 ] \
    || die "the store's directories are not the old slot's and the new version's together"
[ "$(stat -c %a "$D")" = 700 ] || die "the store is open to every user"
grep -qx "mount --bind $D/srv $NEW/srv" "$W/log" && grep -qx "mount --bind $D/opt $NEW/opt" "$W/log" \
    && grep -qx "mount --bind $D/var/lib/libvirt $NEW/var/lib/libvirt" "$W/log" \
    || { cat "$W/log"; die "the trees were not bound"; }
[ "$(cat "$NEW/usr/local/bin/mytool")" = mine ] && [ "$(cat "$NEW/usr/local/bin/kdos")" = "new kdos" ] \
    || die "/usr/local did not get the person's file alone"
! grep -q "bind.*usr/local" "$W/log" || die "/usr/local was bound, which hides the new version's commands"
[ "$(cat "$NEW/var/lib/fprint/kd/finger")" = print ] && [ "$(cat "$NEW/var/lib/boltd/devices/dock")" = dock ] \
    || die "fingerprints and Thunderbolt devices were not brought"
grep -qx "mount -o ro,nosuid,nodev,noexec UUID=AAAA-1111 $NEW/run/kdos/data-slot" "$W/log" \
    && [ ! -e "$NEW/run/kdos/data-slot" ] || die "the other slot was not mounted read-only, or is still mounted"
[ ! -e "$NEW/var/lib/kdos/data-notes" ] || { cat "$NEW/var/lib/kdos/data-notes"; die "a start with nothing wrong left a note"; }

# The second start does nothing but bind.
printf 'newer\n' > "$D/srv/www/index.html"
rm "$D/opt/tool/bin/twin"
boot || die "the second start failed"
! grep -q 'rsync\|UUID' "$W/log" || { cat "$W/log"; die "the second start copied again"; }
[ "$(cat "$D/srv/www/index.html")" = newer ] && [ ! -e "$D/opt/tool/bin/twin" ] \
    || die "the second start put the old slot's data back"
again || die "a run with everything in place failed"
[ ! -s "$W/log" ] || { cat "$W/log"; die "a run with everything in place did something"; }
echo "  the first start brings /srv, /opt, the stores, /usr/local's own files and the enrolments, the source unchanged; the second only binds"

# ── an image over the slot they came from ──
I="$W/img"
mkdir -p "$I/keys" "$I/v6/etc" "$I/v6/usr/bin" "$I/v6/dev" "$I/v6/boot" "$I/v6/ports" "$I/v6/home" "$I/v6/var/lib/samba"
( cd "$I" && "$BIN/kdos-kpkg" kpkg keygen release >/dev/null 2>&1 ) || die "keygen failed"
cp "$I/release.pub" "$I/keys/"
printf 'kdos-tree 1\ncommit %s\ntime 1800000000\nversion 0.6\n' "$(printf '6%.0s' $(seq 40))" > "$I/v6/ports/TREE"
printf 'VERSION="0.6"\n' > "$I/v6/etc/kdos-release"
printf 'root:x:0:0::/root:/bin/sh\n' > "$I/v6/etc/passwd"
printf 'hi\n' > "$I/v6/usr/bin/hi"
printf 'k\n' > "$I/v6/boot/vmlinuz-kdos"; printf 'i\n' > "$I/v6/boot/initramfs.cpio.gz"
img() { env KPKG_KEYRING="$I/keys" KDOS_UPDATE_SYSROOT="$NEW" "$BIN/kdos" image "$@"; }
img make "$I/v6" "$I/r6" --version 0.6 --key "$I/release.key" > "$W/out" 2>&1 \
    || { cat "$W/out"; die "the fixture image could not be made"; }
# refused <root> <what the refusal names>: and the root is as it was.
refused() {
    local was rc=0
    was=$(listing "$1")
    img unpack "$I/r6" "$1" > "$W/out" 2>&1 || rc=$?
    [ "$rc" = 3 ] && grep -q "$2" "$W/out" || { cat "$W/out"; die "an image over data only the slot holds exited $rc"; }
    [ "$(listing "$1")" = "$was" ] || die "the refused fill changed the slot"
}
# The store has moved on since the copy: a file changed and one deleted
# there are still held by the record of what was copied.
mkdir "$OLD/var/lib/kdos"
cp "$D/.held/AAAA-1111" "$OLD/var/lib/kdos/data-held"
cp -a "$OLD" "$W/t1"
img unpack "$I/r6" "$W/t1" > "$W/out" 2>&1 || { cat "$W/out"; die "an image over a slot whose data was copied is refused"; }
[ ! -e "$W/t1/srv" ] && [ "$(cat "$W/t1/usr/bin/hi")" = hi ] || die "the accepted fill is not the image"
# The old version was started again and wrote a file.
cp -a "$OLD" "$W/t2"; printf 'late\n' > "$W/t2/srv/late"; printf 'x\n' >> "$W/t2/usr/local/bin/mytool"
refused "$W/t2" 'nowhere else.*/usr/local (1 file,.*/srv (1 file,'
img unpack "$I/r6" "$W/t2" --drop-data > "$W/out" 2>&1 && [ ! -e "$W/t2/srv" ] \
    || { cat "$W/out"; die "--drop-data did not write the image"; }
# Nothing recorded: every file counts, unless the store has the same one.
fresh
cp -a "$OLD" "$W/t3"
refused "$W/t3" 'nowhere else.*/usr/local (1 file,.*/opt (2 files,.*/srv (4 files,.*/var/lib/libvirt (2 files,'
mkdir -p "$D/var/lib"
cp -a "$OLD/srv" "$OLD/opt" "$D/"; cp -a "$OLD/var/lib/libvirt" "$OLD/var/lib/samba" "$D/var/lib/"
cp "$OLD/usr/local/bin/mytool" "$NEW/usr/local/bin/"
img unpack "$I/r6" "$W/t3" > "$W/out" 2>&1 || { cat "$W/out"; die "an image over data the store holds was refused"; }
echo "  an image that would erase a file nothing else holds is refused with the slot unchanged; what was copied, or --drop-data, lets it in"

# ── a power cut in the middle of a tree ──
fresh
SD_RSYNC=cut
boot 2>/dev/null || true
[ -e "$W/log.cut" ] || { cat "$W/log"; die "the cut case never cut a copy"; }
untouched "a cut copy"
for p in srv opt var/lib/libvirt var/lib/samba; do
    [ ! -e "$D/$p" ] || die "/$p is in use after a cut start"
done
grep -q '^copying /' "$NEW/var/lib/kdos/data-shared" || die "the cut start recorded no copy in progress"
[ -z "$(find "$D/.incoming" -name z-last -path '*libvirt*')" ] || die "the cut tree is whole, so the case proves nothing"
refused "$OLD" 'nowhere else.*/var/lib/libvirt'
find "$NEW/run/kdos" -mindepth 1 -delete
SD_RSYNC=
slots a ""
boot || { cat "$W/out"; die "the start after the cut failed"; }
for p in srv opt var/lib/samba/usershares var/lib/libvirt/images; do
    diff -r "$OLD/$p" "$D/$p" || die "/$p is not whole after the cut"
done
cmp "$OLD/var/lib/libvirt/z-last" "$D/var/lib/libvirt/z-last" || die "the file the cut left out never came"
untouched "the start after the cut"
echo "  a power cut leaves no half tree in use, and the next start finishes the copy, confirmed or not"

# ── no room ──
fresh
FREE=$(( (1 << 30) + 24576 ))
boot || true
untouched "a full /home"
said "has no room for" "a full /home was not said"
grep -q 'carry-data --rescue' "$NEW/var/lib/kdos/data-notes" || die "a full /home left no notice"
grep -qx 'left /var/lib/libvirt' "$NEW/var/lib/kdos/data-shared" || die "the tree that did not fit was not recorded"
[ -d "$D/var/lib/libvirt" ] && [ -z "$(find "$D/var/lib/libvirt" -type f)" ] || die "a tree that does not fit was copied in part"
refused "$OLD" 'nowhere else.*/var/lib/libvirt'
FREE=
again --rescue || { cat "$W/out"; die "the rescue failed"; }
for p in srv opt var/lib/samba/usershares var/lib/libvirt/images; do
    diff -r "$OLD/$p" "$D/$p" || die "the rescue did not bring /$p"
done
! grep -q '^left' "$NEW/var/lib/kdos/data-shared" || die "a rescued path is still recorded as left"
boot || die "the start after the rescue failed"
[ ! -e "$NEW/var/lib/kdos/data-notes" ] || die "the notice outlived the rescue"
untouched "the rescue"
# A file the old version wrote later goes beside the store, whose tree is in use.
printf 'late\n' > "$OLD/srv/late"
again --rescue || { cat "$W/out"; die "the second rescue failed"; }
[ ! -e "$D/srv/late" ] && find "$D/.kept" -path '*/srv/late' | grep -q . || die "a later file was lost, or put in a tree in use"
echo "  a full /home loses nothing, says so, and --rescue brings the rest once there is room"

# ── a slow copy ──
fresh
SD_RSYNC=slow; WAIT=1
t0=$(date +%s)
boot || true
t1=$(date +%s)
[ $((t1 - t0)) -lt 12 ] || die "a slow copy held the boot for $((t1 - t0)) seconds"
said "is still being copied out of slot a while you work" "a copy going on was not said"
[ ! -e "$D/var/lib/libvirt" ] || die "a tree still being copied is in use"
printf 'made meanwhile\n' > "$NEW/var/lib/libvirt/meanwhile"
env PATH="$W/bin:$PATH" KDOS_MOUNTS="$W/mounts" KDOS_BOOTSTATE="$W/esp/bootstate" KDOS_CMDLINE="$W/cmdline" \
    KDOS_SYSROOT="$NEW" "$BIN/kdos-bootctl" carry-data > "$W/out" 2>&1 || true
said "still being copied" "a second run did not see the copy going on"
for _ in $(seq 120); do
    [ -e "$NEW/run/kdos/data-slot" ] || break
    sleep 0.5
done
[ ! -e "$NEW/run/kdos/data-slot" ] || die "the copy in the background never ended"
SD_RSYNC=; WAIT=60
boot || { cat "$W/out"; die "the start after a slow copy failed"; }
diff -r "$OLD/var/lib/libvirt/images" "$D/var/lib/libvirt/images" && [ "$(cat "$D/srv/www/index.html")" = page ] \
    || die "the background copy is not in place at the next start"
! grep -q 'rsync.*data-slot' "$W/log" || die "the next start copied the trees again"
find "$D/.kept" -name meanwhile | grep -q . || die "what this version wrote meanwhile was lost"
said "/home/.kdos/data/.kept/" "where the meanwhile file went was not said"
untouched "a slow copy"
echo "  a slow copy lets the boot go on, ends in the background and is used from the next start; what was written meanwhile is kept"

# ── a path that fails, and a slot that cannot be read ──
fresh
SD_RSYNC=fail
boot || true
said "/srv could not be copied out of slot a" "a failed copy was not said"
[ -f "$D/opt/tool/bin/tool" ] && grep -qx 'left /srv' "$NEW/var/lib/kdos/data-shared" \
    || die "one failed path took the others with it"
untouched "a failed copy"
fresh
SD_LOCKED=1
boot || die "a slot that cannot be read failed the start"
said "slot a cannot be read" "a slot that cannot be read was not said"
grep -qx "mount --bind $D/srv $NEW/srv" "$W/log" || die "the trees are not shared when the other slot cannot be read"
if again --rescue; then die "a rescue from a slot that cannot be read was a success"; fi
echo "  one failed path leaves the others, and a closed slot is said and stays"

# ── the old version used again between the copy and its use ──
# copied_late: a first start whose copies all end after it.
copied_late() {
    SD_RSYNC=slow; WAIT=0
    boot || true
    for _ in $(seq 240); do
        [ -e "$NEW/run/kdos/data-slot" ] || break
        sleep 0.5
    done
    [ ! -e "$NEW/run/kdos/data-slot" ] || die "the copy in the background never ended"
    [ ! -e "$D/srv" ] && [ -e "$D/.incoming/srv" ] || die "the late copy was not left staged"
    SD_RSYNC=; WAIT=60
}
fresh
copied_late
printf 'written since\n' > "$OLD/srv/www/index.html"
boot || { cat "$W/out"; die "the start after the old version's failed"; }
[ "$(cat "$D/srv/www/index.html")" = "written since" ] \
    || die "a staged copy older than the slot it came from was put in use"
# The update given up and made again later: the new version's record is gone.
fresh
copied_late
rm -r "$NEW/var/lib/kdos"; mkdir "$NEW/var/lib/kdos"
printf 'written since\n' > "$OLD/srv/www/index.html"; rm "$OLD/srv/z-last"
before=$(listing "$OLD")
boot || { cat "$W/out"; die "the first start of a second update failed"; }
[ "$(cat "$D/srv/www/index.html")" = "written since" ] && [ ! -e "$D/srv/z-last" ] \
    || die "a second update used the copy an earlier one left"
untouched "a second update"
[ ! -e "$D/.incoming" ] || die "the staging directory outlived the copies"
echo "  a staged copy the old version has written past is made again, not used"

# ── directories, and links in them ──
fresh
mkdir "$OLD/srv/empty" "$OLD/var/lib/kolibri"; mkdir "$OLD/var/lib/kolibri/alone"
chmod 2770 "$OLD/srv/empty" "$OLD/var/lib/kolibri/alone"
boot || { cat "$W/out"; die "a start with empty directories failed"; }
[ "$(stat -c %a "$D/srv/empty")" = 2770 ] && [ "$(stat -c %a "$D/var/lib/kolibri/alone" 2>&1)" = 2770 ] \
    || die "an empty directory of the other slot was not brought"
# A person who may write in a shared tree puts a link where this slot has a
# directory: nothing is made where it leads.
fresh
mkdir -p "$NEW/srv/u/a/b" "$D/srv/u" "$W/outside"; ln -s "$W/outside" "$D/srv/u/a"
slots b ""
boot || { cat "$W/out"; die "a start over a link in the store failed"; }
[ -z "$(ls -A "$W/outside")" ] || die "a start made a directory through a link in the store"
# A tree nested past what one stack or the open files hold ends no start.
fresh
slots b ""
python3 -I - "$NEW/srv" 1800 <<'PY'
import os, sys
os.makedirs(sys.argv[1], exist_ok=True)
os.chdir(sys.argv[1])
for _ in range(int(sys.argv[2])):
    os.mkdir("d")
    os.chdir("d")
open("end", "w").close()
PY
rc=0; boot || rc=$?
[ "$rc" -lt 2 ] && grep -qx "mount --bind $D/opt $NEW/opt" "$W/log" \
    || { tail -3 "$W/out"; die "a deep tree ended the start (exit $rc)"; }
echo "  empty directories come along, a link in the store is not followed, and a deep tree stops no other"

# ── a first start that had no /home ──
fresh
printf '/dev/x / ext4 rw 0 0\n' > "$W/mounts"
again || true
slots b ""
boot || { cat "$W/out"; die "the start after one without /home failed"; }
[ "$(cat "$D/srv/www/index.html" 2>&1)" = page ] \
    || die "the other slot's data was never brought after a first start without /home"
untouched "a first start without /home"
echo "  a first start without /home leaves the copy to the next one"

# ── an earlier trial's store, and a path that is a person's own ──
fresh
mkdir -p "$D/srv"; printf 'from a failed trial\n' > "$D/srv/old-trial"
printf '/dev/disk /opt ext4 defaults 0 2\n' >> "$NEW/etc/fstab"
boot || { cat "$W/out"; die "the start over an earlier store failed"; }
[ "$(cat "$D/srv/www/index.html")" = page ] && find "$D/.kept" -name old-trial | grep -q . \
    || die "the store's earlier tree was overwritten or lost"
! grep -q "bind.*/opt" "$W/log" || die "a path the fstab mounts was bound over"
untouched "an earlier store"
fresh
printf '/dev/x / ext4 rw 0 0\n' > "$W/mounts"
if again; then die "a start without /home was a success"; fi
[ ! -e "$NEW/home/.kdos" ] && [ ! -s "$W/log" ] || die "without /home a store was made in the slot"
echo "  an earlier store is set aside, a path of the person's own is left alone, and no /home means no store"

# ── a machine with one slot, and a confirmed slot with its own data ──
fresh
slots b ""
cp "$W/esp/bootstate" "$W/two"
sed -i 's/^slot_a .*/slot_a   = /' "$W/esp/bootstate"
boot || die "one slot failed"
[ ! -s "$W/log" ] && [ ! -e "$NEW/home/.kdos" ] || die "a machine with one slot was changed"
cp "$W/two" "$W/esp/bootstate"
mkdir "$NEW/srv"; printf 'own\n' > "$NEW/srv/own"; chmod 2775 "$NEW/srv"
boot || { cat "$W/out"; die "a confirmed slot's start failed"; }
[ "$(cat "$D/srv/own")" = own ] && [ "$(stat -c %a "$D/srv")" = 2775 ] && [ -f "$NEW/srv/own" ] \
    && [ ! -e "$D/srv/www" ] || die "a confirmed slot did not share its own tree"
echo "  one slot is left alone; a confirmed slot shares its own data and reads no other"

# ── the arm ──
R="$W/run"; S="$W/slot"
old_slot "$R"; new_slot "$S"
mkdir -p "$R/usr/share/kdos" "$R/var/lib/kdos" "$R/etc/kdos" "$R/var/lib/other"
cp "$REPO/fs/usr/share/kdos/shared-data" "$R/usr/share/kdos/"
printf 'x\n' > "$R/usr/local/bin/newname"
printf './usr/local/bin/newname\n' >> "$S/var/lib/kpkg/db/kdos-tools"
printf 'shipped\n' > "$S/usr/local/bin/newname"
printf 'carry = /srv\ncarry = /var/lib/other\n' > "$R/etc/kdos/update.conf"
printf 'o\n' > "$R/var/lib/other/o"
printf 'shared /srv\n' > "$R/var/lib/kdos/data-shared"
"$BIN/kdos" image carry "$R" "$S" > "$W/out" 2>&1 || { cat "$W/out"; die "the arm's carry failed"; }
[ "$(cat "$S/var/lib/fprint/kd/finger")" = print ] && [ "$(cat "$S/var/lib/boltd/devices/dock")" = dock ] \
    || die "the arm does not carry fingerprints and Thunderbolt devices"
[ "$(cat "$S/usr/local/bin/mytool")" = mine ] && [ "$(cat "$S/usr/local/bin/kdos")" = "new kdos" ] \
    || die "the arm did not carry /usr/local's own files alone"
[ "$(cat "$S/usr/local/bin/newname")" = shipped ] && [ "$(cat "$S/usr/local/bin/newname.kdos-kept")" = x ] \
    || die "a file the new release ships did not win with the person's beside it"
[ ! -e "$S/srv" ] && [ -f "$S/var/lib/other/o" ] || die "a shared tree was copied into the slot, or a carry = path was not"
echo "  the arm carries the enrolments and what no package owns in /usr/local, and copies no shared tree"
