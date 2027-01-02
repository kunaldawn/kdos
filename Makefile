# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   KD's Homebrew Linux Distro
# ---------------------------------

all: build

# `make help` lists every target that carries a `## ` description on its rule
# line, in file order. A target without one does not appear.
help: ## list every target
	@awk -F':.*## ' '/^[a-zA-Z0-9_-]+:.*## /{printf "  %-18s %s\n", $$1, $$2}' $(MAKEFILE_LIST)

# Extra flags for the orchestrator, e.g.
#   make build BUILD_ARGS="--restore 20_selfhost"
#   make build BUILD_ARGS=--fresh
#   make build BUILD_ARGS=--snapshot
BUILD_ARGS ?=

# WHAT SIZE A VM COMES UP AT, for every run target and for testing/qemu-hw.
#
# 1920x1080 rather than QEMU's own 1280x800 default for virtio-gpu: Plasma
# sizes its panel, Kickoff and its windows from the screen, so a run at
# QEMU's default shows a layout no 1080p panel does. It is the preferred mode
# the guest is told about through EDID, so KWin and the greeter pick it
# without being configured.
#
#   make run KDOS_RES=2560x1440
KDOS_RES ?= 1920x1080
KDOS_XRES = $(word 1,$(subst x, ,$(KDOS_RES)))
KDOS_YRES = $(word 2,$(subst x, ,$(KDOS_RES)))

# The virtual machine's disk. kinstall refuses a disk smaller than the install
# size plus 768 MiB, and lays out the two A/B system slots only on a disk that
# holds two slots of 1.5 times the install each, the swap and a 4 GiB home:
# about 149 GiB for an install of 46.5 GiB. Below that the installed system gets
# one slot and an update cannot be rolled back, so a smaller disk never
# exercises A/B. A qcow2 is sparse and takes on the host only what the guest
# writes.
#
#   make cleandisk KDOS_DISK=256G
KDOS_DISK ?= 192G

# Every port's sources from the archive, the cache or upstream, verified
# against the recipe. `make build` downloads no source, only the builder
# image's packages when that image is first built, so run this once after a
# clone and after any recipe change. fetch-check is offline and exits 1 naming
# each archived source missing or corrupt. FETCH_JOBS=N works on N ports at once;
# 8 by default here, where the whole tree is walked, and 1 for ports/fetch run
# on its own.
FETCH_JOBS ?= 8

fetch: ## download every source a recipe names (networked)
	FETCH_JOBS=$(FETCH_JOBS) bash ports/fetch

fetch-check: ## offline: which archived sources are missing or corrupt
	FETCH_JOBS=$(FETCH_JOBS) bash ports/fetch --check

# The source archive and the system release, through ports/publish. The
# archive is the numbered pre-releases sources-1, sources-2, …, and the volume
# of each shelf is the second field of its line in ports/shelves; publish-plan
# gives a volume to every shelf without one, and publish-retire deletes the
# emptied src-<shelf> releases of the older one-release-per-shelf layout.
# Uploading needs the token in ~/.config/kdos/sources-token (mode 600) or
# KDOS_SOURCES_TOKEN; -dry, -check, -plan and -orphans need none. PORTS
# narrows publish, publish-dry and publish-rehome to those ports;
# PUBLISH_ARGS reaches any of them unchanged (--dry-run makes publish-plan,
# publish-rehome and publish-retire report only). TAG names the system tag
# for freeze and the release targets. `make release` refuses a release whose
# binhost or slot image is missing, or whose binhost is not the tag's;
# PUBLISH_ARGS=--no-binhost or --no-image releases without that lane,
# --sdk <path> adds the SDK image beside the ISO, --volumes <dir> the
# application volumes and --full-iso <path> the full offline ISO in parts, the
# two KDOS_ISO_OFFLINE=1 writes. audit-release checks a published release as a
# visitor reaches it, with no token.
#   make publish-dry
#   make publish PORTS="zstd lz4"
#   make publish-check PUBLISH_ARGS=--all
#   make publish-retire PUBLISH_ARGS=--dry-run
#   make release-check TAG=v0.3
#   make release TAG=v0.3 PUBLISH_ARGS="--sdk build/sdk/kdos-sdk-v0.3.tar.xz"
#   make release TAG=v0.4 PUBLISH_ARGS="--volumes build/iso-build/volumes \
#       --full-iso build/iso-build/kdos-full.iso"
#   make audit-release TAG=v0.4
PORTS ?=
PUBLISH_ARGS ?=
TAG ?=

publish: ## upload unarchived sources new against upstream (or unindexed); PUBLISH_ARGS=--all for every one
	bash ports/publish $(PUBLISH_ARGS) $(PORTS)

publish-dry: ## offline: what publish would upload, and where
	bash ports/publish --dry-run $(PUBLISH_ARGS) $(PORTS)

publish-check: ## which sources the archive lacks (anonymous, no token)
	bash ports/publish --check $(PUBLISH_ARGS) $(PORTS)

publish-plan: ## offline: give every shelf without a volume one, in ports/shelves
	bash ports/publish --plan $(PUBLISH_ARGS)

publish-describe: ## rewrite every archive release's title and notes from the index
	bash ports/publish --describe $(PUBLISH_ARGS)

publish-rehome: ## move archived files into their shelf's volume; run before and after pushing
	bash ports/publish --rehome $(PUBLISH_ARGS) $(PORTS)

publish-retire: ## delete every emptied legacy src-<shelf> release and its tag
	bash ports/publish --retire $(PUBLISH_ARGS)

publish-orphans: ## list index entries no recipe names any more
	bash ports/publish --orphans $(PUBLISH_ARGS)

need-tag:
	@test -n "$(TAG)" || { echo "ERROR: name the system tag, e.g. TAG=v0.3"; exit 1; }

freeze: need-tag ## attach sources.sha256 for TAG to its release
	bash ports/publish --freeze $(TAG) $(PUBLISH_ARGS)

release: need-tag ## create or update TAG's system release as a draft
	bash ports/publish --release $(TAG) $(PUBLISH_ARGS)

