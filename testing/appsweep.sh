#!/bin/bash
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
# Sweep the application catalogue on a booted KDOS: install each app pack off
# the medium, launch it through its own shim, wait for the compositor to report
# a window, photograph it, and tear the box down again.
#
# RUNS INSIDE THE GUEST, as root, with a desktop session already up.
#
#   appsweep.sh <outdev> <runtime|all|id:ID…> [max]       the pack lane
#   appsweep.sh <outdev> store[:<runtime>|:id:ID…] [max]  the store lane
#   appsweep.sh --dry-run - store[:…] [max]              what it would do
#
# The store lane is described where it starts, below the helpers; what
# follows here is the pack lane's.
#
# WHAT IT ASSERTS IS THE FIVE THINGS THAT BREAK IN THIS LANE, and nothing
# past them: the pack mounts, the box starts, a launcher exists, a WINDOW MAPS
# with the compositor naming both its app_id and its box, and the shot is not
# blank. Whether the application is CORRECT is not a thing a screenshot knows,
# and a sweep that claimed it would be 180 green ticks worth less than they
# look.
#
# THREE STATES, NEVER TWO. `skip` with a reason is a result — an app that wants
# a GPU, a camera or a network on a rig that has none is not a failure of the
# pack lane, and recording it as one would make the number meaningless in the
# direction that flatters us.
#
# RESUMABLE. Every app appends its row to the TSV before the next one starts,
# so a batch that dies halfway has recorded everything up to that point and a
# re-run skips what is already there. /var/tmp is on the installed root, not on
# tmpfs, or that promise would end at the next boot.

set -u

DRY=0
[ "${1:-}" = --dry-run ] && { DRY=1; shift; }
DEV="${1:?usage: appsweep.sh [--dry-run] <outdev> <runtime|all|store[:…]> [max]}"
WANT="${2:-all}"
MAX="${3:-0}"

OUT=/var/tmp/sweep
TSV="$OUT/results.tsv"
MEDIUM=/mnt/iso/packs
U=kdos
RTDIR=/run/user/1000
# A launch that never maps a window must cost this, not the run.
LAUNCH_TIMEOUT=${LAUNCH_TIMEOUT:-45}
SETTLE=6

# A launch from the menu inherits the session's DISPLAY and XAUTHORITY, and a
# login shell has neither: an X11 program such as surf is then refused by
# Xwayland ("Authorization required") and maps no window. Both are read from
# the running plasmashell, so a launch here is the one Kickoff makes.
session_x11() {
    local p
    p=$(pgrep -u "$U" -x plasmashell 2>/dev/null | head -1)
    [ -n "$p" ] || return 0
    { tr '\0' '\n' < "/proc/$p/environ"; } 2>/dev/null \
        | grep -E '^(DISPLAY|XAUTHORITY)=[A-Za-z0-9_.:/-]+$' | paste -sd' ' -
}

asuser() { su - "$U" -c "XDG_RUNTIME_DIR=$RTDIR WAYLAND_DISPLAY=wayland-1 $(session_x11) $1" 2>&1; }

# THE WINDOW OF A LAUNCH, as "<row id> TAB <app id>", read from `kdos hey
# list --json`. The table form cannot be split into columns: an X11 window's
# app id is its WM_CLASS, which may hold a space (Tor Browser's is "Tor
# Browser"), and every column after it then moves. The rules in turn: the
# window whose box is <box>; else an X11 window, which has no box, whose app
# id is <name> in any case; else, for a terminal program, the window whose
# app id is <terminal>.
find_window() {  # <box> <name> <terminal app id or empty>
    asuser "kdos hey list --json" | python3 -c '
import json, sys
box, name, term = sys.argv[1:4]
try:
    wins = json.load(sys.stdin)
except ValueError:
    sys.exit()
rules = (lambda w: w["box"] == box,
         lambda w: w["box"] is None and w["app_id"].lower() == name.lower(),
         lambda w: term != "" and w["app_id"] == term)
for rule in rules:
    for w in wins:
        if rule(w):
            print("%d\t%s" % (w["id"], w["app_id"] or "-"))
            sys.exit()' "$1" "$2" "$3"
}

note() { printf '%s\n' "$*" >&2; }

