#!/bin/sh
# A stand-in for `pkexec kdos-migrate-helper open <device>`: the volume is the
# directory $FAKE_VOLUME, sda3 is plain, sda4 is locked and opens with the key
# in $FAKE_KEY, anything else is refused as pkexec refuses. It writes "closed"
# to $FAKE_LOG when its standard input ends, as the helper unmounts then.
IFS= read -r key
case $1 in
sda3) ;;
sda4)
	[ -n "$key" ] || { echo "kdos-migrate-helper: sda4 is locked with BitLocker" >&2; exit 3; }
	[ "$key" = "$FAKE_KEY" ] || { echo "kdos-migrate-helper: the key does not open this volume" >&2; exit 4; }
	;;
*) exit 126 ;;
esac
echo "ready $FAKE_VOLUME"
cat > /dev/null
echo closed >> "$FAKE_LOG"
