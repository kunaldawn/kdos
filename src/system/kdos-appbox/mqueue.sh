#!/bin/bash
# THE POSIX MESSAGE QUEUE FILESYSTEM AT /dev/mqueue, AT EVERY BOOT.
#
# A box with a /dev of its own and the host's IPC namespace (`devices =
# private`, `ipc = shared`) is given the host's /dev/mqueue by podman, which
# refuses to create the box when nothing is mounted there.
#
# The step ships in kdos-appbox's package, as /etc/init.d/16_mqueue.sh,
# because the package whose boxes need the mount is the one that must make
# it: a machine updated in place keeps the rcS it was installed with, and
# every rcS runs each numbered script in /etc/init.d with `start`.

DIR=/dev/mqueue

case "$1" in
    start)
        if ! mountpoint -q "$DIR"; then
            echo "[KDOS] Mounting $DIR..."
            mkdir -p "$DIR" &&
                mount -t mqueue -o nosuid,nodev,noexec mqueue "$DIR"
        fi
        ;;
    stop)
        ;;
    status)
        if mountpoint -q "$DIR"; then
            echo "[ OK ] mqueue: $DIR"
        else
            echo "[DOWN] mqueue: nothing mounted at $DIR"
            exit 1
        fi
        ;;
    *)
        echo "Usage: $0 {start|stop|status}"
        exit 1
        ;;
esac
