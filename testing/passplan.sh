#!/bin/bash
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   testing/passplan.sh — the make commands that carry this tree's changes
#   onto a built tree
#
#   testing/passplan.sh [-v] [--make VAR=VALUE]... [--last VAR=VALUE]... <base-ref>
#
# <base-ref> is the commit build/fs was built from. Every path that differs
# between it and the working tree (untracked files included) is mapped to
# what rebuilds it, and the commands are printed, `#` lines first saying why.
# Nothing is built and nothing under build/ is read. Every command carries
# KDOS_MAKE_BINHOST=1, without which a build's packages never reach the
# binhost; --make adds a variable to every command, --last to the final one.
#
# WHAT A PATH COUNTS AS, each rule mirroring the code that reads the path:
#
#   a port directory           that port, as kp_recipe_hash() hashes it: its
#                              kfs.md, __pycache__ and a top-level file its
#                              `sha256 =` names move no hash and count as
#                              nothing
#   src/libs                   every source-less port under src/, which
#                              kp_recipe_hash() hashes with ../../libs
#   a port's symlink target    that port: the hash follows the link
#                              (kdos-doc's docs/kdos, docs/screenshots;
#                              kdos-kfs's docs/kfs, script/book;
#                              kdos-installer's kinstall-core and
#                              kdos-appbox's catalogue.c and header)
#   INPUTS NO HASH SEES        the port, forced with --rebuild unless a hash
#                              of its own moved, because a --continue-from
#                              rebuilds only a port whose hash moved: the books'
#                              trees, recipes, phase lists and os-release
#                              (kdos-doc, kdos-kfs: kfsgen.py renders a page
#                              per recipe); a kdos-*.[1-8] page anywhere under
#                              src/ (kdos-doc, whose mkbook.py leaves that
#                              command's page to it); kdos-splash
#                              (kdos-plasma-look)
#   the 10_bootstrap programs  kpkg and kinstall are compiled by
#                              120_kpkg.sh and 130_kinstall.sh before
#                              kdos-kpkg and kdos-installer package them,
#                              and a --continue-from past 10_bootstrap never
#                              runs them: their input sets below are those
#                              two scripts' compile lines, and fs/ and
#                              LICENSE are 000_file_system.sh's
#                              (kdos-base-files packages fs/ through a link)
#   70_image's gates           entrycheck.py, linkcheck.py, unowned.py,
#                              accountcheck.py and firmwarecheck.py with its
#                              firmware.allow under testing/ judge the image,
#                              so a change to one alone still plans 70_image
#   script/phases/<phase>/     that phase
#
# A port is rebuilt in the earliest phase whose list names it; one no list
# names (20_selfhost installs its compilers' libraries as dependencies) in the
# earliest phase naming a port whose `depends =` closure reaches it. The pass
# continues from the earliest phase any of them needs, and always reaches
# 70_image, which carries the tree, /ports and the bootstrap programs.
#
# WHAT IT DOES NOT PLAN, said in `# not planned:` lines: the build machinery
# (script/env, script/chroot, script/lib, the Makefile, the Dockerfile),
# which moves no recipe hash and so rebuilds nothing already built, and a
# 10_bootstrap toolchain step, which only a pass from empty reruns.
# ---------------------------------
set -u

ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT" || exit 2

usage() {
	echo "usage: testing/passplan.sh [-v] [--make VAR=VALUE]... [--last VAR=VALUE]... <base-ref>" >&2
	exit 2
}

verbose=0
make_vars=()
last_vars=()
base=

# A variable lands inside a command the owner pastes, so it is held to a
# make-variable name and a value with no quote, space or backslash.
want_var() {
	[[ $1 =~ ^[A-Z_][A-Z0-9_]*=[A-Za-z0-9._,:/+-]*$ ]] ||
		{ echo "passplan: '$1' is not VAR=VALUE" >&2; exit 2; }
	case $1 in
	KDOS_MAKE_BINHOST=*)
		echo "passplan: every command already carries KDOS_MAKE_BINHOST=1" >&2
		exit 2 ;;
	BUILD_ARGS=*)
		echo "passplan: BUILD_ARGS is the plan itself; make would take the last of two" >&2
		exit 2 ;;
	esac
}