purge() {
    # KILL THE APPLICATION, NOT JUST THE CONTAINER. A box shares the host's
    # PID namespace (`processes = shared` is the default), so `podman rm -f`
    # ends pid 1 of the box and leaves the application it exec'd running as
    # an orphan — measured on the contact sheet, where LibreOffice's start
    # centre sat under five later applications' frames, and as `Killed` on
    # a Java app once forty of them had piled up in a 4 GB machine. The
    # box's processes are box_pids': every one in its mount namespace.
    for p in $(box_pids "$1"); do
        kill -KILL "$p" 2>/dev/null
    done
    asuser "kdos-box remove $1 --force" >/dev/null 2>&1
    asuser "podman rm -f $1" >/dev/null 2>&1
    asuser "kdos app remove $1" >/dev/null 2>&1
    rm -rf "/home/$U/.local/share/kdos/boxes/$1" \
           "/home/$U/.config/kdos/boxes/$1.conf" "/tmp/$1.log"
}

# ── the store lane ─────────────────────────────────────────────────────────
#
# `store` sweeps the catalogue as a person meets it: every app id `kdos-appbox
# catalogue` lists, built on this machine by `kdos app install` (the network,
# no medium), started by `kdos app launch`, waited for in KWin's window list,
# photographed and probed. `store:<runtime>` takes the rows whose parent is
# that runtime, `store:id:<id> …` exactly those. Beside the window and the
# shot it records, in store.tsv:
#
#   luma, theme  the active window's mean luminance and the colour scheme's
#                window background's. A window on the other side of the
#                middle from the scheme is `fail` with `look:`: a Qt program
#                in Qt's built-in light palette under a dark scheme is that,
#                and so is an application that paints a fixed scheme of its
#                own, which the person reading the shot tells apart;
#   gpu          what the box's processes (box_pids) map of Mesa (DRI and
#                gallium drivers, libLLVM, a Vulkan ICD, a VA-API driver), after
#                `render:` when one holds a render node open, `none:` when
#                none does;
#   pw           for a row in AudioVideo or on rt-media, whether PipeWire has
#                a node whose process is one of the box's. `none` is read
#                against what the application does at start: many open no
#                stream until asked;
#   portal, tray, notify   asked from inside the box, over its filtered bus:
#                the file chooser's OpenFile, `dialog` when a window of the
#                KDE portal maps (it is closed again) and `call` when the
#                request was taken but no window came; the tray as
#                probe_tray says; a Notify that answers an id.
#
# Those columns are results, not states: install, launcher, window, shot and
# look alone decide `ok`, `skip` or `fail`. The shots are store/<id>.png, and
# the tar written at the end is the pack lane's, with both tables.
#
# --dry-run reads the catalogue with $KDOS_APPBOX (default `kdos-appbox`; on
# a host, with KDOS_CATALOGUE naming the tree's file), prints each id the
# batch takes and the checks it would get, and touches nothing: no root, no
# session and no network.
STORE_TSV="$OUT/store.tsv"
# A build pulls a runtime chain the first time: an hour before giving up.
INSTALL_TIMEOUT=${INSTALL_TIMEOUT:-3600}
PROBE_TIMEOUT=20

