#!/bin/bash
# kdos-sysupdated on a bus of its own, against fixture slots.
#
#   drive.sh OUT DAEMON CLIENT POLKITSTUB KDOS-TOOLS CLOCKSTEP
#
# Run by testing/selftest.sh, which builds the four binaries and the
# clockstep.so preload that steps the daemon's wall clock; runnable alone
# with the same arguments. The daemon serves a private session bus with
# --session and keeps every file under OUT/root (--root), as Discover finds
# it with DISCOVER_TEST_SYSUPDATE=1. `kdos` is the stub beside this script;
# `kdos-bootctl` is the real one, on a fixture ESP.
#
# What is asserted is the conversation: Discover's call order and the
# replies it acts on (sysupclient), the API Discover's proxies are generated
# from (apidiff.py against the vendored XML), the polkit action each method
# names and whether it lets the agent ask, the AppStream file, the two-mark
# bless and the greeter's mark, also with the wall clock stepped back while
# the greeter's minute runs. Prints `FAIL` lines and exits 1 on the first
# failed group.
set -u
O=$1 DAEMON=$2 CLIENT=$3 PKSTUB=$4 KTOOLS=$5 CLOCKSTEP=$6
DAEMON_ENV=()
HERE=$(cd "$(dirname "$0")" && pwd)
VENDORED=$HERE/../../../src/daemons/kdos-sysupdated/tests/org.freedesktop.sysupdate1.xml
SLOTS_XML=$HERE/../../../src/desktop/kcm-kdos-system/io.kdos.Slots1.xml
F=$O/fix R=$O/root E=$O/esp BIN=$O/bin
fail=0

rm -rf "$F" "$R" "$E" "$BIN"
mkdir -p "$F/proc" "$R/etc/sddm.conf.d" "$R/usr/bin" "$R/var/lib/kdos" \
         "$R/run/kdos/bless" "$E/EFI/kdos/a" "$E/EFI/kdos/b" "$BIN"
cp "$HERE/kdos" "$BIN/kdos"
chmod +x "$BIN/kdos"
ln -s "$KTOOLS" "$BIN/kdos-bootctl"

# A refusal's text on busctl's stderr, also as root where /dev/kmsg is
# writable and would otherwise take it.
export SYSTEMD_LOG_TARGET=console
export SU_FIX=$F SU_ROOT=$R SU_ESP=$E
export PATH="$BIN:$PATH"
export KDOS_BOOTSTATE=$E/EFI/kdos/bootstate
export KDOS_CMDLINE=$F/cmdline KDOS_SYSROOT=$R KDOS_BOOT_ID=fixture-boot-1
export KDOS_REBOOT_ENTRY=$R/run/systemd/reboot-to-boot-loader-entry
unset KDOS_EFIVARS
# The mount table kdos-bootctl reads for the live medium: an installed root
# here, since a container's own `/` is an overlay too.
printf '/dev/vda2 / ext4 rw 0 0\n' > "$F/mounts"
export KDOS_MOUNTS=$F/mounts

printf 'kdos_slot=a root=UUID=AAAA-1111 rw\n' > "$F/cmdline"
printf 'NAME="KDOS"\nVERSION_ID="0.2"\nBUILD_ID="a81bec1c"\n' > "$R/etc/os-release"
printf 'VERSION="0.2.13"\n' > "$R/etc/kdos-release"
printf '1:2345:respawn:/usr/local/sbin/kdos-dm\n' > "$R/etc/inittab"
printf '#!/bin/sh\n' > "$R/usr/bin/sddm"
chmod +x "$R/usr/bin/sddm"
kdos-bootctl set-slot a AAAA-1111 >/dev/null
kdos-bootctl set-slot b BBBB-2222 >/dev/null
printf 'fetch ok %s tree current\n' "$(date +%s)" > "$R/var/lib/kdos/update.state"

doc() {   # <offer>; $INST is the version the writing system was
    printf '{"behind":3,"orphans":0,"tree":"29d742c14cc8aef873af7f1f28e267d6318facc2","version":"%s","installed":"'"${INST:-0.2.13}"'","problem":null,"detail":"","covered":3,"uncovered":0,"size":4096,"offer":"%s","lane":"binhost","signed_by":{"key":"0123456789abcdef","name":"KDOS release"},"verified":1761600000,"binhost":"https://example.invalid/binhost-%s","channel":"https://example.invalid/latest","notes":"Plasma 6.8.2.\\n\\nKonsole & Kate <fixed>.","checked":1761600000,"date":"2026-10-28","packages":[{"name":"aerc","have":"0.22.0","want":"0.23.0-1","binary":true},{"name":"curl","have":"8.11.0","want":"8.12.1-1","binary":true},{"name":"nftables","have":"1.1.1","want":"1.1.3-2","binary":true}]}\n' "$1" "$1" "$1"
}
put_doc() {   # <offer>: renamed into place, as `kdos update check --out` does
    doc "$1" > "$R/var/lib/kdos/update.json.new"
    mv "$R/var/lib/kdos/update.json.new" "$R/var/lib/kdos/update.json"
    printf '%s\n' "$1" > "$F/version"
}
put_doc 0.2.14

cat > "$F/bus.conf" <<'BUS'
<!DOCTYPE busconfig PUBLIC "-//freedesktop//DTD D-BUS Bus Configuration 1.0//EN"
 "http://www.freedesktop.org/standards/dbus/1.0/busconfig.dtd">
<busconfig>
  <type>session</type>
  <listen>unix:tmpdir=/tmp</listen>
  <policy context="default">
    <allow send_destination="*" eavesdrop="true"/>
    <allow eavesdrop="true"/>
    <allow own="*"/>
  </policy>
</busconfig>
BUS
dbus-daemon --config-file="$F/bus.conf" --print-address=3 --fork \
    --print-pid=4 3>"$F/addr" 4>"$F/buspid"
A=$(cat "$F/addr")
export DBUS_SESSION_BUS_ADDRESS=$A
trap 'kill $(cat "$F/buspid") 2>/dev/null; [ -n "${DPID:-}" ] && kill $DPID 2>/dev/null; [ -n "${PKPID:-}" ] && kill $PKPID 2>/dev/null' EXIT