while [ $# -gt 0 ]; do
	case $1 in
	-v) verbose=1 ;;
	--make) [ $# -ge 2 ] || usage; want_var "$2"; make_vars+=("$2"); shift ;;
	--last) [ $# -ge 2 ] || usage; want_var "$2"; last_vars+=("$2"); shift ;;
	-h|--help) usage ;;
	-*) usage ;;
	*) [ -z "$base" ] || usage; base=$1 ;;
	esac
	shift
done
[ -n "$base" ] || usage

commit=$(git rev-parse --verify --quiet "$base^{commit}") ||
	{ echo "passplan: '$base' names no commit" >&2; exit 2; }

changed=()
while IFS= read -r -d '' p; do
	changed+=("$p")
done < <(git diff --name-only --no-renames -z "$commit" -- &&
	git ls-files -z --others --exclude-standard)

# --- the ports ----------------------------------------------------------------

declare -A PORTDIR=() SRCLESS=()
for k in ports/core/*/*/kpkgbuild src/system/*/kpkgbuild src/art/*/kpkgbuild \
	src/desktop/*/kpkgbuild src/daemons/*/kpkgbuild; do
	[ -f "$k" ] || continue
	d=${k%/kpkgbuild}
	n=${d##*/}
	PORTDIR[$n]=$d
	case $d in
	src/*) grep -Eq '^source[[:space:]]*=[[:space:]]*[^[:space:]]' "$k" ||
		SRCLESS[$n]=1 ;;
	esac
done

# Symlinks out of a port directory: a changed path under the target moves
# that port's hash. Links inside the port (an icon size aliasing another)
# are covered by the directory rule already.
LINKS=()
while IFS= read -r -d '' l; do
	case $l in
	ports/core/*) d=$(cut -d/ -f1-4 <<<"$l") ;;
	*) d=$(cut -d/ -f1-3 <<<"$l") ;;
	esac
	t=$(realpath -m --relative-to="$ROOT" "$l")
	case $t in "$d"|"$d"/*|../*) continue ;; esac
	LINKS+=("$t ${d##*/}")
done < <(find ports/core src/system src/art src/desktop src/daemons -type l -print0 2>/dev/null)

# --- classify -----------------------------------------------------------------

declare -A HASH=() FORCE=() STEP=() PHASE=() NOTE=() NOPORT=()
any=0

hash_port() { [ -n "${HASH[$1]:-}" ] || HASH[$1]=$2; }
force_port() { [ -n "${FORCE[$1]:-}" ] || FORCE[$1]=$2; }
step() { [ -n "${STEP[$1]:-}" ] || STEP[$1]=$2; }
phase() { [ -n "${PHASE[$1]:-}" ] || PHASE[$1]=$2; }
note() { [ -n "${NOTE[$1]:-}" ] || NOTE[$1]=$2; }

# A path inside a port directory, as kp_recipe_hash() walks it.
in_port() {
	local p=$1 d=$2 n=${2##*/} rest=${1#"$2"/}
	if [ -z "${PORTDIR[$n]:-}" ]; then
		[ -n "${NOPORT[$d]:-}" ] && return
		NOPORT[$d]=1
		git cat-file -e "$commit:$d/kpkgbuild" 2>/dev/null &&
			note "$d" "$d: a port removed since the base; nothing rebuilds it"
		return
	fi
	case /$rest/ in */__pycache__/*) return ;; esac
	[ "$rest" = kfs.md ] && return
	# The value is hash/file pairs, so a file name is an even token.
	if [[ $rest != */* ]] && awk -v f="$rest" '
		/^sha256[ \t]*=/ { sub(/^sha256[ \t]*=/, "")
			for (i = 2; i <= NF; i += 2) if ($i == f) hit = 1 }
		END { exit !hit }' "$d/kpkgbuild"; then
		return
	fi
	hash_port "$n" "$p"
}