store_batch() {  # prints <id> TAB <audio 0|1> for each row the batch takes
    local want=${WANT#store}
    want=${want#:}
    if [ "$DRY" = 1 ]; then
        "${KDOS_APPBOX:-kdos-appbox}" catalogue
    else
        asuser "kdos-appbox catalogue"
    fi | awk -F'\t' -v want="$want" '
        $1 !~ /^app\./ { next }
        want ~ /^id:/ {
            n = split(substr(want, 4), ids, " "); hit = 0
            for (i = 1; i <= n; i++) if (ids[i] == $1) hit = 1
            if (!hit) next
        }
        want != "" && want !~ /^id:/ && $5 != want { next }
        { print $1 "\t" (($3 == "AudioVideo" || $5 == "rt-media") ? 1 : 0) }'
}

# THE BOX'S PROCESSES ARE THOSE IN ITS MOUNT NAMESPACE, found through the
# processes whose environment carries KDOS_BOX=<box>. The variable alone does
# not find them all: a Chromium or Electron program writes its process title
# over its environment, so its main, GPU and renderer processes read without
# KDOS_BOX, and the GPU process is the one that maps Mesa. Every process a
# box starts runs in the container's mount namespace, and a Chromium sandbox
# adds user, PID and network namespaces, not a mount namespace.
box_pids() {
    local p m ns mine
    ns=$(for p in /proc/[0-9]*; do
             # the redirect is the shell's, so a process that exited between
             # the glob and the open prints "No such process" from the SHELL
             # and a `2>/dev/null` on tr does not catch it — the block's does
             { tr '\0' '\n' < "$p/environ" | grep -qx "KDOS_BOX=$1"; } 2>/dev/null \
                 && readlink "$p/ns/mnt" 2>/dev/null
         done | sort -u | paste -sd' ' -)
    [ -n "$ns" ] || return 0
    mine=$(readlink /proc/self/ns/mnt)
    for p in /proc/[0-9]*; do
        m=$(readlink "$p/ns/mnt" 2>/dev/null)
        [ -n "$m" ] && [ "$m" != "$mine" ] || continue
        case " $ns " in *" $m "*) printf '%s\n' "${p#/proc/}" ;; esac
    done
}

gpu_of() {  # the box's pids
    local node=none libs=""
    for p in "$@"; do
        libs="$libs $(grep -oE '[^/ ]*(_dri|_drv_video|libgallium[^/ ]*|libLLVM[^/ ]*|libvulkan_[a-z0-9]+)\.so[^/ ]*' \
                      "/proc/$p/maps" 2>/dev/null)"
        ls -l "/proc/$p/fd" 2>/dev/null | grep -q '/dev/dri/renderD' && node=render
    done
    libs=$(printf '%s\n' $libs | sort -u | paste -sd, -)
    printf '%s:%s\n' "$node" "${libs:--}"
}

# A NODE IS THE BOX'S BY ITS CLIENT'S HOST PID, which application.process.id
# is not in a box with a PID namespace of its own: that is the client's
# getpid() in the box. The client's pipewire.sec.pid, which the server takes
# from the socket and the kernel gives in the host's namespace, is one of the
# box's pids for a native client. For a PulseAudio client it is
# pipewire-pulse's (the same file as /usr/bin/pipewire), for a client the
# portal opened (pipewire.access "portal") the portal's, and any sec.pid can
# name a process that is gone; then the claimed pid is matched against the
# last NSpid field of each of the box's processes, running the binary the
# client names. `kdos privacy` names a capture's box by the same rule
# (clientpid.c).
pw_node() {  # the box's pids
    asuser "pw-dump 2>/dev/null" | python3 -c '
import json, os, sys
pids = set(sys.argv[1:])
def inner(p):
    try:
        for l in open("/proc/%s/status" % p):
            if l.startswith("NSpid:"):
                return l.split()[-1]
    except OSError:
        pass
def runs(p, binary):
    try:
        exe = os.readlink("/proc/%s/exe" % p)
        if os.path.basename(exe[:-10] if exe.endswith(" (deleted)") else exe) == binary:
            return True
    except OSError:
        pass
    try:
        return open("/proc/%s/comm" % p).read().strip() == binary[:15]
    except OSError:
        return False
def server(p):
    try:
        a, b = os.stat("/proc/%s/exe" % p), os.stat("/usr/bin/pipewire")
    except OSError:
        return True
    return (a.st_dev, a.st_ino) == (b.st_dev, b.st_ino)
inbox = {}
for p in pids:
    inbox.setdefault(inner(p), []).append(p)
try:
    objs = json.load(sys.stdin)
except ValueError:
    print("-")
    sys.exit()
byid = {o.get("id"): o for o in objs}
props = lambda o: ((o or {}).get("info") or {}).get("props") or {}
def mine(o):
    n = props(o)
    c = props(byid.get(n.get("client.id")))
    sec = str(c.get("pipewire.sec.pid") or "")
    if c.get("pipewire.access") == "portal":
        sec = ""
    if sec and not server(sec):
        return sec in pids
    claimed = str(n.get("application.process.id") or c.get("application.process.id") or "")
    binary = n.get("application.process.binary") or c.get("application.process.binary")
    return any(not binary or runs(h, binary) for h in inbox.get(claimed, []))
print("node" if any(
    o.get("type") == "PipeWire:Interface:Node" and mine(o)
    for o in objs) else "none")' "$@"
}

theme_luma() {
    asuser "kreadconfig6 --file kdeglobals --group Colors:Window --key BackgroundNormal" \
        | awk -F, 'NF >= 3 { printf "%.3f\n", (0.2126*$1 + 0.7152*$2 + 0.0722*$3) / 255; exit }'
}

shot_luma() {
    { magick "$1" -colorspace Gray -format '%[fx:mean]' info: \
        || convert "$1" -colorspace Gray -format '%[fx:mean]' info:; } 2>/dev/null \
        | awk '{ printf "%.3f\n", $1; exit }'
}

# `kdos-box enter` sets KDOS_BOX alone, and the box's bus is the one a launch
# hands its application: the keeper's filtered proxy, at dbus-proxy in the
# box's private runtime directory. Without the address gdbus has no session
# bus at all, and every probe below reads `no`.
inbox() {  # <box> <command line>, run inside the running box
    asuser "KDOS_BOX_NOTERM=1 timeout $PROBE_TIMEOUT kdos-box enter $1 \
env DBUS_SESSION_BUS_ADDRESS=unix:path=$RTDIR/dbus-proxy $2"
}

portal_windows() {
    asuser "kdos hey list" | awk 'tolower($4) ~ /portal/ { print $1 }'
}

probe_portal() {
    local before out new waited=0
    before=$(portal_windows | paste -sd' ' -)
    out=$(inbox "$1" "gdbus call --session --dest org.freedesktop.portal.Desktop \
--object-path /org/freedesktop/portal/desktop \
--method org.freedesktop.portal.FileChooser.OpenFile '' appsweep '@a{sv} {}'")
    case "$out" in *objectpath*) ;; *) echo no; return ;; esac
    while [ "$waited" -lt 15 ]; do
        sleep 3; waited=$((waited + 3))
        new=$(portal_windows | while read -r w; do
                  case " $before " in *" $w "*) ;; *) echo "$w" ;; esac
              done | head -1)
        if [ -n "$new" ]; then
            asuser "kdos hey run close $new" >/dev/null 2>&1
            echo dialog; return
        fi
    done
    echo call
}

