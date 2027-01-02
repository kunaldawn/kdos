#!/bin/sh
# A stand-in for `kdos version --json` and `kpkg list --json --long`: the file
# named first, or the words after it on standard error and a failure.
if [ "$1" = fail ]; then
	echo "$2" >&2
	exit 1
fi
cat "$1"