for p in "${changed[@]}"; do
	case $p in
	src/devtools/*)
		note src/devtools "$p: a host tool, in no package and no image"
		continue ;;
	script/env/*|script/chroot/*|script/lib/*|script/kdosbuild.sh|script/bin/*|Makefile|Dockerfile)
		note "$(cut -d/ -f1-2 <<<"$p")" "$p: build machinery; no recipe hash moves, so nothing already built rebuilds"
		continue ;;
	ports/core/*|ports/shelves|ports/sources.idx|ports/groups|ports/RELEASE|\
	ports/buildonly|ports/buildheaders|ports/base|ports/unbuilt|\
	src/*|fs/*|LICENSE|docs/*|script/phases/*|script/book/*|testing/optdeps.py|\
	testing/entrycheck.py|testing/linkcheck.py|testing/unowned.py|testing/accountcheck.py|\
	testing/firmwarecheck.py|testing/firmware.allow) any=1 ;;
	*) continue ;;
	esac

	case $p in
	ports/core/*/*/*) in_port "$p" "$(cut -d/ -f1-4 <<<"$p")" ;;
	src/system/*/*|src/art/*/*|src/desktop/*/*|src/daemons/*/*)
		in_port "$p" "$(cut -d/ -f1-3 <<<"$p")" ;;
	src/libs/*)
		for n in "${!SRCLESS[@]}"; do hash_port "$n" "$p"; done ;;
	esac

	for e in "${LINKS[@]}"; do
		t=${e% *}
		case $p in "$t"|"$t"/*) hash_port "${e##* }" "$p" ;; esac
	done

	case $p in
	src/system/kinstall-core/*|src/system/kdos-appbox/catalogue.c|src/system/kdos-appbox/*.h)
		force_port kdos-installer "$p" ;;
	esac
	case $p in
	docs/kdos/*|docs/screenshots/*|docs/kfs/*|script/book/*)
		force_port kdos-doc "$p"; force_port kdos-kfs "$p" ;;
	src/*)
		case ${p##*/} in kdos-*.[1-8]) force_port kdos-doc "$p" ;; esac ;;
	esac
	case $p in
	ports/core/*|ports/shelves|ports/sources.idx|script/phases/*|testing/optdeps.py|fs/etc/os-release)
		force_port kdos-kfs "$p" ;;
	src/system/*/*|src/art/*/*|src/desktop/*/*|src/daemons/*/*)
		case ${p##*/} in
		kpkgbuild|build.sh|postinstall.sh|*.patch|kfs.md)
			[ "$(cut -d/ -f4- <<<"$p")" = "${p##*/}" ] &&
				force_port kdos-kfs "$p" ;;
		esac ;;
	esac
	case $p in
	src/art/kdos-splash/*) force_port kdos-plasma-look "$p" ;;
	esac

	case $p in
	script/phases/10_bootstrap/120_kpkg.sh) step 120_kpkg.sh "$p" ;;
	src/system/kdos-kpkg/*|src/libs/libkbase/*|src/libs/libkpkg/*|src/libs/libksig/*)
		case ${p##*/} in *.c|*.h|kpkg.conf) step 120_kpkg.sh "$p" ;; esac ;;
	esac
	case $p in
	script/phases/10_bootstrap/130_kinstall.sh|src/system/kdos-appbox/catalogue.c|src/system/kdos-appbox/*.h)
		step 130_kinstall.sh "$p" ;;
	src/system/kdos-installer/*|src/system/kinstall-core/*|src/libs/libkbase/*|src/libs/libktui/*|src/libs/libkcolor/*)
		r=${p#src/*/*/}
		case $r in
		*.h) step 130_kinstall.sh "$p" ;;
		*/*) ;;
		*.c) step 130_kinstall.sh "$p" ;;
		esac ;;
	esac
	case $p in
	fs/*|LICENSE|script/phases/10_bootstrap/000_file_system.sh)
		step 000_file_system.sh "$p" ;;
	script/phases/10_bootstrap/1[23]0_*.sh|script/phases/10_bootstrap/000_*.sh) ;;
	script/phases/10_bootstrap/*|script/phases/00_cross/*)
		note "${p%/*}" "$p: the toolchain; only a pass from empty reruns it" ;;
	script/phases/*/*)
		d=${p#script/phases/}
		phase "${d%%/*}" "$p" ;;
	esac
done

notes() {
	local k
	for k in $(printf '%s\n' "${!NOTE[@]}" | LC_ALL=C sort); do
		echo "# not planned: ${NOTE[$k]}"
	done
}

if [ "$any" = 0 ]; then
	echo "# passplan: nothing the build reads has changed since ${commit:0:12}"
	notes
	exit 0
fi

# --- phases -------------------------------------------------------------------

PHASES=()
declare -A LISTED=()
for pd in script/phases/*/; do
	ph=${pd%/}; ph=${ph##*/}
	PHASES+=("$ph")
	files=()
	if [ -f "$pd/packages.txt" ]; then
		files=("$pd/packages.txt")
	elif [ -d "$pd/packages.d" ]; then
		for f in "$pd"/packages.d/*.txt; do [ -f "$f" ] && files+=("$f"); done
	fi
	[ ${#files[@]} -gt 0 ] || continue
	while read -r n; do
		[ -n "${LISTED[$n]:-}" ] || LISTED[$n]=$ph
	done < <(awk '{ sub(/^[ \t]+/, ""); sub(/[ \t\r]+$/, "") }
		$0 != "" && $0 !~ /^#/ { print }' "${files[@]}")
done

# The reverse `depends =` graph, read only when a changed port is named by no
# list. kp_depends() reads the first `depends =` line, split on spaces.
declare -A RDEPS=()
rdeps_loaded=0
load_rdeps() {
	local n x deps
	while read -r n deps; do
		for x in $deps; do RDEPS[$x]+=" $n"; done
	done < <(printf '%s/kpkgbuild\n' "${PORTDIR[@]}" | xargs awk '
		FNR == 1 { n = FILENAME; sub(/\/kpkgbuild$/, "", n); sub(/.*\//, "", n); got = 0 }
		!got && /^depends[ \t]*=/ { sub(/^depends[ \t]*=[ \t]*/, ""); print n, $0; got = 1 }')
	rdeps_loaded=1
}