# A tray icon needs the host's watcher with a host registered AND, for
# Chromium's items, a bus name org.freedesktop.StatusNotifierItem-<pid>-<n> of
# one of the box's tray pids, which `kdos-box profile` prints. The name asked
# for is the last tray pid's fourth icon, which a running application is the
# least likely to hold already. `yes` is both, `host` the watcher alone (the
# box may not own the name, or shares the host's pids and has none), `no`
# neither.
probe_tray() {
    local last
    case "$(inbox "$1" "gdbus call --session --dest org.kde.StatusNotifierWatcher \
--object-path /StatusNotifierWatcher --method org.freedesktop.DBus.Properties.Get \
org.kde.StatusNotifierWatcher IsStatusNotifierHostRegistered")" in
        *true*) ;; *) echo no; return ;;
    esac
    last=$(asuser "kdos-box profile $1" | sed -n 's/.*tray pids .* \([0-9]*\)$/\1/p')
    [ -n "$last" ] || { echo host; return; }
    case "$(inbox "$1" "gdbus call --session --dest org.freedesktop.DBus \
--object-path /org/freedesktop/DBus --method org.freedesktop.DBus.RequestName \
org.freedesktop.StatusNotifierItem-$last-4 '@u 4'")" in
        *"(uint32 1,)"*) echo yes ;; *) echo host ;;
    esac
}

probe_notify() {
    case "$(inbox "$1" "gdbus call --session --dest org.freedesktop.Notifications \
--object-path /org/freedesktop/Notifications \
--method org.freedesktop.Notifications.Notify appsweep '@u 0' '' appsweep $1 \
'@as []' '@a{sv} {}' '@i 3000'")" in
        *"(uint32 "*) echo yes ;; *) echo no ;;
    esac
}

store_record() {  # id state reason app_id ms luma theme gpu pw portal tray notify
    printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$@" >> "$STORE_TSV"
    note "  $1: $2 ${3:+($3)}"
}