bc() { busctl --address="$A" "$@"; }
owner() {   # wait for a name, ten seconds at most
    for _i in $(seq 1 100); do
        dbus-send --session --print-reply --dest=org.freedesktop.DBus / \
            org.freedesktop.DBus.NameHasOwner "string:$1" 2>/dev/null |
            grep -q 'boolean true' && return 0
        sleep 0.1
    done
    return 1
}
wait_for() {   # <seconds> <command...>
    _t=$1; shift
    for _i in $(seq 1 $((_t * 10))); do
        "$@" && return 0
        sleep 0.1
    done
    return 1
}
start_daemon() {   # extra arguments; a later option overrides an earlier one
    env "${DAEMON_ENV[@]}" "$DAEMON" --session --root "$R" --proc "$F/proc" --bless-after 2 \
        --tick 1 --refresh-after 0 "$@" >> "$F/daemon.log" 2>&1 &
    DPID=$!
    owner org.freedesktop.sysupdate1 && owner io.kdos.Slots1 ||
        { echo "  FAIL  the daemon did not take its names"; cat "$F/daemon.log"; exit 1; }
}
stop_daemon() {
    kill "$DPID" 2>/dev/null
    wait "$DPID" 2>/dev/null
    DPID=""
}
want() {   # <file> <line> — the line, exactly
    grep -qxF -- "$2" "$1" && return 0
    echo "  FAIL  expected in $(basename "$1"):"
    echo "          $2"
    echo "        got:"
    sed 's/^/          /' "$1"
    fail=1
    return 1
}
want_re() {   # <file> <regex>
    grep -qE -- "$2" "$1" && return 0
    echo "  FAIL  expected /$2/ in $(basename "$1"):"
    sed 's/^/          /' "$1"
    fail=1
    return 1
}
prop() {   # <property> of io.kdos.Slots1
    bc get-property io.kdos.Slots1 /io/kdos/Slots1 io.kdos.Slots1 "$1"
}

: > "$F/pk.rules"
"$PKSTUB" "$F/pk.rules" "$F/pk.log" 2>>"$F/daemon.log" &
PKPID=$!
owner org.freedesktop.PolicyKit1 || { echo "  FAIL  the polkit stub did not start"; exit 1; }
start_daemon

# ── Discover's flow ────────────────────────────────────────────────────────
timeout 60 "$CLIENT" discover > "$F/flow.txt" 2>&1
want "$F/flow.txt" "PING ok"
want "$F/flow.txt" "TARGET host kdos /org/freedesktop/sysupdate1/target/host"
want "$F/flow.txt" "APPSTREAM file://$R/run/kdos/sysupdate/io.kdos.system.metainfo.xml"
want "$F/flow.txt" "VERSION 0.2.13 (slot A)"
want "$F/flow.txt" "CHECKNEW 0.2.14"
want "$F/flow.txt" "ACQUIRE 0.2.14 1 /org/freedesktop/sysupdate1/job/_1"
want "$F/flow.txt" "REMOVED 1 /org/freedesktop/sysupdate1/job/_1 0"
want "$F/flow.txt" "INSTALL 0.2.14 2 /org/freedesktop/sysupdate1/job/_2"
want "$F/flow.txt" "REMOVED 2 /org/freedesktop/sysupdate1/job/_2 0"
# Progress climbs, never reaches 100 before the end, and ends at 100.
awk '/^PROGRESS/ { if ($2 < last) bad = 1; last = $2; n++ }
     END { exit !(n >= 2 && !bad && last == 100) }' "$F/flow.txt" ||
    { echo "  FAIL  Acquire's progress did not climb to 100:"; grep PROGRESS "$F/flow.txt"; fail=1; }
want_re "$F/calls" "^update apply --acquire --mount --progress 3$"
want_re "$F/calls" "^update apply --arm --mount --progress 3$"
want_re "$F/pk.log" "^CHECK org.freedesktop.sysupdate1.check flags=1 subject=system-bus-name:"
want_re "$F/pk.log" "^CHECK org.freedesktop.sysupdate1.update flags=1 subject=system-bus-name:"
[ "$fail" = 0 ] || exit 1
echo "  Discover's order: Ping, ListTargets, GetAppStream, GetVersion, CheckNew, Acquire with progress, Install"

# ── the slot is armed, and the session can see it ──────────────────────────
grep -q '^try      = b$' "$KDOS_BOOTSTATE" || { echo "  FAIL  Install did not arm slot b"; fail=1; }
[ "$(cat "$KDOS_REBOOT_ENTRY" 2>/dev/null)" = kdos-b ] ||
    { echo "  FAIL  the logout screen's boot entry is not kdos-b"; fail=1; }
kdos-bootctl list --json=short > "$F/list.json"
want_re "$F/list.json" '"id":"kdos-b","title":"KDOS 0.2.14 \(slot B\)","showTitle":"KDOS 0.2.14 \(slot B\)"'
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target CheckNew > "$F/again.txt"
want "$F/again.txt" 's ""'
prop State > "$F/state.txt"
want_re "$F/state.txt" '"rebootRequired" b true'
want_re "$F/state.txt" '"onTrial" b false'
want_re "$F/state.txt" '"signer" s "KDOS release" "signerKey" s "0123456789abcdef" "verified" x 1761600000'
want_re "$F/state.txt" '"trying" s "b" "running" s "a"'
want_re "$F/state.txt" '"phase" s "armed" "version" s "0.2.14"'
prop TrySlot > "$F/tryslot.txt"
want "$F/tryslot.txt" 's "b"'
bc call io.kdos.Slots1 /io/kdos/Slots1 io.kdos.Slots1 ListSlots > "$F/slots.txt"
want_re "$F/slots.txt" '^aa\{sv\} 2 18 "id" s "a" "title" s "KDOS 0.2.13 \(slot A\)" "present" b true "version" s "0.2.13"'
want_re "$F/slots.txt" '"id" s "b" "title" s "KDOS 0.2.14 \(slot B\)" "present" b true "version" s "0.2.14"'
want_re "$F/slots.txt" '"confirmed" b true "trial" b false "failed" b false "abandoned" b false "incomplete" b false "bootable" b false "reason" s "This is already the version the computer starts." "state" s "confirmed"'
want_re "$F/slots.txt" '"trial" b true .* "state" s "trial"'
[ "$fail" = 0 ] || exit 1
echo "  after Install: try = b, the logout entry, CheckNew empty, Slots1 armed"

# ── the AppStream file ─────────────────────────────────────────────────────
AS=$R/run/kdos/sysupdate/io.kdos.system.metainfo.xml
python3 -I -c 'import sys, xml.etree.ElementTree as E; E.parse(sys.argv[1])' "$AS" ||
    { echo "  FAIL  the AppStream file is not well-formed XML"; fail=1; }
want_re "$AS" '<component type="operating-system">'
want_re "$AS" '<project_license>MIT</project_license>'
want_re "$AS" '<release version="0.2.14" type="stable" date="2026-10-28">'
want_re "$AS" 'Signed by KDOS release \(ed25519 0123…cdef\), verified on this machine\.'
want_re "$AS" 'Konsole &amp; Kate &lt;fixed&gt;\.'
want_re "$AS" '3 packages from the signed binhost: aerc, curl and nftables; 4\.0K to download\. They are installed into slot B'
# The same offer on the image lane says so, and names no packages.
doc 0.2.14 | sed 's/"lane":"binhost"/"lane":"image"/' > "$R/var/lib/kdos/update.json.new"
mv "$R/var/lib/kdos/update.json.new" "$R/var/lib/kdos/update.json"
wait_for 5 grep -q 'The signed system image of 0.2.14' "$AS" ||
    { echo "  FAIL  an image-lane document did not reach the AppStream file"; fail=1; }
