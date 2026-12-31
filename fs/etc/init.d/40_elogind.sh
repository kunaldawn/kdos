#!/bin/bash
. /etc/init.d/service_helper

# org.freedesktop.login1, FROM elogind, SUPERVISED, AND NEVER STARTED BY THE BUS.
#
# Every login registers here through pam_elogind: the SDDM greeter, each
# Plasma session, a tty2 login, and the user services turnstile runs. KWin
# takes the seat through it (TakeControl, the DRM and input devices), polkit
# asks it whether a caller is in the active local session, and Plasma's Shut
# Down, Restart and Suspend are its PowerOff, Reboot and Suspend calls. It is
# not a supervisor: PID 1 is still sysvinit, a Shut Down still ends in
# runlevel 0 and rcK, and the user services are turnstile's and ksvc's.
#
# AFTER dbus (40_dbus sorts first) AND BEFORE polkitd (41), NetworkManager
# (42) and everything that asks about sessions: `wait_bus_name` holds the boot
# here until the name is owned. The elogind port ships no activation file, so
# a call that came first would be refused rather than start a second,
# unsupervised elogind that then holds the name the supervised one needs.
#
# --restart-with dbus, because a restarted system bus leaves elogind holding a
# name on a bus that is gone. A restarted elogind still knows every session —
# it keeps their state under /run/systemd and reads it back — but not a
# compositor's hold on its seat: the DRM and input descriptors it handed KWin
# would survive only in a service manager's file store, and ksvc keeps none,
# so a desktop running across an elogind restart goes black: its programs
# run on, nothing reaches the screen again, and the session has to be ended.
#
# THE DAEMON IS /usr/local/lib/kdos/elogind-run, which execs elogind. When
# elogind starts under a running SDDM with no session open through it — the
# login screen up when the bus or elogind restarted — it ends sddm once the
# new elogind owns its name, and init's respawn of kdos-dm brings up a greeter
# that can log in. The old one, on a dead bus connection, takes a password and
# opens nothing. With a session open through SDDM nothing is ended.
#
# Its configuration is /etc/elogind/logind.conf.d/50-kdos.conf and
# /etc/elogind/sleep.conf.d/50-kdos.conf; the runtime directories under
# /run/user are turnstile's, not elogind's.

NAME="elogind"
DAEMON="/usr/local/lib/kdos/elogind-run"
ELOGIND="/usr/lib/elogind/elogind"

case "$1" in
    start)
        if [ ! -x "$ELOGIND" ]; then
            echo "[SKIP] $NAME: $ELOGIND not found"
            exit 0
        fi
        echo "[KDOS] Starting $NAME..."
        # NO SUSPEND ON virtio-gpu until a resume is measured. A driver
        # without freeze and restore hooks leaves the device reset with no
        # queues: the display stays dark, the next console mode set (a VT
        # switch, a session's end) blocks holding the console lock, and init's
        # reboot and power-off wait on it for ever. Untested with the hooks.
        # elogind reads [Sleep] drop-ins from /run/elogind/sleep.conf.d as
        # well as /etc, so with this one CanSuspend answers `no` and
        # Plasma, SDDM and PowerDevil offer no Sleep on such a machine. It
        # is written before elogind starts, which reads it only then; a
        # machine without the device keeps its suspend.
        _drop=/run/elogind/sleep.conf.d/60-kdos-virtio-gpu.conf
        if ls -d /sys/bus/virtio/drivers/virtio_gpu/virtio* >/dev/null 2>&1; then
            mkdir -p "${_drop%/*}"
            printf '[Sleep]\nAllowSuspend=no\n' > "$_drop"
            echo "[KDOS] $NAME: suspend is off on virtio-gpu"
        else
            rm -f "$_drop"
        fi
        unset _drop
        # HIBERNATION, on the machine that can wake from it: a disk swap as
        # large as memory, and a next start that boots this slot on this
        # kernel. It names that swap to the kernel, which would otherwise save
        # memory into zram, and writes the drop-in that allows it. The swap
        # areas are on by now (rcS, 03_lvm.sh). Every later change of the boot
        # state asks again: an armed update turns it off.
        [ -x /usr/bin/kdos-bootctl ] && /usr/bin/kdos-bootctl hibernate refresh
        # In the foreground (no --daemon), so the supervisor watches the
        # daemon itself; elogind-run execs it, so its comm is `elogind`, the
        # name kdos-oomd protects.
        #
        # SYSTEMD_REBOOT_TO_BOOT_LOADER_ENTRY=1 makes login1's
        # RebootToBootLoaderEntry the file `kdos-bootctl try` writes,
        # /run/systemd/reboot-to-boot-loader-entry. Without it elogind reads
        # only the EFI LoaderEntryOneShot variable, which Limine never sets,
        # so the logout screen cannot name the slot a restart boots.
        export SYSTEMD_REBOOT_TO_BOOT_LOADER_ENTRY=1
        supervise --restart-with dbus "$NAME" "$DAEMON"
        wait_bus_name org.freedesktop.login1
        # No wall broadcast for a restart or power-off: elogind sends one
        # to every login's terminal by default, and with the desktop gone
        # it is printed on the text console the machine leaves on screen.
        # The setting is only the bus property, so it is set once a
        # supervised elogind holds the name, and again after a restart.
        busctl set-property org.freedesktop.login1 /org/freedesktop/login1 \
            org.freedesktop.login1.Manager EnableWallMessages b false \
            >/dev/null 2>&1 || true
        ;;
    stop)
        stop_service "$NAME"
        ;;
    status)
        check_status "$NAME"
        ;;
    *)
        echo "Usage: $0 {start|stop|status}"
        exit 1
        ;;
esac