store_lane() {
    local rows total n=0 id audio out rc entries term line appid waited t0 ms
    local shot bytes luma theme look gpu pw portal tray notify pids
    rows=$(store_batch)
    [ -n "$rows" ] || { note "no catalogue rows match '$WANT'"; exit 1; }
    total=$(printf '%s\n' "$rows" | wc -l)
    if [ "$DRY" = 1 ]; then
        printf '%s\n' "$rows" | while IFS="$(printf '\t')" read -r id audio; do
            n=$((n + 1))
            [ "$MAX" != 0 ] && [ "$n" -gt "$MAX" ] && break
            printf '%s\tinstall launch window shot look gpu%s portal tray notify\n' \
                "$id" "$([ "$audio" = 1 ] && echo ' pw')"
        done
        exit 0
    fi
    [ "$(id -u)" = 0 ] || { note "== the store lane runs as root"; exit 2; }
    for stale in $(asuser "podman ps -aq --format '{{.Names}}'" 2>/dev/null | grep '^app\.'); do
        purge "$stale"
    done
    # spectacle runs as $U and writes each shot into store/.
    mkdir -p "$OUT/store" "$OUT/logs"
    chown -R "$U:$U" "$OUT" 2>/dev/null || true
    [ -f "$STORE_TSV" ] || printf 'id\tstate\treason\tapp_id\tms\tluma\ttheme\tgpu\tpw\tportal\ttray\tnotify\n' > "$STORE_TSV"
    theme=$(theme_luma)
    note "== store lane: $total row(s) for '$WANT', theme window luminance ${theme:--}"

    # The rows come in on fd 3: su and the programs it runs read standard
    # input, and on fd 0 they would swallow the rest of the batch.
    while IFS="$(printf '\t')" read -r id audio <&3; do
        cut -f1 "$STORE_TSV" | grep -qx "$id" && continue
        n=$((n + 1))
        [ "$MAX" != 0 ] && [ "$n" -gt "$MAX" ] && break
        note "-- [$n/$total] $id"

        out=$(asuser "timeout $INSTALL_TIMEOUT kdos app install $id"); rc=$?
        printf '%s\n' "$out" > "$OUT/logs/$id.install.log"
        if [ "$rc" != 0 ]; then
            store_record "$id" fail "install: $(printf '%s' "$out" | tail -1 | cut -c1-70)" \
                - 0 - "${theme:--}" - - - - -
            purge "$id"; continue
        fi

        # The box's own launchers name it between the binary and the verb.
        entries=$(grep -ls "^Exec=kdos-appbox \(-b\|--box\) $id " \
                  /home/$U/.local/share/applications/*.desktop 2>/dev/null)
        if [ -z "$entries" ]; then
            if awk -F'\t' -v p="$id" '$3 == p { f = 1 } END { exit !f }' \
                   "/home/$U/.local/share/kdos/alien-apps" 2>/dev/null; then
                store_record "$id" skip "command-only row (no desktop entry)" \
                    - 0 - "${theme:--}" - - - - -
            else
                store_record "$id" fail "no launcher" - 0 - "${theme:--}" - - - - -
            fi
            purge "$id"; continue
        fi
        term=""
        printf '%s\n' "$entries" | xargs -r grep -lq '^Terminal=true' 2>/dev/null \
            && term=org.kde.konsole
        t0=$(date +%s%3N)
        if [ -n "$term" ]; then
            asuser "nohup konsole -e kdos app launch $id >/tmp/$id.log 2>&1 &" >/dev/null 2>&1
        else
            asuser "nohup kdos app launch $id >/tmp/$id.log 2>&1 &" >/dev/null 2>&1
        fi
        appid=""; line=""; waited=0
        while [ "$waited" -lt "$LAUNCH_TIMEOUT" ]; do
            sleep 3; waited=$((waited + 3))
            # the pack lane's rule, with the id less `app.` as the name
            line=$(find_window "$id" "${id#app.}" "$term")
            [ -n "$line" ] && { appid=$(printf '%s' "$line" | cut -f2); break; }
        done
        ms=$(( $(date +%s%3N) - t0 ))
        cp "/tmp/$id.log" "$OUT/logs/$id.log" 2>/dev/null
        if [ -z "$appid" ]; then
            store_record "$id" fail "no window: $(tail -1 "/tmp/$id.log" 2>/dev/null | cut -c1-70)" \
                - "$ms" - "${theme:--}" - - - - -
            purge "$id"; continue
        fi

        asuser "kdos hey run activate $(printf '%s' "$line" | cut -f1)" >/dev/null 2>&1
        sleep "$SETTLE"
        shot="$OUT/store/$id.png"
        asuser "spectacle -b -n -a -o $shot" >/dev/null 2>&1
        bytes=$(stat -c %s "$shot" 2>/dev/null || echo 0)
        luma=-; look=match
        if [ "$bytes" != 0 ]; then
            luma=$(shot_luma "$shot"); luma=${luma:--}
            [ -n "$theme" ] && [ "$luma" != - ] && look=$(awk -v w="$luma" -v t="$theme" \
                'BEGIN { print ((t < 0.5 && w > 0.6) || (t >= 0.5 && w < 0.4)) ? "mismatch" : "match" }')
        fi

        pids=$(box_pids "$id" | paste -sd' ' -)
        gpu=$(gpu_of $pids)
        pw=-
        [ "$audio" = 1 ] && pw=$(pw_node $pids)
        portal=$(probe_portal "$id")
        tray=$(probe_tray "$id")
        notify=$(probe_notify "$id")

        if [ "$bytes" = 0 ]; then
            store_record "$id" fail "no shot" "$appid" "$ms" - "${theme:--}" \
                "$gpu" "$pw" "$portal" "$tray" "$notify"
        elif [ "$look" = mismatch ]; then
            store_record "$id" fail "look: window $luma under a scheme of $theme" \
                "$appid" "$ms" "$luma" "$theme" "$gpu" "$pw" "$portal" "$tray" "$notify"
        else
            store_record "$id" ok "" "$appid" "$ms" "$luma" "${theme:--}" \
                "$gpu" "$pw" "$portal" "$tray" "$notify"
        fi
        purge "$id"
    done 3<<EOF
$rows
EOF

    chown -R "$U:$U" "$OUT" 2>/dev/null || true
    note "== $(($(grep -c . "$STORE_TSV") - 1)) row(s); writing the tar to $DEV"
    tar cf "$DEV" -C /var/tmp sweep 2>/dev/null && note "== written" || note "== TAR FAILED"
    sync
    exit 0
}

case "$WANT" in
    store|store:*) store_lane ;;
esac
[ "$DRY" = 1 ] && { note "only the store lane has a dry run"; exit 2; }

# ── the medium, which nothing mounts on an installed system ────────────────
#
# `/mnt/iso` is the LIVE session's arrangement: the initramfs mounts the medium
# and MS_MOVEs it across switch_root. A machine booted from disk with the same
# stick in the drive has no such mount and no reason to make one — so the packs
# are sitting on a device nobody opened, and a sweep that assumed otherwise
# reads whatever stale directory happens to be at that path: a leftover
# PACKAGES there sizes the batch from the wrong file, and a short batch would
# report itself as a complete success. Fewer than ten packs is refused.
if ! grep -q ' /mnt/iso ' /proc/mounts 2>/dev/null; then
    mkdir -p /mnt/iso
    for d in /dev/sr0 /dev/sr1 /dev/cdrom; do
        [ -b "$d" ] || continue
        mount -o ro "$d" /mnt/iso 2>/dev/null && break
    done
fi
have=$(grep -c '^P:' "$MEDIUM/PACKAGES" 2>/dev/null || echo 0)
note "== medium: $have pack(s) at $MEDIUM"
[ "$have" -ge 10 ] || { note "== the medium is not mounted — refusing to sweep"; exit 2; }

# Anything a previous batch left is removed before this one starts: a machine
# carrying dozens of exited containers is a machine whose next boot is slow,
# and the sweep must not be the reason its own results drift.
for stale in $(asuser "podman ps -aq --format '{{.Names}}'" 2>/dev/null | grep '^app\.' ); do
    purge "$stale"
done

mkdir -p "$OUT"
chown -R "$U:$U" "$OUT" 2>/dev/null || true
[ -f "$TSV" ] || printf 'id\tstate\treason\tapp_id\tbox\tms\tbytes\n' > "$TSV"

# ── which packs are in this batch ──────────────────────────────────────────
#
# Read from the medium's own index rather than from a list kept here: a second
# copy of the catalogue is a second thing to drift, and the index is what the
# installer and `kdos app` already read.
batch() {
    # `id:a b c` sweeps exactly those, which is how a failure is re-verified on
    # its own after a fix rather than by re-running its whole runtime.
    case "$WANT" in
        id:*) printf '%s\n' "${WANT#id:}" | tr ' ' '\n' | grep -v '^$'; return ;;
    esac
    awk -v want="$WANT" '
        /^P:/ { id = substr($0, 3); k = ""; d = "" }
        /^K:/ { k = substr($0, 3) }
        /^D:/ { d = substr($0, 3) }
        /^$/  { if (k == "app" && (want == "all" || d == want)) print id; id = "" }
        END   { if (id != "" && k == "app" && (want == "all" || d == want)) print id }
    ' "$MEDIUM/PACKAGES"
}

done_already() { cut -f1 "$TSV" | grep -qx "$1"; }

record() {  # id state reason app_id box ms bytes
    printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$1" "$2" "$3" "$4" "$5" "$6" "$7" >> "$TSV"
    note "  $1: $2 ${3:+($3)}"
}

# ── the sweep ──────────────────────────────────────────────────────────────
ids=$(batch)
[ -n "$ids" ] || { note "no app packs match '$WANT'"; exit 1; }
total=$(printf '%s\n' "$ids" | wc -l)
note "== sweeping $total app pack(s) for '$WANT'"

n=0
for id in $ids; do
    done_already "$id" && continue
    n=$((n + 1))
    [ "$MAX" != 0 ] && [ "$n" -gt "$MAX" ] && break
    note "-- [$n/$total] $id"

    # 1. the pack mounts. The WHOLE output is tested, not its last line:
    #    `kdos app install` now regenerates the user's launchers as its final
    #    act and the last line is genlaunchers' count, which says nothing
    #    about whether the mount happened.
    out=$(asuser "kdos app install $id")
    case "$out" in
        *mounted*|*installed*|*already*) ;;
        *) record "$id" fail "install: $(printf '%s' "$out" | tail -1)" - - 0 0
           purge "$id"; continue ;;
    esac

    # 2. a launcher exists. The table's THIRD field is the pack, which is why
    #    it has one — matching on the shim name would guess.
    # `kdos app install` regenerated the USER tree (G1); the shim is there.
    # A PACK MAY SHIP MORE THAN ONE APPLICATION, so take the launcher whose
    # NAME matches the pack rather than whichever sorted first: `app.thunderbird`
    # is `thunderbird claws-mail` in the catalogue, and the first row tested
    # claws-mail while the result was recorded against thunderbird. LibreOffice
    # ships eight. Falls back to the first row when nothing matches, which is
    # right for a pack whose one application is named differently from it.
    want=${id#app.}
    shim=$(awk -F'\t' -v p="$id" -v w="$want" '
            $3 == p { if ($1 == w) { print $1; found = 1; exit }
                      if (first == "") first = $1 }
            END { if (!found && first != "") print first }' \
           "/home/$U/.local/share/kdos/alien-apps" 2>/dev/null)
    if [ -z "$shim" ] || [ ! -e "/home/$U/.local/bin/$shim" ]; then
        # A COMMAND-ONLY PACK HAS NO WINDOW TO WAIT FOR. gmic and ngspice
        # ship a `command =` and no desktop entry — the wine shape — and a
        # sweep that scored "no launcher" against them was scoring the
        # absence of something they were never meant to have.
        if asuser "kdos app show $id" | grep -qE '^command'; then
            record "$id" skip "command-only pack (no desktop entry)" - - 0 0
        else
            record "$id" fail "no launcher" - - 0 0
        fi
        asuser "kdos app remove $id" >/dev/null 2>&1
        continue
    fi

    # 3/4. launch, and wait for the compositor to name the window.
    # A `Terminal=true` entry is launched the way Kickoff launches it — in
    # Konsole — and the window to wait for is Konsole's, whose app_id is
    # org.kde.konsole: R with a pipe for stdin exits on "you must specify
    # --save", which is R being right.
    t0=$(date +%s%3N 2>/dev/null || echo 0)
    term=""
    # The box is named BETWEEN the binary and the verb for an app that
    # belongs to a pack (`-b app.gimp run gimp-3.0`, either spelling of the
    # option) and not at all for one that does not, so the entry is found by
    # the verb: a fixed-prefix pattern matches no packed app and every
    # terminal-only one is then launched with no terminal and scored as a
    # launch that never produced a window.
    if grep -ls "^Exec=kdos-appbox \(\(-b\|--box\) [^ ]* \)\?run $shim\( \|$\)" \
         /home/$U/.local/share/applications/*.desktop 2>/dev/null \
       | xargs -r grep -lq "^Terminal=true" 2>/dev/null; then
        term=org.kde.konsole
        asuser "nohup konsole -e /home/$U/.local/bin/$shim >/tmp/$id.log 2>&1 &" >/dev/null 2>&1
    else
        asuser "nohup $shim >/tmp/$id.log 2>&1 &" >/dev/null 2>&1
    fi
    appid=""; waited=0
    while [ "$waited" -lt "$LAUNCH_TIMEOUT" ]; do
        sleep 3; waited=$((waited + 3))
        # the box compared exactly, because a substring match would credit
        # this box with the window of any box whose name contains this one
        # AN X11 WINDOW HAS NO BOX. Its Wayland client is Xwayland, on the
        # host, with no security context, so its box is null and its
        # app_id is the WM_CLASS — hexchat, gerbv, bcnc. Without the second
        # rule an X11-toolkit application with a window on screen scores
        # "no window", because nothing in the window says which box.
        # They match on app_id against the shim's name instead, and the
        # row records that the attribution was by name.
        line=$(find_window "$id" "$shim" "$term")
        [ -n "$line" ] && { appid=$(printf '%s' "$line" | cut -f2); break; }
    done
    t1=$(date +%s%3N 2>/dev/null || echo 0)
    ms=$((t1 - t0))
    # The launch's whole stdout+stderr travels back with the shots. The row
    # carries one line of it, and one line is what a failure is diagnosed
    # FROM when the machine it happened on is a VM that has already been
    # torn down.
    mkdir -p "$OUT/logs"; cp "/tmp/$id.log" "$OUT/logs/$id.log" 2>/dev/null

    if [ -z "$appid" ]; then
        log=$(cat "/tmp/$id.log" 2>/dev/null)
        why=$(printf '%s' "$log" | tail -1 | cut -c1-70)
        # A CAPABILITY THIS RIG DOES NOT HAVE IS `skip`, NOT `fail`, and the
        # patterns are deliberately narrow: each names a thing the MACHINE
        # lacks, not a thing the pack lane got wrong. Recording these as
        # failures would move the number in the direction that flatters us
        # while making it mean nothing — and recording them as passes would be
        # worse. `kdos doctor`'s three-state rule, on a different subject.
        # Xwayland is built with GLX, so a GLX error is the box's or the
        # driver's and falls through to `fail` with its own line.
        case "$log" in
            *"libGL error"*|*"failed to load driver"*|*"Failed to initialize EGL"*|\
            *"OpenGL 3"*|*"GL context"*|*"does not seem to support OpenGL"*|*"requires OpenGL"*|\
            *"Could not initialize display"*)
                record "$id" skip "no GPU on this rig (pixman)" - - "$ms" 0 ;;
            *"Could not resolve host"*|*"Network is unreachable"*|*"Temporary failure in name"*)
                record "$id" skip "offline rig" - - "$ms" 0 ;;
            *)
                case "$why" in
                *"No such file or directory"*)
                    record "$id" fail "missing binary: ${why}" - - "$ms" 0 ;;
                *)
                    record "$id" fail "no window: ${why:-timeout}" - - "$ms" 0 ;;
                esac ;;
        esac
    else
        # 5. it drew something — the blank check is the host's, on the pixels
        sleep "$SETTLE"
        shot="$OUT/$id.png"
        asuser "spectacle -b -n -f -o $shot" >/dev/null 2>&1
        bytes=$(stat -c %s "$shot" 2>/dev/null || echo 0)
        if [ "$bytes" = 0 ]; then
            record "$id" fail "no shot" "$appid" "$id" "$ms" 0
        else
            record "$id" ok "" "$appid" "$id" "$ms" "$bytes"
        fi
    fi

    # 6. TEAR DOWN EVERY TIME, AND PURGE — `kdos-box remove` DELIBERATELY
    #    KEEPS the profile and the writable upper, which is right for a person
    #    who may want them back and wrong for a sweep that will do this 180
    #    times. Measured after one 8-app batch: every container was still
    #    there as `exited`, every profile still listed, and the NEXT boot's
    #    desktop never came up inside the rig's 240 s deadline. So the sweep
    #    removes what it made, all of it, rather than leaving the machine to
    #    accumulate a container per application.
    purge "$id"
done

chown -R "$U:$U" "$OUT" 2>/dev/null || true
note "== $(grep -c . "$TSV") row(s); writing the tar to $DEV"
tar cf "$DEV" -C /var/tmp sweep 2>/dev/null && note "== written" || note "== TAR FAILED"
sync