release-publish: need-tag ## make TAG's system release public and Latest
	bash ports/publish --release $(TAG) --publish $(PUBLISH_ARGS)

audit-release: need-tag ## check that published release TAG is Latest, at its tag and downloadable; no token
	bash ports/publish --audit $(TAG)

# Whether this checkout and its build are release TAG, item by item, every
# failure named: the tag on a clean HEAD, os-release, ports/RELEASE, the
# binhost gate and the image lane, the keys, secdb's age, the ISO's size and
# the v0.4 client's test. Uploads nothing; see script/release-check.sh.
release-check: need-tag ## check that the tree and build/ are release TAG, before make release
	KDOS_ISO_MAX=$(KDOS_ISO_MAX) bash script/release-check.sh $(TAG)

# Checks every port (or PORTUP_ARGS's own selection) for a newer upstream
# release. Needs network, curl and git (tags are read with ls-remote); never
# runs version control on the tree. See docs/kdos/05-developer/writing-ports.md
# "Checking for new versions", e.g. make updates PORTUP_ARGS="--check curl"
# --check exits 1 BY DESIGN when it finds an update, so a plain `make updates
# PORTUP_ARGS="--check zlib"` would otherwise print "Error 1" for a check
# that worked perfectly. 2 is the tool's own "unrecoverable" status (a revert
# itself failed) and anything else is a crash — both of those still have to
# fail the target.
updates: ## check ports for newer upstream releases (networked)
	@ports/update $(PORTUP_ARGS); rc=$$?; [ $$rc -le 1 ] || exit $$rc

# Rewriting the ISO while a VM boots from it corrupts that VM: QEMU reads the
# image lazily, so every block the guest has not cached yet turns into an I/O
# error (bash reports it as "<binary>: I/O error" on the next exec). Refuse,
# unless the developer insists.
check-iso-free:
	@if [ -f build/iso-build/kdos.iso ] && command -v fuser >/dev/null 2>&1 && \
	    fuser build/iso-build/kdos.iso >/dev/null 2>&1; then \
		echo "ERROR: build/iso-build/kdos.iso is open by another process — a running VM?"; \
		echo "       Rebuilding it now would give that guest I/O errors on anything it"; \
		echo "       has not already cached. Shut the VM down first, or override with:"; \
		echo "           make build ALLOW_ISO_IN_USE=1"; \
		test -n "$(ALLOW_ISO_IN_USE)" || exit 1; \
	fi

# A TTY is asked for only when stdin is one: without it the engine refuses
# `-it` with "cannot attach stdin to a TTY-enabled container". With `-it` the
# container's stdout is a terminal even when make's is a file, so kdosbuild
# draws its TUI into it; a log or a CI run gets plain lines with no terminal
# on stdin (`make build </dev/null >build.log`) or with BUILD_ARGS=--plain.
ENGINE_TTY := $(shell test -t 0 && echo -it)

# THE CONTAINER ENGINE AND THE BUILDER IMAGE.
#
# KDOS_ENGINE is docker or podman; unset, script/lib/engine.sh picks a real
# docker whose daemon answers, else podman. Each value below is asked of the
# engine once, by the first target that uses it, so a target that starts no
# container never asks.
#
# UNDER A ROOTLESS ENGINE container root is the caller, so HOST_UID is passed
# empty and kdosbuild.sh hands nothing back: a chown to the caller's uid
# inside would land on a subordinate uid outside. --cpu-shares and --cpus go
# only to an engine that can apply them; a rootless one can when the cgroup
# cpu controller is delegated to the user, and fails the start when it is not.
#
# KDOS_BUILDER is the image make build runs in. kdos, the default, is the
# KDOS SDK that ports/sdk.idx pins, localhost/kdos-sdk:<tag>, which make
# sdk-pull fetches the first time the engine does not hold it; KDOS_SDK names
# another loaded one (make sdk-load). alpine is os-dev, built from the
# Dockerfile on Alpine, which trusts no KDOS binary: the bootstrap where no
# SDK image exists, and the other half of a reproducibility cross-check. A
# tree whose ports/sdk.idx pins nothing builds in os-dev and says so. Every
# run passes --pull=never, so a missing image is an error and never a pull
# from a public registry, e.g.
#   make build KDOS_ENGINE=podman
#   make build KDOS_BUILDER=alpine
KDOS_ENGINE ?= $(eval KDOS_ENGINE := $$(shell script/lib/engine.sh))$(KDOS_ENGINE)
kdos_rootless = $(eval kdos_rootless := $$(shell KDOS_ENGINE='$(KDOS_ENGINE)' script/lib/engine.sh rootless))$(kdos_rootless)
kdos_cpu = $(eval kdos_cpu := $$(shell KDOS_ENGINE='$(KDOS_ENGINE)' script/lib/engine.sh cpu))$(kdos_cpu)
kdos_kvm = $(eval kdos_kvm := $$(shell KDOS_ENGINE='$(KDOS_ENGINE)' script/lib/engine.sh kvm))$(kdos_kvm)
KDOS_BUILDER ?= kdos
KDOS_SDK ?= $(eval KDOS_SDK := $$(shell script/lib/sdk.sh ref 2>/dev/null))$(KDOS_SDK)
kdos_builder = $(if $(filter kdos,$(KDOS_BUILDER)),$(if $(KDOS_SDK),kdos,alpine),$(KDOS_BUILDER))
kdos_builder_image = $(if $(filter kdos,$(kdos_builder)),$(KDOS_SDK),os-dev)

# HOW MUCH OF THE HOST THE BUILD TAKES. --cpu-shares is a weight, not a cap:
# an idle host gives the build every thread. Under contention the weight
# counts only against other containers and services; on a systemd cgroup-v2
# host the container sits under system.slice, which splits the CPU evenly
# with the user session. KDOS_JOBS, when set, is the job count every phase
# uses (make, cmake --build, cargo) and also becomes a --cpus cap, clamped to
# the host because docker refuses a --cpus above it, so cargo and go, which
# size themselves from the cgroup's cpu.max, follow it too; ninja is handed
# -jN by script/bin/ninja. Unset, the
# job count is computed inside the build by script/env/common.env, e.g.
#   make build KDOS_JOBS=6
KDOS_CPU_SHARES ?= 256