want_re "$AS" 'The signed system image of 0\.2\.14, written whole; 4\.0K to download\. It is written into slot B'
# The verb follows the lane's origin, not the tree's channel: a tree read
# from a stick still downloads packages from an https binhost, and a binhost
# or an image on this machine is copied.
doc 0.2.14 | sed 's|"channel":"https://example.invalid/latest"|"channel":"file:///mnt/bh"|' > "$R/var/lib/kdos/update.json.new"
mv "$R/var/lib/kdos/update.json.new" "$R/var/lib/kdos/update.json"
wait_for 5 grep -q '3 packages from the signed binhost' "$AS" ||
    { echo "  FAIL  the binhost-lane text did not come back"; fail=1; }
want_re "$AS" '3 packages from the signed binhost: aerc, curl and nftables; 4\.0K to download\.'
doc 0.2.14 | sed 's|"binhost":"https://example.invalid/binhost-0.2.14"|"binhost":"file:///mnt/bh/binhost"|' > "$R/var/lib/kdos/update.json.new"
mv "$R/var/lib/kdos/update.json.new" "$R/var/lib/kdos/update.json"
wait_for 5 grep -q '4\.0K to copy' "$AS" ||
    { echo "  FAIL  a file:// binhost's offer still says what it downloads"; fail=1; }
want_re "$AS" '3 packages from the signed binhost: aerc, curl and nftables; 4\.0K to copy\.'
doc 0.2.14 | sed 's/"lane":"binhost"/"lane":"image"/; s|"channel":|"image":"/mnt/stick/image","channel":|' > "$R/var/lib/kdos/update.json.new"
mv "$R/var/lib/kdos/update.json.new" "$R/var/lib/kdos/update.json"
wait_for 5 grep -q 'written whole; 4\.0K to copy' "$AS" ||
    { echo "  FAIL  an image on this machine is not offered as a copy"; fail=1; }
# Release notes in ports/RELEASE's Markdown: a heading is a paragraph of its
# text, a run of `- ` items one list, and no `#` or backtick reaches the file.
doc 0.2.14 | sed 's|"notes":"[^"]*"|"notes":"Intro `kdos update` line\\none.\\n\\n## What it needs\\n\\n- A 64-bit\\n  machine.\\n- 4 GB of `memory`.\\n\\nAfter <list>."|' > "$R/var/lib/kdos/update.json.new"
mv "$R/var/lib/kdos/update.json.new" "$R/var/lib/kdos/update.json"
wait_for 5 grep -q 'What it needs' "$AS" ||
    { echo "  FAIL  Markdown release notes did not reach the AppStream file"; fail=1; }
want_re "$AS" '<p>Intro kdos update line one\.</p>'
want_re "$AS" '<p>What it needs</p>'
want_re "$AS" '<li>A 64-bit machine\.</li>'
want_re "$AS" '<li>4 GB of memory\.</li>'
want_re "$AS" '<p>After &lt;list&gt;\.</p>'
[ "$(grep -c '<ul>' "$AS")" = 2 ] && [ "$(grep -c '</ul>' "$AS")" = 2 ] ||
    { echo "  FAIL  the notes' items are not one list in each description"; fail=1; }
! grep -q '##\|`' "$AS" ||
    { echo "  FAIL  a Markdown heading mark or backtick reached the AppStream file"; fail=1; }
python3 -I -c 'import sys, xml.etree.ElementTree as E; E.parse(sys.argv[1])' "$AS" ||
    { echo "  FAIL  the AppStream file with Markdown notes is not well-formed XML"; fail=1; }
put_doc 0.2.14
wait_for 5 grep -q '3 packages from the signed binhost' "$AS" ||
    { echo "  FAIL  the binhost-lane text did not come back"; fail=1; }
[ "$fail" = 0 ] || exit 1
echo "  the AppStream file: one operating-system component, the release, its signer, its lane"

# ── the API Discover was built against ─────────────────────────────────────
dbus-send --session --print-reply=literal --dest=org.freedesktop.sysupdate1 \
    /org/freedesktop/sysupdate1 org.freedesktop.DBus.Introspectable.Introspect \
    > "$F/manager.xml"
dbus-send --session --print-reply=literal --dest=org.freedesktop.sysupdate1 \
    /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.DBus.Introspectable.Introspect > "$F/target.xml"

# A slow acquire: its job is introspected while it exists, then cancelled.
put_doc 0.2.15
wait_for 5 grep -q 'version="0.2.15"' "$AS" ||
    { echo "  FAIL  a new update document did not reach the AppStream file"; exit 1; }
echo slow > "$F/acquire"
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target Acquire st "" 0 > "$F/slow.txt"
want "$F/slow.txt" 'sto "0.2.15" 3 "/org/freedesktop/sysupdate1/job/_3"' || exit 1
dbus-send --session --print-reply=literal --dest=org.freedesktop.sysupdate1 \
    /org/freedesktop/sysupdate1/job/_3 \
    org.freedesktop.DBus.Introspectable.Introspect > "$F/job.xml"
python3 -I "$HERE/apidiff.py" "$VENDORED" "$F/manager.xml" "$F/target.xml" \
    "$F/job.xml" > "$F/apidiff.txt" 2>&1 ||
    { echo "  FAIL  the served API differs from Discover 6.8.4's:"; sed 's/^/          /' "$F/apidiff.txt"; fail=1; }
# io.kdos.Slots1 against the System Versions page's contract, where that
# page is in the tree.
if [ -f "$SLOTS_XML" ]; then
    dbus-send --session --print-reply=literal --dest=io.kdos.Slots1 \
        /io/kdos/Slots1 org.freedesktop.DBus.Introspectable.Introspect \
        > "$F/slots.xml"
    python3 -I "$HERE/apidiff.py" "$SLOTS_XML" "$F/slots.xml" \
        > "$F/slotsdiff.txt" 2>&1 ||
        { echo "  FAIL  io.kdos.Slots1 differs from $SLOTS_XML:"; sed 's/^/          /' "$F/slotsdiff.txt"; fail=1; }
fi
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1 \
    org.freedesktop.sysupdate1.Manager ListJobs > "$F/jobs.txt"
want_re "$F/jobs.txt" '^a\(tsuo\) 1 3 "acquire" [0-9]+ "/org/freedesktop/sysupdate1/job/_3"$'
prop State > "$F/state.txt"
want_re "$F/state.txt" '"job" s "acquire"'
want_re "$F/state.txt" '"phase" s "acquiring"'
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target Acquire st "" 0 > "$F/busy.txt" 2>&1
want_re "$F/busy.txt" "already running"
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/job/_3 \
    org.freedesktop.sysupdate1.Job Cancel > /dev/null ||
    { echo "  FAIL  Cancel was refused"; fail=1; }
wait_for 10 sh -c '! busctl --address="$0" call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1 org.freedesktop.sysupdate1.Manager ListJobs | grep -q acquire' "$A" ||
    { echo "  FAIL  the cancelled job is still listed"; fail=1; }
