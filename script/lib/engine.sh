#!/bin/bash
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   script/lib/engine.sh — which container engine runs KDOS's containers
# ---------------------------------
#
# The Makefile, ports/fetch and the testing scripts all start containers, and
# every one of them asks here which engine to use and how it runs, so they
# cannot disagree. Run it, or source it for the kdos_engine_* functions.
#
#   engine.sh            the engine: $KDOS_ENGINE when set, else a real docker
#                        whose daemon answers, else podman
#   engine.sh rootless   1 when that engine runs rootless, else 0
#   engine.sh cpu        1 when --cpus and --cpu-shares take effect, else 0
#   engine.sh user       the arguments that run a container as the caller
#   engine.sh kvm        the arguments that hand a container /dev/kvm
#
# It exits 1, saying so on stderr, when there is no engine at all.
#
# A `docker` THAT IS PODMAN'S SHIM IS PODMAN. Its `docker --version` names
# podman, it has no daemon, and `docker info` answers podman's fields, not
# docker's; reading it as docker would take a rootless podman for a rootful
# docker and hand every file the build writes to a subordinate uid.

# kdos_engine_flavor <engine> — docker or podman: what the command really is.
kdos_engine_flavor() {
    case $("$1" --version 2>/dev/null) in
        *[Pp]odman*) echo podman ;;
        *) echo docker ;;
    esac
}

# kdos_engine — the engine to use. A docker command whose daemon does not
# answer (not running, or a user outside the docker group) is passed over for
# podman, and chosen only when there is no podman, so the run fails with
# docker's own message rather than this one.
kdos_engine() {
    if [ -n "${KDOS_ENGINE:-}" ]; then
        command -v "$KDOS_ENGINE" >/dev/null 2>&1 || {
            echo "engine.sh: KDOS_ENGINE=$KDOS_ENGINE is not a command on PATH" >&2
            return 1
        }
        printf '%s\n' "$KDOS_ENGINE"
        return 0
    fi
    if command -v docker >/dev/null 2>&1 &&
        [ "$(kdos_engine_flavor docker)" = docker ] &&
        docker version --format '{{.Server.Version}}' >/dev/null 2>&1; then
        echo docker
    elif command -v podman >/dev/null 2>&1; then
        echo podman
    elif command -v docker >/dev/null 2>&1; then
        echo docker
    else
        echo "engine.sh: no container engine — install docker or podman, or name one with KDOS_ENGINE" >&2
        return 1
    fi
}

# kdos_engine_rootless [engine] — 1 when the engine's containers run in a user
# namespace owned by the caller: container root is the caller, and any other
# container uid is one of the caller's subordinate ids.
kdos_engine_rootless() {
    local e=${1:-} out
    [ -n "$e" ] || e=$(kdos_engine) || return 1
    if [ "$(kdos_engine_flavor "$e")" = podman ]; then
        out=$("$e" info --format '{{.Host.Security.Rootless}}' 2>/dev/null)
        [ "$out" = true ] && echo 1 || echo 0
    else
        out=$("$e" info --format '{{range .SecurityOptions}}{{.}} {{end}}' 2>/dev/null)
        case " $out" in *" name=rootless"*) echo 1 ;; *) echo 0 ;; esac
    fi
}

# kdos_engine_cpu [engine] — 1 when the engine can weight and cap a
# container's CPU. A rootless engine can only when the cgroup v2 cpu
# controller is delegated to the user's slice, and a --cpus or --cpu-shares it
# cannot apply fails the container's start.
kdos_engine_cpu() {
    local e=${1:-} out
    [ -n "$e" ] || e=$(kdos_engine) || return 1
    if [ "$(kdos_engine_flavor "$e")" = podman ]; then
        out=$("$e" info --format '{{.Host.Security.Rootless}} {{range .Host.CgroupControllers}}{{.}} {{end}}' 2>/dev/null)
        case "$out " in
            false*) echo 1 ;;
            *" cpu "*) echo 1 ;;
            *) echo 0 ;;
        esac
    else
        out=$("$e" info --format '{{.CPUShares}} {{.CPUCfsQuota}}' 2>/dev/null)
        [ "$out" = "true true" ] && echo 1 || echo 0
    fi
}

# kdos_engine_user [engine] — run as the caller, so what the container writes
# into a bind mount is the caller's. Rootful, that is the caller's uid and gid.
# Rootless podman maps the caller's uid to itself inside (keep-id); a plain
# --user there would be a subordinate uid on the host. Rootless docker has no
# keep-id, and its container root already is the caller.
kdos_engine_user() {
    local e=${1:-}
    [ -n "$e" ] || e=$(kdos_engine) || return 1
    if [ "$(kdos_engine_rootless "$e")" = 0 ]; then
        echo "--user $(id -u):$(id -g)"
    elif [ "$(kdos_engine_flavor "$e")" = podman ]; then
        echo "--userns=keep-id"
    fi
}

# kdos_engine_kvm [engine] — /dev/kvm for the rig. A rootless container drops
# the caller's supplementary groups, so a /dev/kvm the caller reaches through
# the kvm group is refused inside; podman keeps them with keep-groups, which
# its crun runtime honours and runc does not. A /dev/kvm whose ACL names the
# caller works either way.
kdos_engine_kvm() {
    local e=${1:-}
    [ -n "$e" ] || e=$(kdos_engine) || return 1
    if [ "$(kdos_engine_flavor "$e")" = podman ] && [ "$(kdos_engine_rootless "$e")" = 1 ]; then
        echo "--device /dev/kvm --group-add keep-groups"
    else
        echo "--device /dev/kvm"
    fi
}

if [ "${BASH_SOURCE[0]}" = "$0" ]; then
    case ${1:-} in
        '') kdos_engine ;;
        rootless) kdos_engine_rootless ;;
        cpu) kdos_engine_cpu ;;
        user) kdos_engine_user ;;
        kvm) kdos_engine_kvm ;;
        *) echo "usage: engine.sh [rootless|cpu|user|kvm]" >&2; exit 2 ;;
    esac
fi
