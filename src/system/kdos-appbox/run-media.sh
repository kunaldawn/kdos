#!/bin/bash
# /run/media, ROOT'S AT 0755, AT EVERY BOOT, BEFORE THE FIRST LOGIN.
#
# udisks mounts a removable device under /run/media/<user>/<label>, and
# kdos-appbox binds /run/media into every pack or store box with a shared home
# when it creates the box (pack.c). crun checks every bind source at each start
# of a box, and /run is a tmpfs that starts empty: were the directory left to
# udisks, which makes it at the first mount, a box created after one would not
# start after a reboot until a stick was mounted again.
#
# The step ships in kdos-appbox's package, as /etc/init.d/16_run-media.sh,
# because the package that binds the directory is the one that must make it:
# a machine updated in place keeps the rcS it was installed with, and every
# rcS runs each numbered script in /etc/init.d with `start`.

DIR=/run/media

case "$1" in
    start)
        echo "[KDOS] Making $DIR..."
        mkdir -p "$DIR" && chown root:root "$DIR" && chmod 0755 "$DIR"
        ;;
    stop)
        ;;
    status)
        if [ -d "$DIR" ]; then
            echo "[ OK ] run-media: $DIR"
        else
            echo "[DOWN] run-media: no $DIR"
            exit 1
        fi
        ;;
    *)
        echo "Usage: $0 {start|stop|status}"
        exit 1
        ;;
esac