# The compiler cache for CMake ports inside the chroot, kept in build/ccache.
# A hit is byte-identical to a compile; 0 turns it off.
KDOS_CCACHE ?= 1

# The package store in build/pkgstore: 1 installs a port whose inputs match a
# stored package instead of building it, check builds it anyway and logs any
# difference, 0 (the default) is off. KDOS_PKG_STORE_MAX caps its size.
KDOS_PKG_STORE ?= 0
KDOS_PKG_STORE_MAX ?= 60G

# What the ISO carries: base (the default) is ports/base and its closure, made
# from an overlay over build/fs that 70_image/017_stage.sh trims, every other
# package left to the binhost; full is every package build/fs holds, the
# medium for an offline machine or the rig.
KDOS_IMAGE ?= base

# The release size gate: 70_image/110_iso.sh fails a base image whose ISO is
# larger than KDOS_ISO_MAX bytes (2,040 MiB, one GitHub release asset with
# 8 MiB to spare under GitHub's 2 GiB) and prints the image ledger's top
# twenty. KDOS_ISO_GATE=0 is a developer image that may pass it; a
# KDOS_IMAGE=full image is never held to it. A KDOS_ISO_SOURCES=1 image, a
# developer stick with every source, is written as
# build/iso-build/kdos-sources.iso and KDOS_ISO_MAX does not apply to it:
# KDOS_ISO_SOURCES_MAX is its own limit in bytes for a base and a full image
# alike, 0 (the default) for none.
KDOS_ISO_MAX ?= 2139095040
KDOS_ISO_GATE ?= 1
KDOS_ISO_SOURCES_MAX ?= 0

# The offline media, 70_image/112_offline.sh: the finished live ISO with the
# binhost on it (build/iso-build/kdos-full.iso) and the binhost as volumes for
# a FAT stick (build/iso-build/volumes). 1 writes both, `iso` or `volumes` one
# of them, 0 (the default) none. Both are made of build/binhost, and the ISO
# of kdos.iso, which a KDOS_ISO_SOURCES=1 build does not write.
KDOS_ISO_OFFLINE ?= 0

# The squashfs block size of system.sfs, 4K to 1M; empty is 110_iso.sh's 1M.
# KDOS_ISO_COMP, the codec, is passed through the same way and its default is
# 110_iso.sh's.
KDOS_ISO_BLOCK ?=

# The release this image is: empty takes the one release tag on HEAD, a tag
# named `v<digit>…` (`v0.2`, `v0.2.1`); the archive tags `ports/publish` makes
# (`sources-N`, `src-*`, `packs-*`) never name a release. HEAD with several
# release tags needs KDOS_GIT_TAG=<one of them>, which must be a release tag
# on HEAD and a name `ports/publish --release` accepts, and KDOS_GIT_TAG=none
# builds a tagged commit as an unreleased one. A clean checkout's image writes
# the release as `version` into /ports/TREE and into build/binhost's index,
# the name `kdos update` finds the release's binhost by; publish refuses an
# ISO that names another release.
KDOS_GIT_TAG ?=
kdos_head_tags = $(shell git tag --points-at HEAD --list 'v[0-9]*' 2>/dev/null)
kdos_tag = $(if $(filter none,$(KDOS_GIT_TAG)),,$(if $(KDOS_GIT_TAG),$(KDOS_GIT_TAG),$(kdos_head_tags)))

# A RELEASE IS BUILT WITH ITS BINHOST, every run of it: on a release/* branch,
# or with a release tag on HEAD, a build without KDOS_MAKE_BINHOST=1 is
# refused. Such a run keeps none of the packages it builds, so the next run
# with the flag indexes the older files left in build/binhost and
# 70_image/010_binhost.sh fails it as stale. KDOS_NO_BINHOST=<reason> lets one
# run through, and the reason is printed with the build; a blank one is no
# reason and is refused.
kdos_branch = $(shell git symbolic-ref --short -q HEAD 2>/dev/null)