# Called in a command substitution, so the graph is loaded by the caller.
phase_of() {
	local n=$1 best= q x ph
	if [ -n "${LISTED[$n]:-}" ]; then
		echo "${LISTED[$n]}"
		return
	fi
	declare -A seen=([$n]=1)
	q=("$n")
	while [ ${#q[@]} -gt 0 ]; do
		x=${q[0]}; q=("${q[@]:1}")
		ph=${LISTED[$x]:-}
		if [ -n "$ph" ] && { [ -z "$best" ] || [[ $ph < $best ]]; }; then
			best=$ph
		fi
		for y in ${RDEPS[$x]:-}; do
			[ -n "${seen[$y]:-}" ] && continue
			seen[$y]=1
			q+=("$y")
		done
	done
	echo "$best"
}

earliest=
why=
consider() {
	if [ -z "$earliest" ] || [[ $1 < $earliest ]]; then
		earliest=$1
		why=$2
	fi
}

# 130_kinstall.sh writes /usr/bin/kinstall over the file kdos-installer's
# package owns, and 120_kpkg.sh /usr/bin/kpkg over kdos-kpkg's. A port whose
# hash is already installed is not rebuilt, so a pass that reran the step and
# left the port alone ships a program its own package does not record, and
# every `kpkg check` on the image fails. The port is rebuilt after the step on
# every pass that runs it. 000_file_system.sh needs none: what it writes is
# fs/'s own bytes, which kdos-base-files packages, and an edit to fs/ moves
# that port's hash.
declare -A AFTERSTEP=()
if [ -n "${STEP[120_kpkg.sh]:-}" ]; then
	force_port kdos-kpkg "10_bootstrap:120_kpkg.sh"
	AFTERSTEP[kdos-kpkg]=1
fi
if [ -n "${STEP[130_kinstall.sh]:-}" ]; then
	force_port kdos-installer "10_bootstrap:130_kinstall.sh"
	AFTERSTEP[kdos-installer]=1
fi

declare -A PORTPHASE=() BYPHASE=()
for n in $(printf '%s\n' "${!HASH[@]}" "${!FORCE[@]}" | LC_ALL=C sort -u); do
	[ -n "${LISTED[$n]:-}" ] || [ "$rdeps_loaded" = 1 ] || load_rdeps
	ph=$(phase_of "$n")
	if [ -z "$ph" ]; then
		note "port:$n" "$n: no phase list installs it"
		PORTPHASE[$n]=-
		continue
	fi
	PORTPHASE[$n]=$ph
	BYPHASE[$ph]+=" $n"
	consider "$ph" "$n"
done
for ph in $(printf '%s\n' "${!PHASE[@]}" | LC_ALL=C sort); do consider "$ph" "${PHASE[$ph]}"; done
if [ ${#STEP[@]} -gt 0 ] || [ -z "$earliest" ]; then
	consider 70_image "the image"
fi

forced=()
for n in "${!FORCE[@]}"; do
	{ [ -n "${HASH[$n]:-}" ] && [ -z "${AFTERSTEP[$n]:-}" ]; } ||
		[ "${PORTPHASE[$n]}" = - ] || forced+=("$n")
done
mapfile -t forced < <(printf '%s\n' "${forced[@]}" | grep . | LC_ALL=C sort)

# --- report -------------------------------------------------------------------

echo "# passplan: ${#changed[@]} paths changed since ${commit:0:12}"
for s in 000_file_system.sh 120_kpkg.sh 130_kinstall.sh; do
	[ -n "${STEP[$s]:-}" ] && echo "# 10_bootstrap:$s  (${STEP[$s]})"
done
for ph in "${PHASES[@]}"; do
	[ -n "${BYPHASE[$ph]:-}" ] || [ -n "${PHASE[$ph]:-}" ] || continue
	names=$(tr ' ' '\n' <<<"${BYPHASE[$ph]:-}" | grep . | LC_ALL=C sort)
	count=$(grep -c . <<<"$names")
	line="# $ph: $count port(s)"
	[ -n "${PHASE[$ph]:-}" ] && line+=", phase files (${PHASE[$ph]})"
	if [ "$count" -gt 0 ]; then
		if [ "$verbose" = 1 ] || [ "$count" -le 8 ]; then
			line+=" — $(paste -sd' ' <<<"$names")"
		else
			line+=" — $(head -8 <<<"$names" | paste -sd' ') …"
		fi
	fi
	echo "$line"
	if [ "$verbose" = 1 ]; then
		while read -r n; do
			[ -n "$n" ] || continue
			echo "#   $n  (${HASH[$n]:-forced by ${FORCE[$n]}})"
		done <<<"$names"
	fi
done
nohash=()
for n in "${forced[@]}"; do
	if [ -n "${AFTERSTEP[$n]:-}" ]; then
		echo "# forced, the 10_bootstrap step rewrote its file: $n"
	else
		nohash+=("$n")
	fi
done
[ ${#nohash[@]} -gt 0 ] &&
	echo "# forced, no hash sees the input: ${nohash[*]}"
echo "# continue from $earliest ($why)"
notes

cmds=()
vars="KDOS_MAKE_BINHOST=1${make_vars[*]:+ ${make_vars[*]}}"
if [ ${#STEP[@]} -gt 0 ]; then
	steps=
	for s in 000_file_system.sh 120_kpkg.sh 130_kinstall.sh; do
		[ -n "${STEP[$s]:-}" ] && steps+="${steps:+,}10_bootstrap:$s"
	done
	cmds+=("make build $vars BUILD_ARGS=\"--phases 10_bootstrap --steps $steps\"")
fi
args="--continue-from $earliest"
[ ${#forced[@]} -gt 0 ] && args+=" --rebuild $(IFS=,; echo "${forced[*]}")"
cmds+=("make build $vars${last_vars[*]:+ ${last_vars[*]}} BUILD_ARGS=\"$args\"")
printf '%s\n' "${cmds[@]}"