prop State > "$F/error.txt"
want_re "$F/error.txt" '"error" s "cancelled"'
[ "$fail" = 0 ] || exit 1
echo "  the served APIs match Discover 6.8.2's XML and the Slots1 contract; one job at a time; Cancel stops it"

# ── Discover's cancel, and a job that fails ────────────────────────────────
timeout 60 "$CLIENT" cancel > "$F/cancel.txt" 2>&1
want_re "$F/cancel.txt" "^ACQUIRE 0.2.15 4 /org/freedesktop/sysupdate1/job/_4$"
want "$F/cancel.txt" "CANCEL ok"
want "$F/cancel.txt" "REMOVED 4 /org/freedesktop/sysupdate1/job/_4 -125"
echo fail > "$F/acquire"
timeout 60 "$CLIENT" discover > "$F/fail.txt" 2>&1
want "$F/fail.txt" "REMOVED 5 /org/freedesktop/sysupdate1/job/_5 1"
grep -q '^INSTALL' "$F/fail.txt" && { echo "  FAIL  Install followed a failed Acquire"; fail=1; }
prop State > "$F/error.txt"
want_re "$F/error.txt" '"error" s "the binhost package of zlib did not install"'
[ "$fail" = 0 ] || exit 1
echo "  a cancelled job ends -ECANCELED, a failed one with its status and the reason in Slots1"

# ── refusals reach Discover's banner as the call's error ───────────────────
echo refuse > "$F/acquire"
timeout 60 "$CLIENT" discover > "$F/refuse.txt" 2>&1
want "$F/refuse.txt" "ERROR io.kdos.Sysupdate.Error.Refused 2 packages need a source build (gimp, krita): \`kdos update apply --source\`"
grep -q '^REMOVED' "$F/refuse.txt" && { echo "  FAIL  a refused Acquire sent JobRemoved"; fail=1; }
echo ok > "$F/acquire"
echo "org.freedesktop.sysupdate1.update no" > "$F/pk.rules"
timeout 60 "$CLIENT" discover > "$F/denied.txt" 2>&1
want_re "$F/denied.txt" "^ERROR org.freedesktop.DBus.Error.AccessDenied "
echo "org.freedesktop.sysupdate1.update challenge" > "$F/pk.rules"
bc --allow-interactive-authorization=no call org.freedesktop.sysupdate1 \
    /org/freedesktop/sysupdate1/target/host org.freedesktop.sysupdate1.Target \
    Acquire st "" 0 > "$F/nointeract.txt" 2>&1
want_re "$F/nointeract.txt" "Interactive authentication required"
want_re "$F/pk.log" "^CHECK org.freedesktop.sysupdate1.update flags=0 "
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target Install st "9.9" 0 > "$F/badver.txt" 2>&1
want_re "$F/badver.txt" "nothing has been acquired|is not available"
: > "$F/pk.rules"
[ "$fail" = 0 ] || exit 1
echo "  a refusal, a denial and a challenge without interaction are each the call's error"

# ── Try and Bless ──────────────────────────────────────────────────────────
bc call io.kdos.Slots1 /io/kdos/Slots1 io.kdos.Slots1 Try s z > "$F/try.txt" 2>&1
want_re "$F/try.txt" "no slot named 'z'"
bc call io.kdos.Slots1 /io/kdos/Slots1 io.kdos.Slots1 Try s a > "$F/try.txt" 2>&1
want_re "$F/try.txt" "bootctl: slot a is already active"
want_re "$F/pk.log" "^CHECK io.kdos.slots.try flags=1 "
# CancelTry forgets the armed trial, and Try arms it again.
bc call io.kdos.Slots1 /io/kdos/Slots1 io.kdos.Slots1 CancelTry > /dev/null ||
    { echo "  FAIL  CancelTry was refused"; fail=1; }
grep -q '^try      = $' "$KDOS_BOOTSTATE" || { echo "  FAIL  CancelTry left the trial armed"; fail=1; }
[ -e "$KDOS_REBOOT_ENTRY" ] && { echo "  FAIL  CancelTry left the logout entry"; fail=1; }
bc call io.kdos.Slots1 /io/kdos/Slots1 io.kdos.Slots1 Try s b > /dev/null ||
    { echo "  FAIL  Try b was refused"; fail=1; }
grep -q '^try      = b$' "$KDOS_BOOTSTATE" || { echo "  FAIL  Try did not arm slot b"; fail=1; }
grep -q '^attempts = 1$' "$KDOS_BOOTSTATE" || { echo "  FAIL  Try gave more than one boot"; fail=1; }
# SetChannel rewrites the tree = line and nothing else.
mkdir -p "$R/etc/kdos"
printf '# kept\nbinhost = /srv/binhost\ntree = /old\n' > "$R/etc/kdos/update.conf"
bc call io.kdos.Slots1 /io/kdos/Slots1 io.kdos.Slots1 SetChannel s "https://example.invalid/kdos" > /dev/null ||
    { echo "  FAIL  SetChannel was refused"; fail=1; }
printf '# kept\nbinhost = /srv/binhost\ntree = https://example.invalid/kdos\n' | cmp -s - "$R/etc/kdos/update.conf" ||
    { echo "  FAIL  SetChannel wrote:"; cat "$R/etc/kdos/update.conf"; fail=1; }
prop Channel > "$F/channel.txt"
want "$F/channel.txt" 's "https://example.invalid/kdos"'
bc call io.kdos.Slots1 /io/kdos/Slots1 io.kdos.Slots1 SetChannel s "ftp://x y" > "$F/channel.txt" 2>&1
want_re "$F/channel.txt" "not an update channel"
# `kdos update` fetches with curl --proto =https,file: plain http is refused
# rather than saved.
bc call io.kdos.Slots1 /io/kdos/Slots1 io.kdos.Slots1 SetChannel s "http://example.invalid/kdos" > "$F/channel.txt" 2>&1
want_re "$F/channel.txt" "not an update channel"
grep -q '^tree = http:' "$R/etc/kdos/update.conf" &&
    { echo "  FAIL  SetChannel saved an http channel"; fail=1; }
want_re "$F/pk.log" "^CHECK io.kdos.slots.channel flags=1 "
bc call io.kdos.Slots1 /io/kdos/Slots1 io.kdos.Slots1 SetChannel s "" > /dev/null
printf '# kept\nbinhost = /srv/binhost\n' | cmp -s - "$R/etc/kdos/update.conf" ||
    { echo "  FAIL  SetChannel \"\" did not remove the line"; fail=1; }
