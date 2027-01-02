#!/bin/sh
# kdos-appbox for the test: each call is logged, one argument a line, and the
# answers are the files of $FAKE_DIR.
for a in "$@"; do printf '%s\n' "$a"; done >> "$FAKE_DIR/log"
echo -- >> "$FAKE_DIR/log"
case "$1 $2" in
"appimage info") cat "$FAKE_DIR/info"; grep -q '"error"' "$FAKE_DIR/info" && exit 1; exit 0 ;;
"appimage icon") [ -f "$FAKE_DIR/icon" ] || exit 1; exec cat "$FAKE_DIR/icon" ;;
esac
[ -f "$FAKE_DIR/reads" ] && cat > /dev/null
[ -f "$FAKE_DIR/work" ] && cat "$FAKE_DIR/work"
: > "$FAKE_DIR/printed"
while [ -f "$FAKE_DIR/hold" ]; do sleep 0.1; done
[ -f "$FAKE_DIR/why" ] && { cat "$FAKE_DIR/why" >&2; exit 1; }
exit 0