check-binhost-flag:
	@[ "$(KDOS_MAKE_BINHOST)" != 1 ] || exit 0; \
	case '$(kdos_branch)' in release/*) w='the branch $(kdos_branch)' ;; *) w= ;; esac; \
	t='$(kdos_tag)'; [ -n "$$w" ] || [ -z "$$t" ] || w="the release tag $$t on HEAD"; \
	[ -n "$$w" ] || exit 0; \
	if [ -n "$$(printf '%s' "$$KDOS_NO_BINHOST" | tr -d '[:space:]')" ]; then \
		printf 'Building %s without KDOS_MAKE_BINHOST=1: %s\n' "$$w" "$$KDOS_NO_BINHOST"; \
	else \
		echo "ERROR: $$w builds a release, and a release build keeps its packages:" >&2; \
		echo "       make build KDOS_MAKE_BINHOST=1 ..., or KDOS_NO_BINHOST='<reason>' for this run" >&2; \
		exit 1; \
	fi

build: check-iso-free check-binhost-flag ## build everything in the container (BUILD_ARGS narrows it)
	@case "$(KDOS_IMAGE)" in base|full) ;; *) echo "KDOS_IMAGE must be base or full, got '$(KDOS_IMAGE)'" >&2; exit 1;; esac
	@case "$(KDOS_JOBS)" in *[!0-9]*|0*) echo "KDOS_JOBS must be a positive integer, got '$(KDOS_JOBS)'" >&2; exit 1;; esac
	@case "$(KDOS_ISO_GATE)" in 0|1) ;; *) echo "KDOS_ISO_GATE must be 0 or 1, got '$(KDOS_ISO_GATE)'" >&2; exit 1;; esac
	@case "$(KDOS_ISO_MAX)" in ''|*[!0-9]*|0*) echo "KDOS_ISO_MAX must be a positive number of bytes, got '$(KDOS_ISO_MAX)'" >&2; exit 1;; esac
	@case "$(KDOS_ISO_SOURCES_MAX)" in 0) ;; ''|*[!0-9]*|0*) echo "KDOS_ISO_SOURCES_MAX must be 0 or a positive number of bytes, got '$(KDOS_ISO_SOURCES_MAX)'" >&2; exit 1;; esac
	@case "$(KDOS_ISO_OFFLINE)" in 0) ;; 1|iso|volumes) [ "$(KDOS_ISO_SOURCES)" != 1 ] || { echo "KDOS_ISO_OFFLINE is made from the live ISO, which KDOS_ISO_SOURCES=1 does not write: build them in two runs" >&2; exit 1; } ;; *) echo "KDOS_ISO_OFFLINE must be 0, 1, iso or volumes, got '$(KDOS_ISO_OFFLINE)'" >&2; exit 1;; esac
	@set -- $(kdos_tag); [ $$# -le 1 ] || { echo "HEAD carries several release tags ($(kdos_tag)): name the release with KDOS_GIT_TAG=<tag>, or KDOS_GIT_TAG=none for none" >&2; exit 1; }
	@t='$(kdos_tag)'; [ -z "$$t" ] || case " $(kdos_head_tags) " in *" $$t "*) ;; *) echo "KDOS_GIT_TAG=$$t is not a release tag (v<digit>…) on HEAD" >&2; exit 1;; esac
	@t='$(kdos_tag)'; [ -z "$$t" ] || printf '%s\n' "$$t" | grep -Eqx '[A-Za-z0-9_+~][A-Za-z0-9._+~-]{0,39}' || { echo "tag '$$t' cannot name a release: letters, digits and . _ + ~ - only, not first . or -, at most 40" >&2; exit 1; }
	@case "$(KDOS_BUILDER)" in kdos|alpine) ;; *) echo "KDOS_BUILDER must be kdos or alpine, got '$(KDOS_BUILDER)'" >&2; exit 1;; esac
	@test -n "$(KDOS_ENGINE)" || { echo "no container engine: install docker or podman, or name one with KDOS_ENGINE" >&2; exit 1; }
	mkdir -p build
ifeq ($(kdos_builder),alpine)
ifeq ($(KDOS_BUILDER),kdos)
	@script/lib/sdk.sh ref >/dev/null
	@echo "==> ports/sdk.idx pins no KDOS SDK image: building in the Alpine builder os-dev (KDOS_BUILDER=alpine)"
endif
	$(KDOS_ENGINE) build -t os-dev .
else
	@KDOS_ENGINE=$(KDOS_ENGINE) KDOS_SDK=$(KDOS_SDK) script/lib/sdk.sh ensure
endif
	$(KDOS_ENGINE) run --pull=never --network none \
		$(if $(filter 1,$(kdos_cpu)),--cpu-shares=$(KDOS_CPU_SHARES) $(if $(KDOS_JOBS),--cpus=$$(n=$$(nproc); j=$(KDOS_JOBS); [ $$j -lt $$n ] && echo $$j || echo $$n))) \
		--rm --privileged \
		$(if $(filter 1,$(kdos_rootless)),-e HOST_UID= -e HOST_GID=,-e HOST_UID=$$(id -u) -e HOST_GID=$$(id -g)) \
		-e KDOS_JOBS="$(KDOS_JOBS)" \
		-e KDOS_GIT_COMMIT="$$(git rev-parse --short=12 HEAD 2>/dev/null)" \
		-e KDOS_GIT_DIRTY="$$(test -n "$$(git status --porcelain 2>/dev/null)" && echo 1 || echo 0)" \
		-e KDOS_GIT_DATE="$$(git log -1 --format=%cs 2>/dev/null)" \
		-e KDOS_GIT_TIME="$$(git log -1 --format=%ct 2>/dev/null)" \
		-e KDOS_GIT_TAG="$(kdos_tag)" \
		-e KDOS_ISO_SOURCES="$(KDOS_ISO_SOURCES)" \
		-e KDOS_ISO_OFFLINE="$(KDOS_ISO_OFFLINE)" \
		-e KDOS_PACK_KDOS="$(KDOS_PACK_KDOS)" \
		-e KDOS_MAKE_BINHOST="$(KDOS_MAKE_BINHOST)" \
		-e KDOS_SDK_IMAGE="$(KDOS_SDK_IMAGE)" \
		-e KDOS_ISO_COMP="$(KDOS_ISO_COMP)" \
		-e KDOS_ISO_BLOCK="$(KDOS_ISO_BLOCK)" \
		-e KDOS_ISO_MAX="$(KDOS_ISO_MAX)" \
		-e KDOS_ISO_GATE="$(KDOS_ISO_GATE)" \
		-e KDOS_ISO_SOURCES_MAX="$(KDOS_ISO_SOURCES_MAX)" \
		-e KDOS_IMAGE="$(KDOS_IMAGE)" \
		-e KDOS_CCACHE="$(KDOS_CCACHE)" \
		-e KDOS_PKG_STORE="$(KDOS_PKG_STORE)" \
		-e KDOS_PKG_STORE_MAX="$(KDOS_PKG_STORE_MAX)" \
		-v $$(pwd)/build:/workspace/build \
		-v $$(pwd)/src:/workspace/src:ro \
		-v $$(pwd)/fs:/workspace/fs:ro \
		-v $$(pwd)/script:/workspace/script:ro \
		-v $$(pwd)/ports:/workspace/ports:ro \
		-v $$(pwd)/docs:/workspace/docs:ro \
		-v $$(pwd)/testing:/workspace/testing:ro \
		-v $$(pwd)/Makefile:/workspace/Makefile:ro \
		-v $$(pwd)/Dockerfile:/workspace/Dockerfile:ro \
		-v $$(pwd)/LICENSE:/workspace/LICENSE:ro \
		$(ENGINE_TTY) $(kdos_builder_image) script/kdosbuild.sh $(BUILD_ARGS)

# The KDOS SDK image outside a build. sdk-pull downloads the asset
# ports/sdk.idx pins into build/sdk, deletes it unless it hashes to the pin,
# and loads it; make build runs it by itself when the image is missing.
# sdk-load loads a local archive, SDK_FILE, with no pin to check it against,
# such as one a build of this tree wrote; make build runs in it when KDOS_SDK
# names its ref. sdk-shell opens a root shell in the builder image with the
# checkout at /workspace, read-write: what make build runs in, by hand, e.g.
#   make sdk-load SDK_FILE=build/sdk/kdos-sdk-v0.3.tar.xz
#   make build KDOS_SDK=localhost/kdos-sdk:v0.3
SDK_FILE ?=

sdk-pull: ## download the pinned KDOS SDK image, check it against ports/sdk.idx, load it (networked)
	KDOS_ENGINE=$(KDOS_ENGINE) script/lib/sdk.sh pull

sdk-load: ## load a local KDOS SDK archive, SDK_FILE, into the engine
	@test -n "$(SDK_FILE)" || { echo "ERROR: name the archive, e.g. SDK_FILE=build/sdk/kdos-sdk-v0.3.tar.xz"; exit 1; }
	KDOS_ENGINE=$(KDOS_ENGINE) script/lib/sdk.sh load "$(SDK_FILE)"

sdk-shell: ## a root shell in the builder image, the checkout at /workspace
ifeq ($(kdos_builder),alpine)
ifeq ($(KDOS_BUILDER),kdos)
	@script/lib/sdk.sh ref >/dev/null
endif
	$(KDOS_ENGINE) build -t os-dev .
else
	@KDOS_ENGINE=$(KDOS_ENGINE) KDOS_SDK=$(KDOS_SDK) script/lib/sdk.sh ensure
endif
	$(KDOS_ENGINE) run --pull=never --rm -it --privileged -v "$$PWD:/workspace" -w /workspace $(kdos_builder_image) bash

# The slot image of TAG, for `make release`: script/release-image.sh over the
# image stage 70_image left (build/fs under build/image-upper, with
# build/image-ports' recipe tree), signed with build/keys/kdos-release.key,
# into build/release/TAG/image. It runs as root in the builder image make
# build runs in, chosen the same way (KDOS_ENGINE, KDOS_BUILDER, KDOS_SDK),
# with --privileged so its mount namespace and overlay are allowed, and with
# no --prev: the image is whole, and carries no delta from an earlier
# release. TAG must be a release tag on HEAD, or the image would name a
# release this checkout is not. Under a rootful engine the output and
# build/release are handed back to the caller's uid; under a rootless one
# container root already is the caller. Run it under the engine that built
# build/fs: a tree built rootful is owned by real root, which a rootless
# container sees as nobody's, and `kdos image make` stops at the first file
# only root may read.
release-image: need-tag ## the slot image of TAG into build/release/TAG/image (builder container)
	@case " $(kdos_head_tags) " in *" $(TAG) "*) ;; *) echo "TAG=$(TAG) is not a release tag (v<digit>…) on HEAD" >&2; exit 1;; esac
	@test -s build/keys/kdos-release.key && test -s build/keys/kdos-release.pub || { echo "no release key pair in build/keys" >&2; exit 1; }
	@test -d build/image-upper && test -f build/image-ports/ports/sources.idx || { echo "no image stage in build/ (build/image-upper, build/image-ports): run 70_image from this checkout first" >&2; exit 1; }
	@case "$(KDOS_BUILDER)" in kdos|alpine) ;; *) echo "KDOS_BUILDER must be kdos or alpine, got '$(KDOS_BUILDER)'" >&2; exit 1;; esac
	@test -n "$(KDOS_ENGINE)" || { echo "no container engine: install docker or podman, or name one with KDOS_ENGINE" >&2; exit 1; }
ifeq ($(kdos_builder),alpine)
ifeq ($(KDOS_BUILDER),kdos)
	@script/lib/sdk.sh ref >/dev/null
	@echo "==> ports/sdk.idx pins no KDOS SDK image: imaging in the Alpine builder os-dev (KDOS_BUILDER=alpine)"
endif
	$(KDOS_ENGINE) build -t os-dev .
else
	@KDOS_ENGINE=$(KDOS_ENGINE) KDOS_SDK=$(KDOS_SDK) script/lib/sdk.sh ensure
endif
	$(KDOS_ENGINE) run --pull=never --rm --privileged --network none \
		-v $$(pwd)/build:/workspace/build \
		-v $$(pwd)/src:/workspace/src:ro \
		-v $$(pwd)/script:/workspace/script:ro \
		$(kdos_builder_image) bash script/release-image.sh --root build/fs --upper build/image-upper \
			--ports build/image-ports --out build/release/$(TAG)/image \
			--key build/keys/kdos-release.key --version $(TAG)
	$(if $(filter 1,$(kdos_rootless)),,$(KDOS_ENGINE) run --pull=never --rm --network none -v $$(pwd)/build:/workspace/build \
		$(kdos_builder_image) sh -c "chown $$(id -u):$$(id -g) build/release && chown -R $$(id -u):$$(id -g) build/release/$(TAG)")

snapshots: ## list the phase snapshots
	script/kdosbuild.sh --list

run: ## boot the ISO in QEMU (software graphics); creates a sparse 192G build/kdos.qcow2 if missing
	test -f build/iso-build/kdos.iso || { echo "ERROR: ISO not found at build/iso-build/kdos.iso — run 'make build' first"; exit 1; }
	test -r /usr/share/ovmf/OVMF.fd || { echo "ERROR: OVMF firmware not found at /usr/share/ovmf/OVMF.fd — install ovmf (debian: ovmf, arch: edk2-ovmf)"; exit 1; }
	test -c /dev/kvm 2>/dev/null || { echo "WARNING: /dev/kvm not found — QEMU will run without KVM (very slow)"; }
	test -f build/kdos.qcow2 || qemu-img create -f qcow2 build/kdos.qcow2 $(KDOS_DISK)
	qemu-system-x86_64 -enable-kvm -cpu host -smp $$(nproc) -m 4G -bios /usr/share/ovmf/OVMF.fd -cdrom build/iso-build/kdos.iso -serial stdio -drive file=build/kdos.qcow2,format=qcow2 -usb -device usb-tablet -vga none -device virtio-vga,xres=$(KDOS_XRES),yres=$(KDOS_YRES) -display gtk $$(testing/qemu-audio.sh) -netdev user,id=net0 -device virtio-net-pci,netdev=net0

rundisk: ## boot the installed disk image build/kdos.qcow2
	test -r /usr/share/ovmf/OVMF.fd || { echo "ERROR: OVMF firmware not found at /usr/share/ovmf/OVMF.fd"; exit 1; }
	test -c /dev/kvm 2>/dev/null || { echo "WARNING: /dev/kvm not found — QEMU will run without KVM (very slow)"; }
	test -f build/kdos.qcow2 || { echo "ERROR: disk image not found at build/kdos.qcow2 — run 'make run' first to create it"; exit 1; }
	qemu-system-x86_64 -enable-kvm -cpu host -smp $$(nproc) -m 4G -bios /usr/share/ovmf/OVMF.fd -serial stdio -drive file=build/kdos.qcow2,format=qcow2 -vga none -device virtio-vga,xres=$(KDOS_XRES),yres=$(KDOS_YRES) -display gtk $$(testing/qemu-audio.sh) -netdev user,id=net0 -device virtio-net-pci,netdev=net0

debug-boot: ## boot the kernel and initramfs directly, serial console
	test -f build/fs/boot/vmlinuz-kdos || { echo "ERROR: kernel not found at build/fs/boot/vmlinuz-kdos — run 'make build' first"; exit 1; }
	test -f build/iso-build/kdos.iso || { echo "ERROR: ISO not found at build/iso-build/kdos.iso — run 'make build' first"; exit 1; }
	qemu-system-x86_64 -smp $$(nproc) -m 4G -serial stdio \
		-kernel build/fs/boot/vmlinuz-kdos \
		-initrd build/fs/boot/initramfs.cpio.gz \
		-cdrom build/iso-build/kdos.iso \
		-append "root=/dev/ram0 rw console=tty0 console=ttyS0 quiet loglevel=3"

# HW-accelerated run via a containerized QEMU 10 (virgl+blob on the host GPU).
# `run`/`rundisk` above use the host's QEMU with software GL, which needs neither
# blob nor virgl support; these render KWin on the real GPU. GPU and
# display flags (including gl=es — gl=on blanks the window) live in
# testing/qemu-hw/run.sh. Needs Docker + NVIDIA Container Toolkit.
run-hw: check-hw ## boot the ISO with GPU acceleration (containerised QEMU)
	KDOS_RES=$(KDOS_RES) KDOS_DISK=$(KDOS_DISK) testing/qemu-hw/run.sh iso

rundisk-hw: check-hw ## boot the disk image with GPU acceleration
	KDOS_RES=$(KDOS_RES) testing/qemu-hw/run.sh disk

check-hw:
	command -v docker >/dev/null || { echo "ERROR: docker not found — run-hw needs Docker + NVIDIA Container Toolkit"; exit 1; }
	docker info 2>/dev/null | grep -q ' nvidia' || { echo "WARNING: docker has no 'nvidia' runtime — virgl will fall back to software or fail"; }
	test -c /dev/udmabuf || { echo "WARNING: /dev/udmabuf not found — blob resources unavailable, KWin will blank"; }

cleandisk: ## recreate an empty build/kdos.qcow2, sparse, 192G unless KDOS_DISK says otherwise
	qemu-img create -f qcow2 build/kdos.qcow2 $(KDOS_DISK)

# Wipe the build tree but keep build/snapshots, so a phase can still be
# restored, and build/ccache and build/pkgstore, whose contents stay valid for
# the next build. build/.snap-lineage goes with the tree it indexes, so the
# next snapshot is full.
#
# build/keys and build/binhost-key survive BOTH of these: a key is not a build
# artefact. Every image built beside kdos-release.key trusts its
# kdos-release.pub, and the key signs each `ports/publish --release`; lose it
# and no later release verifies there. linux-module-signing.pem signs the
# kernel's modules: lose it and the next kernel carries a new certificate, so
# modules from earlier builds load only as tainted. kdos-binhost.key in
# build/binhost-key signs the binhost's index and 010_binhost.sh makes it only
# when it is missing; lose it and the next KDOS_MAKE_BINHOST=1 build signs with
# a new key, which every machine holding the old kdos-binhost.pub refuses.
cleanbuild: ## wipe build/ except snapshots, ccache, pkgstore, keys and binhost-key
	test -d build && find build -mindepth 1 -maxdepth 1 \
		! -name snapshots ! -name keys ! -name binhost-key \
		! -name ccache ! -name pkgstore \
		-exec rm -rf {} + || true

# Removes build/snapshots, build/ccache and build/pkgstore along with everything
# else. Not build/keys or build/binhost-key.
clean: ## wipe build/ except keys and binhost-key
	test -d build && find build -mindepth 1 -maxdepth 1 \
		! -name keys ! -name binhost-key -exec rm -rf {} + || true

# The checks that stand in for a build. check runs the fourteen that need no
# built tree (atspi-selftest is the AT-SPI gate on its fixtures, no ISO;
# aboutcheck is the About-page check's proof, since the check itself reads a
# booted tree; sitecheck is README.md against the pages under site/;
# clicheck is the command-line convention, the completions and their
# options, with its proof), and
# updatecompat, ports/holds-v0.3 against the recipes and every port at v0.4's
# version and release with another recipe against ports/kept-v0.5, then the
# v0.4 client against the release candidate testing/rclanes.sh wrote to
# build/rc; with none it passes when both of those hold, and says that the
# client was not run, so that pass is no evidence about the v0.4 client;
# UPDATECOMPAT_ARGS goes to it, e.g.
#   make updatecompat UPDATECOMPAT_ARGS="--ref ~/v0.4 build/rc0"
# depdrift, debuginfo, unowned, linkcheck and entrycheck read build/fs,
# which is root's, so they are run from a container or as root; netnames
# starts its own container over build/fs. SELFTEST_CC is
# the compiler selftest-asan uses. docscheck, anchorcheck and booknav cover
# both books, docs/kdos and docs/kfs; `make booknav-write` rewrites the
# chapter footers and KDOS from Scratch's contents that booknav checks.
# KFSCHECK_ARGS goes to kfscheck, e.g.
#   make kfscheck KFSCHECK_ARGS="--strict --base origin/main"
# plasmatest is the Qt half of the net and is not part of check: it builds
# KDOS's Qt ports with their QtTest suites, loads their plugins, installs their
# packages and lints their QML, which needs Qt 6, KF6 and Plasma's development
# files. It runs in the development image (testing/devdeps-image.sh plasmatest),
# the KDOS SDK with the tree's own packages of those over it, taken from
# build/binhost (KDOS_DEVDEPS_BINHOST names others), and refuses on any host
# without them. PLASMATEST_ARGS goes to it, e.g.
#   make plasmatest PLASMATEST_ARGS="--selftest"
SELFTEST_CC ?= cc -fsanitize=address,undefined -g
PLASMATEST_ARGS ?=
KFSCHECK_ARGS ?=
UPDATECOMPAT_ARGS ?=

check: preflight selftest docscheck anchorcheck booknav kfscheck sitecheck phaseclosure clicheck defaultscheck xdgcheck lnfcheck aboutcheck atspi-selftest updatecompat ## preflight + selftest + docscheck + anchorcheck + booknav + kfscheck + sitecheck + phaseclosure + clicheck + defaultscheck + xdgcheck + lnfcheck + aboutcheck + atspi-selftest + updatecompat

preflight: ## the build's wiring, minus the build (~2.5 min)
	testing/preflight.sh

selftest: ## the libk* libraries and their consumers (~2.5 min)
	testing/selftest.sh

selftest-asan: ## selftest under AddressSanitizer and UBSan (parsers)
	CC="$(SELFTEST_CC)" testing/selftest.sh

plasmatest: ## the Qt suite: QtTest, plugins, packages, qmllint (development image only)
	testing/plasmatest.sh $(PLASMATEST_ARGS)

docscheck: ## both books: links, prose, page contract, word limits, the wiki skeleton, port counts
	bash testing/docscheck.sh

anchorcheck: ## every #fragment link in both books lands on a heading
	python3 testing/anchorcheck.py

booknav: ## every chapter footer, and KDOS from Scratch's contents, match the order
	python3 testing/booknav.py

booknav-write: ## rewrite the chapter footers and KDOS from Scratch's contents
	python3 testing/booknav.py --write

kfscheck: ## KDOS from Scratch: sidecars, notes, patch headers, data stamp, includes, render
	python3 testing/kfscheck.py $(KFSCHECK_ARGS)

phaseclosure: ## every phase installs exactly the ports its list names
	python3 testing/phaseclosure.py

defaultscheck: ## every KDOS default for a KDE program reads back as testing/fixtures/defaultscheck says
	python3 testing/defaultscheck.py

xdgcheck: ## KDOS's defaults stay in /usr/share/kdos/xdg, out of the administrator's /etc/xdg
	bash testing/xdgcheck.sh

lnfcheck: ## the KDOS global themes and desks hold only what Plasma reads, and their proof
	python3 testing/lnfcheck.py
	python3 testing/lnfcheck.py --self-test

clicheck: ## one command-line convention, and every CLI's verbs and options against its completions, with the proof it can fail
	python3 testing/clicheck.py --self-test
	python3 testing/clicheck.py

aboutcheck: ## the proof that each About-page verdict can fail; the full run needs a booted tree
	bash testing/aboutcheck.sh --selftest

updatecompat: ## ports/holds-v0.3 and ports/kept-v0.5 against the recipes, then the v0.4 update client against build/rc; with no candidate it passes when both hold and proves nothing about the client
	bash testing/updatecompat.sh $(UPDATECOMPAT_ARGS)

depdrift: ## undeclared same-phase link dependencies in build/fs
	python3 testing/depdrift.py

debuginfo: ## fail when build/fs ships more than 1 MiB of DWARF
	python3 testing/debuginfo.py

unowned: ## files in build/fs no package and no fs/ path provides
	python3 testing/unowned.py

linkcheck: ## undeclared NEEDED owners, dead interpreters, mixed OpenSSL in build/fs
	python3 testing/linkcheck.py

entrycheck: ## dangling links, dead Exec=/Icon=, missing udev programs in build/fs
	python3 testing/entrycheck.py

netnames: ## the names build/fs's udev gives network interfaces under fs/etc/udev, in a container
	bash testing/netnames.sh

# KDOS from Scratch, the second book (docs/kfs). `book` renders it into
# build/kfs: html/ one page per section, kfs.pdf and kfs-html.tar.zst; every
# package page is generated from its recipe on each run, so nothing it writes
# is committed. `book-data` rewrites the committed snapshot in docs/kfs/data
# from a built tree's kpkg database and build/snapshots/timings.json, and the
# recipe stamp beside it; run it after a build. `book-stamp` rewrites the
# stamp alone and needs no built tree: run it after any change that stales
# the stamp (a recipe, a kfs.md, a phase list, an included script).
# BUILDFS names that tree and, by default, the pandoc and typst that render
# the book, run through the tree's own loader so the book is made by KDOS's
# own binaries; KFS_PANDOC and KFS_TYPST replace them with any command, e.g.
#   make book BUILDFS=../kdos/build/fs
#   make book KFS_PANDOC=pandoc KFS_TYPST=typst
# KFSGEN_ARGS goes to kfsgen.py: kdos.dev's render passes
# `--kdos-book https://kdos.dev/book/`, so its links into the KDOS book land
# on the site's own copy rather than on GitHub. KFSRENDER_ARGS goes to
# kfsrender.py: kdos.dev's render passes `--home https://kdos.dev/`, a link
# to the homepage in every page's top bar.
BUILDFS ?= build/fs
KFS_LOADER = $(BUILDFS)/usr/lib/libc.so --library-path $(BUILDFS)/usr/lib
KFS_PANDOC ?= $(KFS_LOADER) $(BUILDFS)/usr/bin/pandoc
KFS_TYPST ?= $(KFS_LOADER) $(BUILDFS)/usr/bin/typst

book: ## render KDOS from Scratch: build/kfs/html, kfs.pdf, kfs-html.tar.zst
	python3 script/book/kfsgen.py --out build/kfs/src $(KFSGEN_ARGS)
	python3 script/book/kfsrender.py --pandoc "$(KFS_PANDOC)" --typst "$(KFS_TYPST)" \
		--src build/kfs/src --out build/kfs --buildfs "$(BUILDFS)" $(KFSRENDER_ARGS)

book-data: ## rewrite docs/kfs/data from BUILDFS's package database and timings
	python3 script/book/make_data.py --buildfs "$(BUILDFS)"

book-stamp: ## rewrite docs/kfs/data/recipes.stamp alone, from the checkout; no built tree
	python3 script/book/make_data.py --stamp-only

# kdos.dev and README.md, one source: the pages under site/ (home.md,
# pages/*.md, news/*.md) and the menu, site/menu.md, dressed by
# site/template.html, site/style.css and site/site.js, with the pictures in
# site/assets. `site` writes README.md and every page into SITE_OUT;
# `sitecheck` writes nothing and exits 1, printing the difference, when
# README.md is not what `site` would write. Both need only Python 3. The
# deployed site adds the two books beside the pages, each wearing the
# site's bar: see .github/workflows/books.yml.
SITE_OUT ?= build/site

site: ## write README.md and kdos.dev's pages (SITE_OUT, build/site) from site/
	python3 script/site/mksite.py --out "$(SITE_OUT)"

sitecheck: ## README.md is what site/ makes
	python3 script/site/mksite.py --check

# The fast loop and the images it and the rig run in. QUICK names the ports
# (comma-separated); QUICK_ARGS goes to the rig after `--`, e.g.
#   make quick QUICK=plasmoid-kdos-privacy QUICK_ARGS="--sleep 3 --shot /kdos/build/shots/x.png"
QUICK ?=
QUICK_ARGS ?=

quick: ## rebuild QUICK's ports and patch them into a booted ISO
	@test -n "$(QUICK)" || { echo "ERROR: name the ports, e.g. QUICK=plasmoid-kdos-privacy"; exit 1; }
	testing/quick.sh $(QUICK) -- $(QUICK_ARGS)

# The booted ISO, checked on the rig; each boots build/iso-build/kdos.iso once.
# session-probe measures the time to the panel and the idle memory
# (testing/session-cost.sh) and then asserts the Plasma session is whole
# (testing/plasma-probe.sh); SESSION_ARGS goes to session-cost.sh (--gl,
# --settle N) and PROBE_ARGS to the probe (--desk dock, --phosphor). shots
# photographs the desktop, Kickoff, KRunner and the Overview into build/shots.
# atspi dumps every KDOS surface's accessibility tree and checks it against
# testing/atspi/goldens; ATSPI_ARGS=--update writes the goldens. atspi-selftest
# needs no ISO: the dump format and the gate, on fixtures, and every surface
# file loaded.
SESSION_ARGS ?=
PROBE_ARGS ?=
ATSPI_ARGS ?=
RIG = $(KDOS_ENGINE) run --pull=never --rm $(kdos_kvm) -v "$$PWD:/kdos" -w /kdos kdos-qemu-py:latest python3 testing/vnc-shot.py --size $(KDOS_RES)

session-probe: ## boot the ISO: time to the panel, idle memory, then the Plasma session probe
	testing/session-cost.sh $(SESSION_ARGS) -- --root-script 'testing/plasma-probe.sh $(PROBE_ARGS)'

shots: ## boot the ISO and photograph the desktop, Kickoff, KRunner and the Overview into build/shots
	mkdir -p build/shots
	$(RIG) --dismiss-picker --shot /kdos/build/shots/desktop.ppm \
		--keys meta_l --sleep 2 --shot /kdos/build/shots/kickoff.ppm --keys esc --sleep 1 \
		--chord alt+space --sleep 2 --shot /kdos/build/shots/krunner.ppm --keys esc --sleep 1 \
		--chord meta+w --sleep 2 --shot /kdos/build/shots/overview.ppm --keys esc

atspi: ## boot the ISO and check every KDOS surface's AT-SPI tree against its golden
	testing/atspi/golden.sh $(ATSPI_ARGS)

atspi-selftest: ## the AT-SPI dump format and gate, on fixtures, and every surface file; no ISO
	python3 -I testing/atspi/atspi.py selftest

rig-image: ## build the rig container kdos-qemu-py:latest (networked, once)
	testing/rig-image.sh

devdeps-image: ## build kdos-devdeps:latest and run selftest in it (testing/devdeps-image.sh plasmatest runs the Qt suite)
	testing/devdeps-image.sh

.PHONY: all help build check-iso-free check-binhost-flag snapshots run rundisk run-hw rundisk-hw check-hw debug-boot cleandisk cleanbuild clean fetch fetch-check updates publish publish-dry publish-check publish-plan publish-describe publish-rehome publish-retire publish-orphans need-tag freeze release release-publish audit-release check preflight selftest selftest-asan plasmatest docscheck anchorcheck booknav booknav-write kfscheck phaseclosure defaultscheck xdgcheck lnfcheck aboutcheck clicheck depdrift debuginfo unowned linkcheck entrycheck netnames book book-data book-stamp site sitecheck quick session-probe shots atspi atspi-selftest rig-image devdeps-image sdk-pull sdk-load sdk-shell release-image release-check