# The first mark alone, on a machine that starts a display manager, confirms
# nothing.
: > "$R/run/kdos/bless/userspace"
sleep 2
[ -e "$R/run/kdos/bless/confirmed" ] && { echo "  FAIL  one mark confirmed the boot"; fail=1; }
echo "io.kdos.slots.bless no" > "$F/pk.rules"
bc call io.kdos.Slots1 /io/kdos/Slots1 io.kdos.Slots1 Bless > "$F/bless.txt" 2>&1
want_re "$F/bless.txt" "Access denied"
[ -e "$R/run/kdos/bless/graphical" ] && { echo "  FAIL  a refused Bless wrote the mark"; fail=1; }
: > "$F/pk.rules"
bc call io.kdos.Slots1 /io/kdos/Slots1 io.kdos.Slots1 Bless > /dev/null ||
    { echo "  FAIL  Bless was refused"; fail=1; }
want_re "$F/pk.log" "^CHECK io.kdos.slots.bless flags=0 "
wait_for 5 test -e "$R/run/kdos/bless/confirmed" ||
    { echo "  FAIL  both marks did not confirm the boot"; cat "$F/daemon.log"; fail=1; }
prop State > "$F/blessed.txt"
want_re "$F/blessed.txt" '"blessUserspace" b true "blessGraphical" b true'
want_re "$F/blessed.txt" '"blessed" b true'
# This boot armed slot b, so its mark-good leaves the trial alone.
grep -q '^try      = b$' "$KDOS_BOOTSTATE" ||
    { echo "  FAIL  the bless of the boot that armed the trial cancelled it"; fail=1; }
stop_daemon
[ "$fail" = 0 ] || exit 1
echo "  Try and CancelTry through kdos-bootctl, SetChannel keeps the rest of update.conf; Bless writes the second mark"

# ── a machine nobody logs in to: the greeter earns the mark ────────────────
# Only processes of SDDM's account count: first a pair with the greeter's
# names run by an ordinary account, which must earn nothing.
rm -f "$R/run/kdos/bless/"*
printf 'root:x:0:0::/root:/bin/sh\nsddm:x:982:982:SDDM Greeter Account:/var/lib/sddm:/sbin/nologin\nkdos:x:1000:1000::/home/kdos:/bin/bash\n' > "$R/etc/passwd"
mkdir -p "$F/proc/700" "$F/proc/701" "$F/proc/702"
printf 'sddm-greeter-qt6\0' > "$F/proc/700/cmdline"
printf 'Name:\tsddm-greeter-qt\nUid:\t1000\t1000\t1000\t1000\n' > "$F/proc/700/status"
printf '/usr/bin/kwin_wayland\0' > "$F/proc/701/cmdline"
printf 'Name:\tkwin_wayland\nUid:\t1000\t1000\t1000\t1000\n' > "$F/proc/701/status"
rm -f "$F/proc/702/cmdline" "$F/proc/702/status"
: > "$R/run/kdos/bless/userspace"
start_daemon
sleep 4
[ -e "$R/run/kdos/bless/graphical" ] &&
    { echo "  FAIL  a greeter run by an ordinary account earned the mark"; fail=1; }
stop_daemon
rm -f "$R/run/kdos/bless/"*
printf 'sddm-greeter-qt6\0--socket\0/tmp/sddm\0' > "$F/proc/700/cmdline"
printf 'Name:\tsddm-greeter-qt\nUid:\t982\t982\t982\t982\n' > "$F/proc/700/status"
printf '/usr/bin/kwin_wayland\0--no-lockscreen\0' > "$F/proc/701/cmdline"
printf 'Name:\tkwin_wayland\nUid:\t982\t982\t982\t982\n' > "$F/proc/701/status"
printf '/usr/bin/kwin_wayland\0' > "$F/proc/702/cmdline"
printf 'Name:\tkwin_wayland\nUid:\t1000\t1000\t1000\t1000\n' > "$F/proc/702/status"
: > "$R/run/kdos/bless/userspace"
start_daemon
wait_for 8 test -e "$R/run/kdos/bless/graphical" ||
    { echo "  FAIL  the greeter did not earn the graphical mark"; cat "$F/daemon.log"; fail=1; }
wait_for 5 test -e "$R/run/kdos/bless/confirmed" ||
    { echo "  FAIL  the greeter's mark did not confirm the boot"; fail=1; }
stop_daemon
# The wall clock steps back 5.5 hours once the greeter is up, as chrony steps
# a machine whose hardware clock keeps local time east of UTC: the minute is
# timed on the boot clock and still ends.
rm -f "$R/run/kdos/bless/"*
echo 0 > "$F/clockstep"
DAEMON_ENV=(LD_PRELOAD="$CLOCKSTEP" SU_CLOCKSTEP="$F/clockstep"
            ASAN_OPTIONS="${ASAN_OPTIONS:+$ASAN_OPTIONS:}verify_asan_link_order=0")
: > "$R/run/kdos/bless/userspace"
start_daemon
sleep 1.5
echo 19800 > "$F/clockstep"
wait_for 8 test -e "$R/run/kdos/bless/graphical" ||
    { echo "  FAIL  a clock stepped back held the greeter's mark off"; cat "$F/daemon.log"; fail=1; }
wait_for 5 test -e "$R/run/kdos/bless/confirmed" ||
    { echo "  FAIL  a clock stepped back held the confirmation off"; fail=1; }
stop_daemon
DAEMON_ENV=()
# Autologin configured: the session confirms, the greeter does not.
rm -f "$R/run/kdos/bless/"*
printf '[Autologin]\nUser=kdos\nSession=plasma\n' > "$R/etc/sddm.conf.d/kde_settings.conf"
: > "$R/run/kdos/bless/userspace"
start_daemon
sleep 4
[ -e "$R/run/kdos/bless/graphical" ] &&
    { echo "  FAIL  the greeter confirmed a machine that logs in by itself"; fail=1; }
stop_daemon
rm -f "$R/etc/sddm.conf.d/kde_settings.conf"
# A user session existed this boot: the greeter no longer counts.
rm -f "$R/run/kdos/bless/"*
mkdir -p "$R/run/systemd/sessions"
printf 'UID=1000\nUSER=kdos\nCLASS=user\nTYPE=wayland\n' > "$R/run/systemd/sessions/2"
: > "$R/run/kdos/bless/userspace"
start_daemon
sleep 4
[ -e "$R/run/kdos/bless/graphical" ] &&
    { echo "  FAIL  the greeter confirmed a boot whose session had come and gone"; fail=1; }
stop_daemon
# A console login, on a text or serial terminal, is not that session: the
# greeter still confirms the boot. elogind keeps a FIFO, <id>.ref, beside each
# session file; the scan passes it by, and a daemon that waited on it for a
# writer would answer nothing on the bus again.
rm -f "$R/run/kdos/bless/"* "$R/run/systemd/sessions/2"
printf 'UID=0\nUSER=root\nCLASS=user\nTYPE=tty\nTTY=ttyS0\n' > "$R/run/systemd/sessions/3"
mkfifo "$R/run/systemd/sessions/3.ref"
: > "$R/run/kdos/bless/userspace"
start_daemon
wait_for 8 test -e "$R/run/kdos/bless/graphical" ||
    { echo "  FAIL  a console login stopped the greeter confirming the boot"; cat "$F/daemon.log"; fail=1; }
