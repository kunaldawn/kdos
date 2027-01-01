#!/bin/sh
# A stand-in for `kdos webapp`: each call's arguments, one a line, to
# $FAKE_LOG, and the answers the real one gives in its shape.
printf '%s\n' "$@" >> "$FAKE_LOG"
case $1 in
list) echo '{"version":1,"apps":[{"id":"mail","name":"Mail","url":"https://mail.example/","icon":"/x/i c.png","desktop":"/x/m.desktop"},{"id":"plain","name":"Plain","url":"https://plain.example/","icon":"","desktop":"/x/p.desktop"}]}' ;;
known) echo '{"version":1,"sites":[{"name":"Mail","url":"https://mail.example/","category":"Office","summary":"Letters","id":"mail"},{"name":"Notes","url":"https://n.example/","category":"Office","summary":"Paper","id":""}]}' ;;
add)
	for a; do :; done
	case $a in
	*bad*) echo "kdos webapp: that is not an address" >&2; exit 2 ;;
	esac
	echo notes ;;
remove) echo "kdos webapp: Mail is open; close its window and remove it again" >&2; exit 1 ;;
esac