stop_daemon
rm -rf "$R/run/systemd/sessions"
[ "$fail" = 0 ] || exit 1
echo "  the greeter earns the mark after its minute, a clock stepped back included, unless the machine logs in or a graphical session existed"

# ── a document another state of this root wrote ────────────────────────────
# The first boot of a slot reads the document the slot's system wrote before
# it was filled: it offers nothing, and a check of this root, with no
# network, rewrites it. A CheckNew while that check runs waits for it.
INST=0.2.12 put_doc 0.2.16
doc 0.2.16 > "$F/next.json"
echo 3 > "$F/checkdelay"
: > "$F/calls"
start_daemon
prop State > "$F/stale.txt"
want_re "$F/stale.txt" '"offer" s ""'
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target CheckNew > "$F/stale.txt"
want "$F/stale.txt" 's "0.2.16"'
want "$F/calls" "update check --out $R/var/lib/kdos/update.json"
grep -q -- '--fetch' "$F/calls" && { echo "  FAIL  the check of a stale document asked the network"; fail=1; }
stop_daemon
rm -f "$F/next.json" "$F/checkdelay"
[ "$fail" = 0 ] || exit 1
echo "  a document another state of this root wrote offers nothing until a local check rewrites it"

# ── "Check for updates": the network at most once an hour ──────────────────
# A CheckNew more than --refresh-after seconds after the last fetch fetches
# the signed tree and index first, and answers from what arrived; the next
# CheckNew inside the hour is answered from the document.
{ grep -v '^fetch ' "$R/var/lib/kdos/update.state"
  printf 'fetch ok 1000 tree current\n'; } > "$F/state.new"
mv "$F/state.new" "$R/var/lib/kdos/update.state"
doc 0.2.17 > "$F/next.json"
: > "$F/calls"
start_daemon --refresh-after 3600
for _n in 1 2; do
    bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
        org.freedesktop.sysupdate1.Target CheckNew > "$F/fetch.txt"
    want "$F/fetch.txt" 's "0.2.17"'
done
want "$F/calls" "update check --fetch --out $R/var/lib/kdos/update.json"
[ "$(grep -c -- '--fetch' "$F/calls")" = 1 ] ||
    { echo "  FAIL  two CheckNew calls inside the hour fetched twice"; cat "$F/calls"; fail=1; }
stop_daemon
rm -f "$F/next.json"
[ "$fail" = 0 ] || exit 1
echo "  CheckNew fetches the signed tree and index once an hour at most, and answers from them"

# A fetch inside the hour that found no network is no fetch: the Refresh
# pressed once the machine is online asks the network again.
{ grep -v '^fetch ' "$R/var/lib/kdos/update.state"
  printf 'fetch no-network %s the network is not reachable\n' "$(date +%s)"; } > "$F/state.new"
mv "$F/state.new" "$R/var/lib/kdos/update.state"
doc 0.2.17 > "$F/next.json"
: > "$F/calls"
start_daemon --refresh-after 3600
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target CheckNew > "$F/fetch.txt"
want "$F/fetch.txt" 's "0.2.17"'
want "$F/calls" "update check --fetch --out $R/var/lib/kdos/update.json"
grep -q '^fetch ok ' "$R/var/lib/kdos/update.state" ||
    { echo "  FAIL  a CheckNew after a no-network fetch inside the hour did not fetch"; fail=1; }
stop_daemon
# A fetch recorded ahead of the wall clock, before a step back, is not one
# inside the hour.
{ grep -v '^fetch ' "$R/var/lib/kdos/update.state"
  printf 'fetch ok %s tree current\n' "$(( $(date +%s) + 19800 ))"; } > "$F/state.new"
mv "$F/state.new" "$R/var/lib/kdos/update.state"
: > "$F/calls"
start_daemon --refresh-after 3600
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target CheckNew > "$F/fetch.txt"
want "$F/fetch.txt" 's "0.2.17"'
grep -q -- '--fetch' "$F/calls" ||
    { echo "  FAIL  a fetch recorded ahead of the clock held CheckNew off"; fail=1; }
stop_daemon
# A fetch the server answered with a refusal (a published tree older than
# this machine's) holds the next CheckNew for the hour like an ok one.
{ grep -v '^fetch ' "$R/var/lib/kdos/update.state"
  printf 'fetch fetch-failed %s the published tree is older than this machine%ss\n' "$(date +%s)" "'"; } > "$F/state.new"
mv "$F/state.new" "$R/var/lib/kdos/update.state"
: > "$F/calls"
start_daemon --refresh-after 3600
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target CheckNew > "$F/fetch.txt"
grep -q -- '--fetch' "$F/calls" &&
    { echo "  FAIL  a CheckNew inside the hour after a fetch-failed asked the network"; cat "$F/calls"; fail=1; }
stop_daemon
rm -f "$F/next.json"
[ "$fail" = 0 ] || exit 1
echo "  a fetch that found no network or lies ahead of the clock does not hold the next CheckNew for the hour; a refused one does"

# A stick mounted or taken out inside the hour has the binhost index fetched
# again, once per change and with no tree; a mount elsewhere has not.
{ grep -v '^fetch ' "$R/var/lib/kdos/update.state"
  printf 'fetch ok %s tree current\n' "$(date +%s)"; } > "$F/state.new"
mv "$F/state.new" "$R/var/lib/kdos/update.state"
mkdir -p "$F/proc/self"
printf '/dev/vda2 / ext4 rw 0 0\n/dev/vdb1 /home ext4 rw 0 0\n' > "$F/proc/self/mounts"
: > "$F/calls"
start_daemon --refresh-after 3600
sticks() {   # <binhost fetches so far> <what>: two CheckNew calls
    for _n in 1 2; do
        bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
            org.freedesktop.sysupdate1.Target CheckNew > "$F/fetch.txt"
        want "$F/fetch.txt" 's "0.2.17"'
    done
    [ "$(grep -c -- '--binhost-only' "$F/calls")" = "$1" ] && ! grep -q 'check --fetch' "$F/calls" ||
        { echo "  FAIL  $2: not $1 binhost fetches"; cat "$F/calls"; fail=1; }
}
sticks 0 "no stick"
printf '/dev/sdb1 /run/media/kdos/MY\\040STICK vfat rw 0 0\n' >> "$F/proc/self/mounts"
sticks 1 "a stick mounted"
sed -i '/MY.040STICK/d' "$F/proc/self/mounts"
sticks 2 "the stick taken out"
stop_daemon
rm -rf "${F:?}/proc/self"
[ "$fail" = 0 ] || exit 1
echo "  a stick mounted or taken out inside the hour has the binhost index fetched once"

# ── a trial boot: the slot an update would fill is the way back ────────────
# Slot b is armed; booting it makes this boot its trial. Nothing is offered
# and Acquire is refused before `kdos update` runs, until the trial ends.
rm -f "$R/run/kdos/bless/"* "$F/proc/"*/cmdline
printf 'kdos_slot=b root=UUID=BBBB-2222 rw\n' > "$F/cmdline"
doc 0.2.17 > "$R/var/lib/kdos/update.json.new"
mv "$R/var/lib/kdos/update.json.new" "$R/var/lib/kdos/update.json"
: > "$F/calls"
start_daemon
prop State > "$F/trial.txt"
want_re "$F/trial.txt" '"onTrial" b true'
want_re "$F/trial.txt" '"offer" s ""'
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target CheckNew > "$F/trial.txt"
want "$F/trial.txt" 's ""'
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target Acquire st "" 0 > "$F/trial.txt" 2>&1
want_re "$F/trial.txt" "trial of slot B"
grep -q '^update apply' "$F/calls" && { echo "  FAIL  an Acquire on a trial boot ran kdos update"; fail=1; }
stop_daemon
printf 'kdos_slot=a root=UUID=AAAA-1111 rw\n' > "$F/cmdline"
[ "$fail" = 0 ] || exit 1
echo "  a trial boot is offered nothing and refuses Acquire"

# ── a machine with no display manager, and one with no second slot ─────────
rm -f "$R/run/kdos/bless/"*
printf '1:2345:respawn:/sbin/agetty tty1 38400 linux\n' > "$R/etc/inittab"
mv "$KDOS_BOOTSTATE" "$F/bootstate.saved"
: > "$R/run/kdos/bless/userspace"
# With no second slot, CheckNew fetches the binhost index alone, once an
# hour at most, and offers nothing; a binhost fetch that found no network
# counts as none.
{ grep -v '^binhost ' "$R/var/lib/kdos/update.state"
  printf 'binhost no-network %s the network is not reachable\n' "$(date +%s)"; } > "$F/state.new"
mv "$F/state.new" "$R/var/lib/kdos/update.state"
: > "$F/calls"
start_daemon --refresh-after 3600
wait_for 5 test -e "$R/run/kdos/bless/confirmed" ||
    { echo "  FAIL  a console machine waited for a graphical mark"; fail=1; }
for _n in 1 2; do
    bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
        org.freedesktop.sysupdate1.Target CheckNew > "$F/noslots.txt"
    want "$F/noslots.txt" 's ""'
done
want "$F/calls" "update fetch --binhost-only"
[ "$(grep -c -- '--binhost-only' "$F/calls")" = 1 ] ||
    { echo "  FAIL  two CheckNew calls inside the hour fetched the binhost index twice"; cat "$F/calls"; fail=1; }
grep -q -- 'check --fetch' "$F/calls" &&
    { echo "  FAIL  a machine with no second slot fetched a newer tree"; fail=1; }
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target GetVersion > "$F/noslots.txt"
want "$F/noslots.txt" 's "0.2.13"'
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target Acquire st "" 0 > "$F/noslots.txt" 2>&1
want_re "$F/noslots.txt" "no second root slot"
prop Live > "$F/noslots.txt"
want "$F/noslots.txt" "b false"
stop_daemon
[ "$fail" = 0 ] || exit 1
echo "  a console machine is confirmed by rcS's mark; a single-root machine fetches the binhost index and is offered nothing"

# ── the live medium ────────────────────────────────────────────────────────
# No boot state and `/` an overlay, as kdos-bootctl reads /proc/mounts: Live
# is true, CheckNew fetches the release's binhost index and offers nothing,
# Acquire says to install KDOS rather than to update in place, and the
# AppStream file names the live session.
printf 'overlay / overlay rw,lowerdir=/mnt/system,upperdir=/mnt/overlay/upper 0 0\n' > "$F/mounts"
{ grep -v '^binhost ' "$R/var/lib/kdos/update.state"
  printf 'binhost ok 1000 binhost index of the release\n'; } > "$F/state.new"
mv "$F/state.new" "$R/var/lib/kdos/update.state"
: > "$F/calls"
start_daemon --refresh-after 3600
prop Live > "$F/live.txt"
want "$F/live.txt" "b true"
prop Configured > "$F/live.txt"
want "$F/live.txt" "b false"
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target CheckNew > "$F/live.txt"
want "$F/live.txt" 's ""'
want "$F/calls" "update fetch --binhost-only"
grep -q '^binhost ok [0-9]* ' "$R/var/lib/kdos/update.state" &&
    ! grep -q '^binhost ok 1000 ' "$R/var/lib/kdos/update.state" ||
    { echo "  FAIL  the live medium's CheckNew did not refetch the binhost index"; fail=1; }
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target Acquire st "" 0 > "$F/live.txt" 2>&1
want_re "$F/live.txt" "this is the live medium.*install KDOS to update it"
# An Acquire while the binhost fetch runs gets the same answer, not "try
# again": no retry can install anything here.
{ grep -v '^binhost ' "$R/var/lib/kdos/update.state"
  printf 'binhost no-network %s the network is not reachable\n' "$(date +%s)"; } > "$F/state.new"
mv "$F/state.new" "$R/var/lib/kdos/update.state"
echo 3 > "$F/checkdelay"
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target CheckNew > "$F/livecheck.txt" &
_ck=$!
wait_for 5 sh -c "[ \$(grep -c -- --binhost-only '$F/calls') = 2 ]" ||
    { echo "  FAIL  a failed binhost fetch on the live medium was not retried"; fail=1; }
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target Acquire st "" 0 > "$F/live.txt" 2>&1
want_re "$F/live.txt" "this is the live medium.*install KDOS to update it"
wait "$_ck"
rm -f "$F/checkdelay"
want "$F/livecheck.txt" 's ""'
want_re "$R/run/kdos/sysupdate/io.kdos.system.metainfo.xml" \
    '<summary>The KDOS live session, which system updates do not reach</summary>'
grep -q '<release ' "$R/run/kdos/sysupdate/io.kdos.system.metainfo.xml" &&
    { echo "  FAIL  the live medium's AppStream file offers a release"; fail=1; }
# A caller polkit does not allow to check, as one outside the active session
# gets a challenge nobody can answer, is answered from the document with no
# error and no fetch, although a fetch is due.
{ grep -v '^binhost ' "$R/var/lib/kdos/update.state"
  printf 'binhost ok 1000 binhost index of the release\n'; } > "$F/state.new"
mv "$F/state.new" "$R/var/lib/kdos/update.state"
echo "org.freedesktop.sysupdate1.check challenge" > "$F/pk.rules"
: > "$F/calls"
bc --allow-interactive-authorization=no call org.freedesktop.sysupdate1 \
    /org/freedesktop/sysupdate1/target/host org.freedesktop.sysupdate1.Target \
    CheckNew > "$F/livechallenge.txt" 2>&1
want "$F/livechallenge.txt" 's ""'
grep -q -- --binhost-only "$F/calls" &&
    { echo "  FAIL  a CheckNew polkit did not allow fetched the binhost index"; fail=1; }
# ... and waits for a check already running, so its answer is never the
# document that check is replacing.
: > "$F/pk.rules"
echo 3 > "$F/checkdelay"
bc call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target CheckNew > "$F/livecheck.txt" &
_ck=$!
wait_for 5 grep -q -- --binhost-only "$F/calls" ||
    { echo "  FAIL  the allowed CheckNew started no binhost fetch"; fail=1; }
echo "org.freedesktop.sysupdate1.check challenge" > "$F/pk.rules"
_t0=$(date +%s)
bc --allow-interactive-authorization=no call org.freedesktop.sysupdate1 \
    /org/freedesktop/sysupdate1/target/host org.freedesktop.sysupdate1.Target \
    CheckNew > "$F/livechallenge.txt" 2>&1
_t1=$(date +%s)
want "$F/livechallenge.txt" 's ""'
[ $((_t1 - _t0)) -ge 2 ] ||
    { echo "  FAIL  a CheckNew polkit did not allow was answered while a check ran"; fail=1; }
wait "$_ck"
rm -f "$F/checkdelay"
: > "$F/pk.rules"
stop_daemon
printf '/dev/vda2 / ext4 rw 0 0\n' > "$F/mounts"
mv "$F/bootstate.saved" "$KDOS_BOOTSTATE"
[ "$fail" = 0 ] || exit 1
echo "  the live medium fetches the binhost index, is named as such, offered nothing and told to install KDOS"

# ── a trial set aside at the boot menu, and a root picked for one boot ─────
# kdos-bootctl's own `abandoned` and `visiting` reach ListSlots as the slot's
# state: neither is a failure, and the KCM and kdos-notice say so.
kdos-bootctl cancel >/dev/null
kdos-bootctl try b 1 >/dev/null || { echo "  FAIL  kdos-bootctl try b was refused"; exit 1; }
kdos-bootctl select a >/dev/null 2>&1 || { echo "  FAIL  kdos-bootctl select a was refused"; exit 1; }
start_daemon
bc call io.kdos.Slots1 /io/kdos/Slots1 io.kdos.Slots1 ListSlots > "$F/abandoned.txt"
want_re "$F/abandoned.txt" '"id" s "b" .* "trial" b false "failed" b false "abandoned" b true "incomplete" b false .* "state" s "abandoned"'
stop_daemon
printf 'kdos_slot=b root=UUID=BBBB-2222 rw\n' > "$F/cmdline"
start_daemon
bc call io.kdos.Slots1 /io/kdos/Slots1 io.kdos.Slots1 ListSlots > "$F/visiting.txt"
want_re "$F/visiting.txt" '"id" s "b" .* "running" b true "confirmed" b false "trial" b false .* "state" s "visiting"'
stop_daemon
printf 'kdos_slot=a root=UUID=AAAA-1111 rw\n' > "$F/cmdline"
[ "$fail" = 0 ] || exit 1
echo "  a trial set aside at the boot menu is abandoned, not failed; a root picked for one boot is visiting"

# ── a slot an update stopped writing ───────────────────────────────────────
# `kdos-bootctl unfill b`, as `kdos update` marks the slot before its first
# byte: Slots1 reports it incomplete, not bootable, until a deploy clears it.
kdos-bootctl cancel >/dev/null
kdos-bootctl unfill b >/dev/null || { echo "  FAIL  kdos-bootctl unfill b was refused"; exit 1; }
start_daemon
bc call io.kdos.Slots1 /io/kdos/Slots1 io.kdos.Slots1 ListSlots > "$F/unfilled.txt"
want_re "$F/unfilled.txt" '"id" s "b" .* "incomplete" b true "bootable" b false "reason" s "An update stopped while writing this slot\. The next update writes it again; to write it at once, run kdos update apply --mount as root\." "state" s "incomplete"'
want_re "$F/unfilled.txt" '"id" s "a" .* "incomplete" b false .* "id" s "b"'
stop_daemon
[ "$fail" = 0 ] || exit 1
echo "  an unfilled slot is incomplete and not bootable"

# ── a kdos-bootctl that never returns ──────────────────────────────────────
# A waited-for run is killed at --sync-limit and reported: the bus answers
# again, the boot stays unconfirmed, and a method whose run was killed is
# refused in words that say so. The stand-in hangs in the subcommand named
# in $F/hang and is the real one otherwise.
kdos-bootctl cancel >/dev/null
mkdir -p "$F/hangbin"
cat > "$F/hangbin/kdos-bootctl" <<HANG
#!/bin/sh
[ "\$1" = "\$(cat "$F/hang" 2>/dev/null)" ] && exec sleep 600
exec "$BIN/kdos-bootctl" "\$@"
HANG
chmod +x "$F/hangbin/kdos-bootctl"
printf '1:2345:respawn:/sbin/agetty tty1 38400 linux\n' > "$R/etc/inittab"
rm -f "$R/run/kdos/bless/"*
: > "$R/run/kdos/bless/userspace"
echo mark-good > "$F/hang"
: > "$F/daemon.log"
DAEMON_ENV=(PATH="$F/hangbin:$PATH")
start_daemon --sync-limit 2
_t0=$(date +%s)
bc --timeout=15 call org.freedesktop.sysupdate1 /org/freedesktop/sysupdate1/target/host \
    org.freedesktop.sysupdate1.Target GetVersion > "$F/hang.txt" 2>&1
want_re "$F/hang.txt" '^s "0\.2\.13'
[ $(( $(date +%s) - _t0 )) -le 6 ] ||
    { echo "  FAIL  the bus answered $(( $(date +%s) - _t0 )) s after a hung mark-good started"; fail=1; }
want_re "$F/daemon.log" 'kdos-bootctl mark-good did not finish within 2 seconds: killed'
test ! -e "$R/run/kdos/bless/confirmed" ||
    { echo "  FAIL  a mark-good killed at the limit confirmed the boot"; fail=1; }
! grep -qs "^PPid:[[:space:]]*$DPID\$" /proc/[0-9]*/status ||
    { echo "  FAIL  the killed mark-good is still running"; fail=1; }
echo status > "$F/hang"
bc --timeout=15 call io.kdos.Slots1 /io/kdos/Slots1 io.kdos.Slots1 ListSlots > "$F/hang.txt" 2>&1
want "$F/hang.txt" 'aa{sv} 0'
want_re "$F/daemon.log" 'kdos-bootctl status did not finish within 2 seconds: killed'
echo try > "$F/hang"
bc --timeout=15 call io.kdos.Slots1 /io/kdos/Slots1 io.kdos.Slots1 Try s b > "$F/hang.txt" 2>&1
want_re "$F/hang.txt" 'kdos-bootctl try did not finish within 2 seconds'
stop_daemon
DAEMON_ENV=()
rm -f "$F/hang"
kdos-bootctl cancel >/dev/null
[ "$fail" = 0 ] || exit 1
echo "  a kdos-bootctl that never returns is killed at the limit, and the bus answers"
exit 0
