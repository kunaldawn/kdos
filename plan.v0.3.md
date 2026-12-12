# KDOS v0.3 — the Winter edition: release plan

> For agentic workers: run the plan lane by lane (Workflow, ultracode). Every task has an id, a
> tier, the build pass it rides, its files and its proof. Steps use `- [ ]`. Read **Global
> constraints**, **Tree discipline** and **R10 (pass commands)** before touching anything.

**Goal:** publish KDOS 0.3, "Winter edition", on **Thu 31 Dec 2026**. It brings:

- every port at its latest stable release, on kernel 7.3;
- a KDOS SDK image that builds KDOS with no foreign container;
- a complete, robust boxed-app catalogue with a labelled proprietary set;
- better internal tools;
- usability fixes;
- opt-in festive extras.

An installed v0.2 machine, with two slots or one, must update itself to v0.3. That update is a
release gate.

**Shape of the release:**

- **Pass 1 is a build from empty, inside the seed SDK made from v0.2.** Nearly every port changes;
  an incremental pass would leave unchanged ports linked against libraries that moved.
- **Pass 2 is incremental.** It carries Gear 26.12, the browsers if they moved, and all code landed
  after pass 1.
- **The release gate runs twice:** on RC1, then on the uploaded bytes before publishing.
- **The release is the tag `v0.3`**, with `binhost-v0.3-NN`, `image-v0.3` and
  `kdos-sdk-v0.3.tar.xz`.
- **v0.3.1 in mid-January** carries kernel 7.4, Gear 26.12.1, Plasma 6.8.5 and KF 6.34, plus the
  security fixes that arrive after the tag.
- **Everything else that misses goes to v0.4.**

**Evidence:** the survey of 2026-11-30 and its review are in `~/.cache/kdos-portwork/v0.3/`.

- `decisions.md`: the owner's answers.
- The analysts' reports: `selfhost.md`, `boxes.md`, `tools.md`, `ux.md`, `versions.md` (§10 is
  the full port table), `newports.md`, `update.md` and `gaps.md`.
- `critic.md` and `review-findings.txt`.
- `portup.json` and `abi-risk.txt`.

Each task's evidence lives in those files. This plan carries the decisions.

---

## Status (updated as lanes land)

| Task(s) | State | Notes |
|---|---|---|
| Branch `release/v0.3` | done | local, from main 4dd4a1091 |
| R1 copies, S1 SDK root | done | v0.2 ISO (sha verified), release dir, binhost index → `v0.2-artefacts/`; SDK root 3.4 GB → `sdk-root-v0.2/` (0 paths missing) |
| R2 R3(build) R4 | done, uncommitted | os-release 0.3; `ports/{holds,removed}-v0.3`; `ports/binhostcheck` in 010_binhost; Makefile refuses a release-branch build without `KDOS_MAKE_BINHOST=1` (`KDOS_NO_BINHOST='<reason>'` overrides); installer links |
| R3(publish) R5 R9 S8(publish) | done, uncommitted | `make release-image`, `make release-check` (`script/release-check.sh`), Latest via redirect, stray-draft check, `--withdraw`, `--sdk`, pre-push `sdk.idx` check. Follow-up: `release-image` still uses `os-dev`, move it to the engine/SDK |
| R6 V11(portup) V12 | done, uncommitted | `kdos-portup --revert`, `--revdeps`, oversized groups fail, KF/Gear family groups; `bookcounts.py --write` |
| R8 R10(docs) | done, uncommitted | `testing/passplan.sh` (kpkg/kinstall bootstrap steps, book ports); from-empty procedure in developing.md |
| S2 S8(build) | done, uncommitted | `script/lib/ociimage.py`, `imageset.py --seeds`, `ports/sdk`, `70_image/115_sdk.sh` (`KDOS_SDK_IMAGE=1`), KFS page 115-sdk |
| S3 S6 S9 S10 S11(builder) | done, uncommitted | `script/lib/{engine,sdk}.sh`, `KDOS_BUILDER`, `make sdk-pull/-load/-shell`, fetch on the SDK, scripts engine-aware, kdos-base-test retired; falls back to Alpine while no `ports/sdk.idx` exists |
| X16 | done, uncommitted | vnc-shot `--iso --mem --cpu --seabios --disk-if --spice`; `INSTALL_LVM`, `INSTALL_SWAP`. **Owner:** `testing/rig-image.sh` (network) before `--spice` works |
| U1(rclanes) U2 U3 | done, uncommitted | `testing/rclanes.sh`, `testing/updatecompat.sh`, `make updatecompat` in `make check` (passes with no candidate) |
| D1 S11(compiler claim) | done, uncommitted | stale status/known-gaps/developing/how-kdos-differs/kdos-command/installation pages |
| Day-0 merge | done | 9 lane patches merged into the checkout (`~/.cache/kdos-portwork/v0.3/lanes/*.patch`); preflight, selftest, docscheck, anchorcheck, booknav, kfscheck, sitecheck, phaseclosure all pass. **Owner: review and commit** |
| Day-0 batch | committed | e1d187b51 "v0.3 init" (owner) |
| V1–V7 version sweep | done | 1,037 ports bumped; 485 test-built in an overlay (476 pass, 7 fixed, 3 reverted: zls, ncdu, pdfium); held: ICU 78 (Node/V8 vs Unicode 18), Python 3.14.10 (PyQt5 has no 3.15); zlib 1.4 and OpenSSL 4.1 taken. First half committed 3caa704d3; the rest is in the checkout. Hand-offs: `bumps/HANDOFFS.md` |
| Batch 2 | integrated, verified, applied to the checkout (uncommitted) | 293 files; preflight, selftest (+ASan), kfscheck, anchorcheck, booknav, phaseclosure, sitecheck, clicheck pass; docscheck fails only on the 1,014 stale catalogue versions (fixed by `bookcounts.py --write` after the sweep); plasmatest failures are pre-existing or image-only. Merge notes: `merge2-scratch/integration.md`. **Owner: review and commit** |
| Pre-pass-1 batch | mostly done (stopped 2026-12-02 by the usage limit) | done: Plasma 6.8.4 + Discover adapted (not compiled), T9 (110 KDE patches marked), misc hand-offs, owner decisions (PostgreSQL 19, olm users dropped, perf → boot), chromium crubit, checker fixes, L2/L3/L5/L6 + ledger, signed `kdos-sdk-v0.2` seed (`sdk-seed/`), publish list |
| Resume round (2026-12-06) | done | PyQt6 6.12.1 + Qt preflight rule; N6 firmware split (atheros, brcm, amplifier; +88 MiB); release text, news page, privacy FAQ, Atom feed; `make release-image` via the engine; X13 `kdos-bootctl loaders`; X14 neutral marks + `kdos-install` icon. Verify: all checks pass except preflight's orphaned packages (stale build/fs, clears in pass 1). Publish list: 20 batches, 1,037 ports, 17.25 GiB. S5: 100 of 101 packages byte-identical; python3 (PGO) differs, alpine-vs-alpine repeat running |
| S5 | done (pass) | Same-builder repeat (run d, SDK) also changed python3 (`0fe6f07e` → `2a27ed0a`, one key): python3's PGO build is non-reproducible on its own; the other 100 packages are byte-identical across builders. Pass 1 runs in `kdos-sdk:v0.2` |
| Pass 1 | **done** Thu 10 Dec (ISO 2,069,901,312 B, gates pass; committed d4dd0af3a); ran from Sun 6 Dec 20:50; stopped Mon 7 04:30 at `quickjs-ng` (40_lang), resumed `--continue-from 40_lang`; stopped 06:39 at `lsp-plugins` (needs cairo; moved to 42_graphics), resumed `--continue-from 41_system` | 32 new ports' sources were archived but never linked into their port dirs (no `make fetch` after the sweep); `make fetch` fixed it. Run `make fetch` before pass 2. From empty at d2f561204, `KDOS_BUILDER=kdos KDOS_SDK=localhost/kdos-sdk:v0.2 KDOS_MAKE_BINHOST=1 KDOS_ISO_GATE=0`, log `~/.cache/kdos-portwork/v0.3/pass1/pass1.log`. v0.2 binhost moved to `v0.2-artefacts/`; then stopped and fixed under OpenSSL 4.1 / flex 2.7: tpm2-tools (err.h patch), opensc (`--disable-strict`), valkey (`-Wno-error=deprecated-declarations`), verilator (flex 2.7 `yyread` patch), jupyterlab (bundle lost 2 backends to a failed pip batch; named in `pypackages`, re-archived), qrupdate (`-DBUILD_STATIC_LIBS=OFF`), libewf (guard on `HAVE_MULTI_THREAD_SUPPORT`), radicale (libpass pinned 1.9.4: 1.9.5 needs `uv_build`), openal-soft (`-DCMAKE_CXX_SCAN_FOR_MODULES=OFF`: CMake 4.5 builds `import std` for every scanned C++20 target, and GCC 16's std module fails `-Wundef -Werror`; no other port combines the two). 41_system done Tue 8 Dec ~02:50; 42_graphics done ~13:40; gtk4 (`gst-egl-wayland.patch`: 4.24.2 includes `gstgldisplay_egl.h` only for Win32/X11, the Wayland path calls it), brasero (3.12.4 is meson only), qtutilities (6.23.0 icontool fetches crates; `CMAKE_DISABLE_FIND_PACKAGE_Corrosion=ON`), blender 5.3 (`WITH_JOLT=OFF`, `WITH_KTX=OFF`, `WITH_OPENTIMELINEIO=OFF` (needs OTIO main), `0005-install-code-depends.patch` for CMake 4.5, `0006-fmt-format-include.patch` for fmt 12, `0007-tbb-const-compare.patch` for oneTBB 2023.2), firefox-esr/thunderbird/librewolf (bundled NSS: NSS 3.134 adds ML-DSA pure virtuals to mozpkix `TrustDomain`), gn 0.2603 (chromium 158 `DEPS` revision; narrow `--phases 40_lang --rebuild gn`; published to sources-5); netgen reverted to 6.2.2604 and held (freecad 1.1.4's bundled NETGENPlugin does not compile against 6.2.2608; narrow `--phases 42_graphics --rebuild netgen`); recoll `rclgrep-sources.patch` (rclgrep's meson list lacks three sources it links); pdf4qt `openssl4.patch` regenerated for 1.7.1.0 (const `PKCS7_get_attribute`) with a `Subject:`, plus `qfileinfo-include.patch` for Qt 6.12; qt-creator `crash-button-nullptr.patch` (musl's C++ `NULL` is `nullptr`); openmsx `page-size-name.patch` and `serial-baud-musl.patch`; orcaslicer `0003-Boost-locale-source-group.patch` (CMake 4.5 `source_group(TREE)`); bcnc patches regenerated for 1.0.0 (offsets left `.orig` files, which kpkg lint refuses); qgis `pyqt612-qmap-int.patch` (PyQt6 6.12 defines the `QMap<int, int>` mapped type qgis also defines); opencpn `lz4-compress-hc.patch` (lz4 1.11 drops `LZ4_compressHC2`); freedv-gui `-Wno-error=array-bounds` (GCC 16 false positive in wx `dcbuffer.h`); sdrangel `msghdr-musl.patch` (positional `msghdr` init vs musl padding) and `ffmpeg81-cuda-types.patch` (FFmpeg 8.1 `hwcontext_cuda.h` names `CUarray`) and `-DAPT_FOUND=ON` with the APT paths (FindAptDec sets `AptDec_FOUND`); audacity 4.0.2 takes libid3tag, twolame, soxr, sqlite, soundtouch and libsbsms from their ports (added to `depends`; `libid3tag_LIB_libid3tag` set, its lookup name finds nothing); furnace `system-rtmidi-header.patch` (it included the vendored RtMidi 5.0 header against the system 6.1 library, whose classes are in `rt::midi`); milkytracker `rtmidi6-namespace.patch` (its global `class RtMidiIn;` forward declaration hid RtMidi 6's class); transmission `qt612-qfile-include.patch` (Qt 6.12 headers no longer pull in `QFile`); nextcloud-desktop `qt612-qfileinfo-include.patch` (same, `QFileInfo`); obs-studio 33 installs its plugins under `/usr/lib/obs-modules/core` (the `build.sh` checks follow); plasma-camera `libcamera08-location.patch` (libcamera 0.8 renamed `CameraLocation*` to `Location*`; recheck at the Gear 26.12 swap); remmina `kde-output-order-generated.patch` (its configure step generated the protocol code into a directory not yet created) and `wayland`, `plasma-wayland-protocols` in `depends`; kdos-sddm-theme `kdos-sddm.patch` regenerated against Plasma 6.8.4's Breeze greeter (its offsets left a `Main.qml.orig`, which kpkg lint refuses); kdos-installer-gui `keyboardmodel.cpp` names `Layout{...}` in its `append` (a braced list is ambiguous under Qt 6.12's `QList::append` overloads); 70_image gates: undeclared links declared (libnfs krb5, luanti libzip, lvm2 liburing, tk at-spi2-core harfbuzz, xsettingsd libXfixes), libwebsockets `-DLWS_WITH_HTTP3=OFF` (HTTP/3 switched it to GnuTLS) with a new `kfs.md`, calligra drops its hidden `calligra.desktop` (Exec=khelpcenter, not on the medium); 9 ports whose 30/41 recipes changed after their phase ran were rebuilt narrowly; a Makefile edit during a run stops the chroot bind; each resumed `--continue-from 41_system` |
| Pass 1b (Thu 10 Dec) | **done** 22:34 (BUILD COMPLETE 2h31m, gates pass; ISO 2,071,384,064 B = 1,975 MiB) — the RC0 for the rig days | `--continue-from 30_foundation` over d4dd0af3a (Tier 2, krita, linux with v4l2loopback, every `src/` port, 70_image), log `~/.cache/kdos-portwork/v0.3/pass1b/pass.log`. fish `cmake-install-code.patch` (CMake 4.5 refuses `install(SCRIPT CODE)`) and `firejail-comment-usr-etc.patch` (kpkg lint: an embedded completion comment names `/usr/etc`) |
| Gear 26.12.0 (V8) | patch ready: `~/.cache/kdos-portwork/v0.3/gear2612.patch` (339 files) | 245 tarballs verified against KDE's `.sha256`; 31 patches re-apply, plasma-camera's libcamera 0.8 patch dropped (26.12.0 has the fix); arianna needs Qt 6.11 (have 6.12.1); highest KF minimum 6.30; conflicts with the owner's kfs.md rewrite resolved and reviewed; `make check` rc 0. **Owner:** `ports/publish` the Gear tarballs, kissfft, dragon-media-backend and the bundles, then commit |
| Pass 2 (early) | done Fri 11 Dec 20:23 | Integrated tree (uncommitted in the main checkout, staged): Gear 26.12.0, Chromium 159 (gn 0.2616, crubit 0.20261104), the leaf/security sweep (59 ports, linux 7.3.8), V10 data, CVE triage bumps (go 1.27.5, python3 3.14.11, yaml 0.2.7), ytmusicapi 1.12.3, one-slot release bumps (44 ports), the SourceForge removal, the release title, the RC0 rig fixes (`/etc` settle in the initramfs with the v0.2 pristine list, firmware split undone, graft parent and tesseract destination, utmpd `cd`, tlp-pd `--foreground`, installer memory warning). `--continue-from 30_foundation`, ~372 ports, logs `~/.cache/kdos-portwork/v0.3/pass2/pass*.log`. Build fixes on the way: chromium `use_alloc_token = false`; librewolf `glean-stub.patch` keeps `fog`; kate `-D_DEFAULT_SOURCE`; libspectrum 1.9.0 (fuse-emulator 1.10.2); qmapshack `-include unistd.h` on `qmt_map2img`; pim-sieve-editor guards a second include; qtutilities 6.24.0 (syncthingtray 2.1.10); stale FluidR3 4.7.7 sources moved out. ISO 1,989.9 MiB (gate 2,040, headroom 50.1). RC0 rig results: `~/.cache/kdos-portwork/v0.3/rig/reports.md`, fixes `rig/fix-reports.md` |
| Rig window on pass 2 | done Sat 12 Dec | U4b two-slot PASS (`/etc/os-release` 0.3, firmware whole); X3 not reproduced (11 boots, 4.9 h); N1–N10/T1 PASS but N5 guest→host clipboard (known gap), T5 Updates page (known gap); F3 3.4–3.9 cores on llvmpipe → GPU-only switch; O1a offline install fixed; B8 sweep 1: 47 of 98 rows, 22 ok; one-slot measured. Integrated: x3soak, nseries, f3o1a, b8sweep patches with the verifiers' changes; Discover's box launcher choice; kpkg keeps a directory another package lists on upgrade (+selftest). Reports `~/.cache/kdos-portwork/v0.3/rig/*-report.md`, `*-verify.md` |
| Decisions 2026-12-12 | owner | One-slot: A′ (repair command in RELEASE "Coming from 0.2" and known-gaps). Box tray: per-box PID namespace. GTK 4 box crash: investigate now. CVEs (kissfft, mbedtls, qt6-qtwebengine): triage, bump what has a fix. Running as workflow `v03-weekend-fixes` |
| Decisions 2026-12-10 | owner | Release title `KDOS v0.3 — Winter edition` (`rel_title`, patch `title.patch`); plan files deleted in the D5 cut commit; Claude runs `make release` and `release-publish`; F5 decided on the RC1 gate |
| V14 uploads | done Mon 7 Dec 00:05 | 20 batches; `ports/publish --check --all`: 0 of 2,858 missing. Plus kbuild and VirtualBox 7.2.22 (sources-5). `ports/sources.idx` +1,144 lines → **owner commits** |
| S4 seed | done Mon 7 Dec | tag `sdk-v0.2` at `v0.2^{commit}`, pre-release with 5 assets, anonymous 200s, sha256 `d6ff5781…ae17` matches; `ports/sdk.idx` committed; a fresh clone's `make sdk-pull` downloads, checks and loads it (Mon 7 Dec) |
| Lanes 3 (2026-12-06) | running | worktrees under `~/.cache/kdos-portwork/v0.3/wt/`: python3 PGO determinism, `virtualbox-guest-additions`, desktop fixes (qmllint, featured swap, AudioTube JS runtime, Welcome tour ~10 pages, season notice default), system fixes (Surface ≠ VM, Indic profile only for India, selftest timing, principles offline text, loaders after update), Gear 26.12 prep |
| Lanes 3 result | integrated in `wt/integ` (not yet in the main checkout) | pgo: no deterministic profile in 6 builds; python3 and libcamera (fresh RSA key per build) documented as known gaps, recipe unchanged. vbox, desktop, system patches merged (2 conflicts resolved); defaultscheck fixture for `ksystemlogrc` fixed. Gear: 26.12.0 not public until Thu 10 Dec; dry run from 26.11.90 in `wt/gear`, `lanes3/gear2612.md`; needs Dragon Media Backend 0.90.1 (unstable/) for Elisa → **owner 2026-12-07: allowed as a named exception; dry-run flags kept** |
| Triage (Mon 7 Dec) | done | 81 items: 50 done, 13 now, 42 need pass 1 / RC0 / rig, 3 Gear Thu 10, 6 release day, 9 owner. Merge set for after pass 1: `~/.cache/kdos-portwork/v0.3/base.patch` (lanes 3 + SourceForge removal + count fixes, checks green) |
| Lanes 4 | done, reviewed (`lanes4/*.patch`); goldens re-review and catalogue fixes running | R2 holds gate in `updatecompat.sh` (+selftest), V7 13 hold lines (30 holds), S11 SDK-builder pages + decision + glossary, T4 gzip→less, caddy Caddyfile, preflight bans `sed -i`/`perl -i` (gnutls allowlisted) and new `rsvg-convert` (34 allowlisted); T3 comment sweep (11+ fixes); B8 `catcheck.py` (4 FAIL rows: hugin, jmol, opera, surf → fix lane) + appsweep store lane; X7 7 surfaces + `attach` mode; X15 `siteshots.sh` season run; V11 krita 6.0.5.1 (archived). **ca-certificates 3.134: URL moved to `mozilla/nss` → V10 on Thu** |
| Merge set | ready: `~/.cache/kdos-portwork/v0.3/merge.patch` (246 files; `make check` rc 0) | base (lanes 3 + SourceForge removal) + lanes 4 + catalogue fixes (catcheck 0 FAIL) + Tier 2; applies to the main checkout after pass 1, then the owner commits |
| N12 Tier 2 | recipes done, reviewed (`lanes4/t2-{cli,input,media}.patch`) | fish 4.9.3, tor 0.4.9.18 (rcS `69_tor`, off until a torrc), pam_u2f 1.4.0 (in no PAM stack); librime 1.18.0 + leveldb + marisa + rime-data, fcitx5-rime 5.1.17, libchewing 0.13.1, fcitx5-chewing 5.1.13, qpwgraph 1.0.5 (box row dropped); libvpl 2.17.0, vpl-gpu-rt 26.4.3, v4l2loopback 0.15.4 (built with linux). 22 sources archived, index lines in `ports/sources.idx`. **Test builds after pass 1** |
| L1–L7 live ISO apps | decided (Calligra + Firefox, gate 2,040, games/mail in groups) | L1 in batch 2 (fix the value to 2,040 at merge); L3 and L5 by Thu 3 Dec; L2 after the RC0 ledger |
| O1–O5 full offline ISO | queued (Tier 1) | GitHub parts only. SourceForge removed 2026-12-07: the `kdos-linux` project is deleted; `ports/sfmirror` and every mirror mention are gone (worktree `wt/nosf`) |
| S4 seed publish, V14 uploads | owner, Thu 3 Dec | |
| Everything else | not started | per the calendar |

## Decided by the owner (2026-11-30)

| Topic | Decision |
|---|---|
| **Date** | Thu 31 Dec (moved from 24 Dec on 2026-12-06). The cut is the tag push on Wed 23 Dec; the upload starts Thu 24 Dec. What misses goes to **v0.4** |
| **Festive look** | Opt-in extras only: winter wallpapers, a December Welcome page with an on/off switch, an animated snow wallpaper, a winter sound theme, and an opt-in snow boot splash (cut if RC1's UEFI and BIOS boots are not clean by Tue 15 Dec). The normal look stays the default everywhere. Nothing switches by date |
| **v0.2 → v0.3** | In-place update must work, on two-slot **and** one-slot installs. VM-tested: install, update, reboot, roll back. A release gate |
| **Self-hosting** | One KDOS image, published in the GitHub release, runs `make build`, `make fetch` **and the dev image (Tier 0)**. Alpine stays only as the bootstrap fallback when no image exists. The rigs stay: QEMU on Debian, GPU on Ubuntu |
| **Builder for v0.3** | Seed `kdos-sdk-v0.2` from the v0.2 tree now, and build v0.3 inside it |
| **Kernel** | 7.3.y. 7.4 goes into v0.3.1 in mid-January, with Gear 26.12.1, Plasma 6.8.5 and KF 6.34 |
| **KDE Gear** | 26.12.0, with a go/no-go. Fallback 26.08.3 |
| **Port versions** | Everything to its latest stable release: ~1,062 ports newer today, including 184 library jumps. No stable release held back by choice |
| **Proprietary boxed apps** | Yes: a labelled set, fetched from each vendor on the user's machine, never hosted by KDOS |
| **Gaming** | Native gamemode, MangoHud and winetricks. Steam, Heroic and Lutris boxed, with 32-bit support |
| **Hardware** | The owner tests on a UEFI laptop and a desktop. The site gets a "Tested on" list |
| **Firmware on the ISO** | Laptop Wi-Fi and Bluetooth (ath10k/11k/12k, qca, brcm, cypress) and Cirrus/TI amplifiers, about +90 MiB |
| **VM guests** | VirtualBox guest utilities, spice-vdagent and open-vm-tools, each started only in its own hypervisor |
| **Indian-language input** | m17n, m17n-db and fcitx5-m17n on the base. The installer preselects `lang-in` for an Indian keyboard or locale |
| **Community** | Issue forms, plus GitHub Discussions (the owner flips the setting) |
| **Live ISO apps** | One ISO; the gate rises to **2,040 MiB** (GitHub cap 2,048). Measured set: Calligra (documents, spreadsheets, slides) with Firefox ESR, GIMP without its help files, Kdenlive (mlt without OpenCV), eight KDE games, Kwave, small retro emulators (RetroArch without its assets + 5 cores, Stella, DOSBox Staging), Kamoso, KTorrent, Luanti. Elisa, Okular, Haruna, KolourPaint, Gwenview and Spectacle are already there. LibreOffice (lean), Thunderbird, SuperTux and Neverball go into one-click "Everyday apps" and "Games" groups and onto the full offline ISO. Frozen Bubble and Pingus are dropped: no port, dead upstream. Late growth is taken from the last app admitted |
| **Full offline ISO** | In v0.3 (Tier 1): the live system plus every prebuilt package and the sources, ~20 GB+. Published as signed parts under 2 GiB each in the GitHub release; there is no mirror. Users join the parts with a documented `cat` + `sha256sum`, or with a signed `kdos-get-full.sh` |

## Calls made without the owner (check these)

1. **Pass 1 is a build from empty** (52 h 34 m measured, `build/full-build.log`).
   - Under "everything to latest", 184 library jumps move sonames under ~1,254 ports whose own
     version does not change.
   - A `--continue-from` pass rebuilds only ports whose recipe hash changed. The rest would keep
     linking libraries that are gone.
2. **"Latest stable" excludes prereleases and licence changes.** These are never taken, and each is
   written into its recipe as a `series` hold:
   - dev, alpha and RC tags;
   - KiCad 10.99, the GHC alpha, the Chromium dev tag, the 2015 Cura tags;
   - Berkeley DB's AGPL line;
   - QtWebEngine 6.12 (no tarball exists; QtWebEngine and QtWebView stay at 6.11.3).

   Four keystone jumps get a test before pass 1 (V1): Python 3.15 (308 bound packages), ICU 79
   (56), OpenSSL 4.1 (136) and zlib 1.4 (330). The bumps the update path is sensitive to
   (Limine 12.11, zstd 1.6, elogind 257) are attempted and guarded by U2 and U4 (Global
   constraints). GHC 9.14 and zig 0.17 are attempted like any port.
3. **A bump that does not build by its pass's time-box is reverted to its v0.2 recipe.**
   - It is rebuilt in the same pass against the current libraries, never restored from a v0.2
     package (R6).
   - It is listed in `ports/holds-v0.3` and retried in v0.4.
4. **The build configuration is frozen for the whole cycle.**
   - Frozen: gcc 16.2.0, and `CFLAGS`, `CXXFLAGS`, `LDFLAGS` and the target from
     `script/env/chroot.env` and `common.env`. Together these make `B: af1015679c7c…`.
   - Any change refuses every v0.2 machine that has an app installed.
   - binutils 2.47 and musl 1.2.6 stay too. All three are already the latest.
5. **No port leaves the tree** unless it is on the committed allow-list `ports/removed-v0.3`, with
   a reason. It starts with `kcalutils`, if Gear 26.12 ships.
6. **The tag `v0.3` pins `kdos-sdk-v0.2`.** An image cannot carry the hash of the commit that pins
   it. So:
   - a `v0.3` checkout builds in the v0.2 SDK and vendors new bundles through
     `Containerfile.fetch`;
   - main pins `kdos-sdk-v0.3` right after the release (D5), and from then on `make fetch` runs
     inside KDOS;
   - after that, `ports/fetch` falls back to Debian only with `KDOS_FETCH_BUILDER=debian`;
   - `Containerfile.fetch` is deleted in v0.4.
7. **KF stays at 6.32 for v0.3.** 6.33's tarballs land on Fri 11 Dec, the morning pass 2 starts.
   v0.3.1 takes 6.34.
8. **Steam, the proprietary rows and `kdos app update` are Tier 2.** They ride pass 2 only if
   proven by Thu 10 Dec. Steam's proof is on the owner's desktop on Tue 8 or Wed 9 Dec.
9. **The tag is `v0.3`.** "Winter edition" appears in the release title, `ports/RELEASE`, the
   news page and `PRETTY_NAME`. Fixes after publishing are new tags, never replaced assets.
10. **Tag, publish, then merge.**
    - `v0.3` is tagged on the `release/v0.3` commit, and built and published from it.
    - The PR merges to main only after `release-publish`, because `books.yml` deploys kdos.dev
      from main.
11. **Security respins are allowed until the owner pushes the `v0.3` tag (Wed 23 Dec).** Later
    security fixes go to v0.3.1, which exists anyway for kernel 7.4.
12. **`kdos report` is Tier 0**, because the new bug form asks for its file.
13. **binhost-v0.2-NN stays published until v0.4.** One-slot v0.2 machines, and machines that have
    not fetched since v0.3, still install from it.

---

## Global constraints

- **CLAUDE.md's hard rules, all of them:**
  - docs change in the same change and replace the old text;
  - no history in any document or comment;
  - no rationale comments in recipes; reasons go in `kfs.md`;
  - no stream-editor source edits;
  - every new or changed `.patch` opens with `Subject:`;
  - **the owner commits**: no agent commits, pushes, tags or writes to GitHub;
  - no destructive git without asking.
- **Outward steps need the owner's explicit yes:**
  - `ports/publish`: one yes per batch, which is a shelf's ports in one call after `--dry-run`;
  - tags;
  - GitHub settings;
  - `make release`, `make release-publish`;
  - deleting a release;
  - the DistroWatch email.
- **Never print** `~/.config/kdos/sources-token`, or anything under `build/keys` or
  `build/binhost-key`.
- **Every build of this cycle carries `KDOS_MAKE_BINHOST=1`:** both passes, every restart and
  every narrow build. R3 enforces it.
- **The v0.2 client contract is frozen.** v0.2's code reads these on every installed machine, and
  U2 checks them:
  - asset names and limits; relidx v1, kdos-image 1, kdos-objects 1, `K:kdos-index-1`;
  - `kp_hash.c` semantics; the tree layout (`core/`, `src/{system,art,desktop,daemons}`,
    `src/libs`, `sources.idx`, `TREE`); no port moves between areas;
  - **kpkg's verbs, flags, exit codes and parsed output as v0.2's `update.c` calls them**
    (`install -f`, `fetch`, `fetch --size`, `binhost <cache> <pkg>`, `remove`), and the
    `/var/lib/kpkg/db` layout that v0.2's `kpkg check --all --brief --log --root` reads;
  - Limine 12.9.0's `limine.conf` syntax: v0.2 ESPs keep 12.9.0 for good, and v0.3's
    `kdos-bootctl` rewrites their menu;
  - images that v0.2's zstd 1.5.7 decodes;
  - the v0.2 kernel command line, extended only by words that v0.2 ignores safely;
  - additive-only boot state; `ports/RELEASE` ≤ 16 KiB;
  - signing with `ccb53bac7fdba3cd` (tree, index) and `68d153e8bd271d30` (binhost).
- Scratch goes in `~/.cache/kdos-portwork/v0.3/`, never `/tmp`. Leave no container running after a
  lane.
- Every user-visible colour comes from a slot or a role. The festive pieces add no colour literal
  and no new accent.

## Tree discipline (one machine builds, tests and uploads)

- **While a pass runs, no lane edits `ports/`, `src/`, `fs/`, `script/`, `docs/` or the Makefile
  in the main checkout.**
  - Lanes work in their own git worktree.
  - The owner commits their changes onto `release/v0.3` between passes, as soon as each lane's
    proof passes. There are rolling windows: Tue 1 → Thu 3 Dec, Mon 7 → Thu 10 Dec and
    Mon 14 → Thu 17 Dec.
  - A recipe edited mid-pass ships under the wrong hash.
- **The owner starts every pass from a terminal, under the TUI,** so `R` retries a failed port in
  place. An alert watches the log for `BUILD FAILED`. A build started in a backgrounded agent call
  dies with it.
- **During a pass:**
  - at most one lane container runs, with `--cpus 4 --cpu-shares 128`;
  - there are no rig VMs;
  - there is no `make plasmatest` while the pass is in 31_compilers or 44_apps' browser level.
- **The machine:** 16 cores and 61 GB of memory.

## Review focus (what a reviewer checks hardest)

1. **A v0.2 machine with apps installed, updating.**
   - Through Discover and through the CLI, on two slots and on one.
   - Check: the `B:` pin, port continuity, slot space, the Limine menu on its 12.9.0 ESP, rollback
     and a cut network.
2. **A port bumped but absent from binhost-v0.3, or present at its old version.** Either refuses
   the image lane for every machine that holds it.
3. **Code changed in `src/` that the pass does not rebuild:**
   - `kpkg` and `kinstall`, which are not ports and are compiled in 10_bootstrap;
   - `kinstall-core` under `kdos-installer`;
   - `docs/` under `kdos-doc` and `kdos-kfs`;
   - a `--continue-from` that starts too late.
4. **The SDK image under rootless podman:**
   - files handed back to subuid 100999;
   - the 017_stage overlay in a user namespace;
   - access to `/dev/kvm`.
5. **A first-time VirtualBox user on 4 GB:**
   - the default boxed and featured apps;
   - the screen size and the clipboard;
   - the Indian-keyboard path;
   - the festive opt-in;
   - a GTK 4 box on a software renderer.

---

## Calendar

Rescheduled on 2026-12-06 after a two-day stop; the owner moved the release to Thu 31 Dec and renamed it the Winter edition. Where a task body names an earlier date, this table wins.

| When | Machine | Lanes and owner |
|---|---|---|
| **Sun 6 → Mon 7 Dec** | S5 proof (overnight) | Finish PyQt6 6.12.1 and N6, then a full verify. **Owner:** commit the batch, publish the sources (`prepass1/PUBLISH-SOURCES.md`) and the seed `sdk-v0.2` (`sdk-seed/PUBLISH.md`), commit `ports/sdk.idx` |
| **Tue 8 → Thu 10 Dec** | **Pass 1** (R10): from empty, inside `kdos-sdk-v0.2`, ~53 h | Time-boxes: 43_toolkits by Wed 9 20:00, or the unbuilt 44_apps bumps are reverted; after Thu 10 08:00 failures are reverted, not debugged |
| **Thu 10 Dec** | 70_image (`KDOS_ISO_GATE=0`) → **RC0** | Gear 26.12.0 is public: V8 recipes prepared |
| **Fri 11 → Mon 14 Dec** | **rig on RC0** | U1 (`release-image.sh` over the real root, rclanes), U2, **U4 rehearsal v0.2 → RC0** (two-slot and one-slot), X1, X3, X7, X8, X9, X11, B8 sweep 1, F3 cost, the L ledger on the real ISO. **Owner:** H0 Steam on the desktop. Rolling commits |
| **Mon 14 Dec 18:00** | — | Last commit for pass 2; Tier 2 go/no-go |
| **Tue 15 → Thu 17 Dec** | **Pass 2** (R8/R10) | Gear 26.12.0 (**go/no-go Wed 16 18:00**), browsers if newer, landed code |
| **Fri 18 Dec** | 70_image (`KDOS_SDK_IMAGE=1`) → **RC1** | |
| **Fri 18 → Tue 22 Dec** | **release gate on RC1** | U5 (a), B8 sweep 2 (`--gl`), X12, X15, the F5 boots, O1 offline ISO boot. **Owner:** H1 laptop and desktop, H2 VirtualBox and VMware |
| **Wed 23 Dec** | cut build (D5) | **Owner:** commit D2–D4, tag `v0.3`, push the tag; the respin window closes |
| **Thu 24 → Fri 25 Dec** | upload | **Owner:** `make release TAG=v0.3` (~13 h) with the SDK and the offline-ISO parts |
| **Sat 26 → Mon 28 Dec** | rig | **U5 (b) on the uploaded bytes**, two-slot and one-slot; spare days for a 422 resume |
| **Tue 29 Dec** | — | **Owner:** `make release-publish`; U5 (c); merge the PR (kdos.dev goes live); DistroWatch (D6) |
| **Thu 31 Dec** | — | The Winter edition announcement; Wed 30 is buffer |
| **mid-January** | — | v0.3.1: kernel 7.4, Gear 26.12.1 (if 26.12.0 missed), Plasma 6.8.5, KF 6.34, security fixes |

## Tiers (the cut line)

**Tier 0 — the release does not ship without these:**

- the R gates and R10;
- the update path U1–U6, U8 and U9;
- the kernel off end-of-life 7.2;
- the browsers and Thunderbird;
- the data refresh;
- yt-dlp's JS runtime;
- the default boxed selection and the featured list;
- Discover's install-method labels (B19) and the revised catalogue and groups (B20);
- the SDK, with `make build`, `make fetch` and the dev image on it;
- `kdos report` and the issue forms;
- LUKS proven, or its tick box hidden;
- the installer hash fix;
- the rig knobs;
- the docs, site and release text.

**Tier 1 — lands for its pass, otherwise v0.4:**

- the version sweep:
  - **library bumps and the Qt and Plasma sets land by Thu 3 Dec for pass 1, or are held**;
  - after pass 1, only leaf bumps (`kdos-portup --revdeps` = 0) and browser respins ride pass 2;
- the festive set, splash included;
- the live ISO apps (L2, L3) and the full offline ISO (O1–O5);
- laptop firmware, VM guests, Indian-language input;
- box robustness;
- the new ports N1–N11;
- tool fixes;
- the installer UX items.

**Tier 2 — cut first:**

- Gear 26.12.0 (fallback 26.08.3);
- Steam, Heroic and Lutris;
- the proprietary rows and their E2/E3 sources;
- `kdos app update`;
- dual boot;
- the Welcome tour and the brand mark;
- `kdos search`, the CLI convention and the man page;
- the "could" ports.

---

## R — Release safety, gates, pass commands

- [ ] **R1 · Day-0 preservation and disk (Tier 0, owner + 1 lane, before anything builds)**
  - Copy the published v0.2 artefacts to `~/.cache/kdos-portwork/v0.3/v0.2-artefacts/`. Pass 1
    overwrites all of them.
    - `build/iso-build/kdos.iso`: sha `3f075130…`, which equals `kdos-v0.2.iso`.
    - `build/release/v0.2/`.
  - **Move** `build/binhost` and `build/binhost-superseded` there as well.
    - Pass 1 starts with an empty `build/binhost`, so binhost-v0.3 holds only this tree's builds.
      No v0.2-linked package can survive under a current `E:`.
  - The owner backs up `build/keys` and `build/binhost-key` off the machine.
  - **Disk.** It is 89 % full with 101 GB free, and v0.3 needs ~100–130 GB. With the owner's yes,
    reclaim:
    - `build/shots` (57 G); X15 retakes the gallery;
    - the old `~/.cache/kdos-portwork` audit and e2e scratch, listed first, nothing deleted unread;
    - docker's build cache and its dangling images;
    - the 12-day-old container `condescending_wescoff`.
  - Verify:
    - `sha256sum` of the copied ISO matches;
    - `df -h /` shows ≥ 200 GB free;
    - `build/binhost` no longer exists.
- [ ] **R2 · Freeze and identity (Tier 0, Day 0, 0.25 d)**
  - Write the freeze (call 4) into `docs/kdos/05-developer/developing.md`'s release section as a
    rule. A release that updates installed machines keeps `B:` unless it ships a client that
    judges by the target's `B:` (U7).
  - Create `ports/removed-v0.3` (`<port> <reason>`) and `ports/holds-v0.3` (`<port> <version>
    <reason>`). U3 and R6 read them.
  - **`fs/etc/os-release` now:**
    - `VERSION="0.3"`;
    - `VERSION_ID="0.3"`: `70_image/045_identity.sh` refuses a mismatch with the tag;
    - a `PRETTY_NAME` naming the Winter edition.

    The release candidates then report `0.3+<commit>`.
- [ ] **R3 · Binhost gates (Tier 0, 0.5 d)**
  - In `script/phases/70_image/010_binhost.sh` and `ports/publish --release`, refuse when:
    - an installed package's `db/.pkgsha` differs from its `PACKAGES` `C:` line;
    - a port in the tree has no current `P:` stanza carrying its recipe's `E:`.
  - The Makefile refuses **any** `make build` without `KDOS_MAKE_BINHOST=1` while the branch is
    `release/*`. Its override variable names a reason.
  - Docs: packaging.md, developing.md.
  - Verify: a selftest builds a stale index and an index missing a port, and expects both
    refusals.
- [ ] **R4 · Installer rebuild hole (Tier 0, 0.25 d, before pass 1)**
  - `known-gaps.md:1653-1659`: `kdos-installer`'s recipe hash leaves out its `kinstall-core` and
    `catalogue.c` inputs.
  - Add symlinks `src/system/kdos-installer/kinstall-core -> ../kinstall-core` and
    `src/system/kdos-installer/catalogue.c -> ../kdos-appbox/catalogue.c`, as `kdos-doc` and
    `kdos-kfs` do, and point `build.sh` at them. The hash walk follows them.
  - **`kp_hash.c` is not edited** (frozen contract).
  - Remove the gap from known-gaps.
  - Verify:
    - a whitespace edit in `kinstall-core/probe.c` changes the `E:` that the binhost index writes
      for `kdos-installer`;
    - U2's v0.2-compiled kpkg computes the same `E:` as the candidate.
- [ ] **R5 · Release make targets (Tier 0, 1 d)**
  - `make release-image TAG=` runs `script/release-image.sh … --version $(TAG)` without `--prev`,
    in the builder container with the mount namespace it needs. It refuses a TAG that is not a
    release tag on HEAD.
  - `make release-check TAG=` checks:
    - the tag is on HEAD and the tree is clean;
    - `os-release` `VERSION_ID`;
    - `ports/RELEASE` ≤ 16 KiB;
    - R3 passes and the image lane is present;
    - the keys are present (never printed);
    - secdb is < 120 days old;
    - the ISO is under `KDOS_ISO_MAX`;
    - U2 passes.
  - `ports/publish --release` refuses a missing image lane unless given `--no-image`.
  - Verify: `make release-check` fails on today's tree, once per missing item, and names it.
- [ ] **R6 · Failed-bump policy (Tier 0, 0.5 d)**
  - Add a new `kdos-portup --revert <port>` (reached through `ports/update`). It restores the v0.2
    recipe byte for byte (`git show v0.2:…`) and appends to `ports/holds-v0.3`.
  - **A reverted port is rebuilt from its v0.2 recipe in the current pass, against the current
    libraries.** A v0.2 package is never put back into `build/binhost`.
  - A port reverted during pass 2 goes back to its pass-1 recipe instead.
  - **Gear.** Reverting the whole family rebuilds 247 ports, about 11 port-hours. Hence V8's
    go/no-go on Saturday.
  - Verify: revert one bumped leaf, `--rebuild` it, rerun `010_binhost`. Its `P:` stanza carries
    the v0.2 version and `E:` with a new `C:`, and `linkcheck` passes.
- [ ] **R7 · ISO and slot ledger (Tier 0, 0.25 d, on RC0)**
  - Build RC0 with `KDOS_ISO_GATE=0`. Then tabulate its size (`imageset.py --sizes`) against the
    1,900 MiB gate, and the cost of each Tier-1 base addition:
    - firmware (N6);
    - m17n (N2);
    - quickjs-ng (N1);
    - the VM guests (N5);
    - openconnect and vpnc (N3);
    - DEP-11 icons (B12);
    - the wallpapers, snow and splash (F1, F3, F5).
  - The owner admits additions in that order until the gate is reached. Raising `KDOS_ISO_MAX`
    toward GitHub's 2 GiB cap is the owner's call.
  - Compare the base's installed size with v0.2's slot sizing (U8).
- [ ] **R8 · Pass planner (Tier 0, 0.5 d)**
  - `testing/passplan.sh <base-ref>` prints the exact commands for the next pass.
  - **Ports whose recipe hash changed** since `<base-ref>`, and the earliest phase whose list names
    one of them:
    - a change under `src/libs` counts as every KDOS port;
    - `kinstall-core` and `kdos-appbox/catalogue.c` count as `kdos-installer`;
    - `docs/kdos`, `docs/screenshots`, `docs/kfs` and `script/book` count as `kdos-doc` and
      `kdos-kfs`, which are in 41_system.
  - **The 10_bootstrap programs that are not ports:**
    - a change to `src/system/kdos-kpkg`, `libkbase`, `libkpkg` or `libksig` adds a first run,
      `--phases 10_bootstrap --steps 10_bootstrap:120_kpkg.sh`;
    - a change to `kinstall-core`, `libktui` or `libkcolor` adds `10_bootstrap:130_kinstall.sh`.
  - Verify:
    - a test edit in `src/system/kdos-tools` prints `42_graphics`;
    - an edit in `src/libs/libkpkg` prints the `120_kpkg.sh` run and `41_system`;
    - an edit in `docs/kdos` prints `41_system`.
- [ ] **R9 · ports/publish fixes (Tier 0, 0.5 d; Tier 1 for withdraw)**
  - Read "Latest" from `HEAD https://github.com/kunaldawn/kdos/releases/latest` (its Location), not
    from the anonymous API. That API's quota ran out on this IP on 2026-11-30.
  - After `--publish`, list every release (authenticated, paged). Fail on an `untagged-*` draft or
    a second `KDOS <tag>`.
  - Log `created prerelease` for binhost and image lanes, and drop the redundant PATCH.
  - Tier 1: `--withdraw <tag>`:
    - deletes the assets in parallel, then the release, then the tag;
    - verifies the result with a paged listing;
    - asks for a confirmation word.
  - Verify: `--dry-run`, and a stand-in run with `KDOS_GITHUB_API` pointed at a local fake.
- [ ] **R10 · Pass commands (Tier 0, written Day 0, run by the owner)**
  - **Pass 1**, after R1, from a container as root:
    1. Delete `build/{fs,mark,cross,iso_root,iso-build,initramfs,initramfs.cpio.gz,ucode,
       ucode.cpio,image-upper,image-work,image-root,image-stage.ok,logs,tmp}`.
    2. Clear `build/snapshots/*` unless a rollback point is wanted. Snapshots cost ~84 GB.
    3. From a terminal: `make build KDOS_BUILDER=kdos KDOS_MAKE_BINHOST=1
       KDOS_ISO_GATE=0 BUILD_ARGS=--fresh`.
    4. Every restart: `make build KDOS_BUILDER=kdos KDOS_MAKE_BINHOST=1 KDOS_ISO_GATE=0
       BUILD_ARGS="--continue-from <phase>"`.

    **Never `make cleanbuild` or `make clean`.** They delete `build/release`, `build/image-ledger`
    and the build log.
  - **Pass 2:** the commands `testing/passplan.sh <pass-1 commit>` prints (R8), each with
    `KDOS_MAKE_BINHOST=1`. The last command adds `KDOS_SDK_IMAGE=1`.

## V — Every port to its latest stable release

The targets below are "at least" values. Each lane takes the newest stable release on the day it
bumps.

| Family | v0.3 |
|---|---|
| Kernel | 7.3.y (7.3.8 today) and perf, with `group = linux` on both. Delete the 5 `kdos.config` symbols 7.3 dropped: IBM_ASM, SATA_INIC162X, PCMCIA_XIRCOM, IPWIRELESS, CACHEFILES_ONDEMAND |
| Firmware and data | The 10 linux-firmware ports (the meta, `firmware-map` and 8 vendor splits) at 202611xx; intel-ucode 20261110; sof 2026.09.2; fwupd and fwupd-snapshot; tzdata 2026f; ca-certificates 3.135; hwdata, iana-etc, debian-dep11 and secdb (V10) |
| Qt | 6.12.1 (29 modules). QtWebEngine **and QtWebView** 6.11.3 (no 6.12 QtWebEngine tarball). PySide6 6.12.1 |
| Plasma / KF / Gear | 6.8.4 / **6.32** (call 7) / 26.08.3 in pass 1 → 26.12.0 in pass 2 |
| Toolchains | LLVM 23.1.6 group, Rust 1.100.1, Go 1.27.5, Node 26.13.1, Ruby 4.0.10, Perl latest. Python 3.15.2 if V1 passes, else 3.14.11 with `series = 3.14`. GHC 9.14.1 and zig 0.17.1 attempted |
| Session, graphics, media | Mesa 26.3.x, PipeWire 1.6.12, WirePlumber 0.5.21, GStreamer 1.28.9, FFmpeg 9.1, Xwayland 24.1.15, wayland-protocols 1.50, GLib 2.90.2, GTK4 4.24.2, dbus 1.16.6, OpenSSH 10.6p2, Vulkan 1.4.369, elogind 257.16 (attempted, against its 13-patch musl set), Limine 12.11.x and zstd 1.6.x (guarded by U2 and U4) |
| Browsers and mail | Firefox ESR, Thunderbird, LibreWolf (with NSS ≥ 3.133 and NSPR 4.41), Chromium from the stable channel: the latest in pass 1, rebuilt in pass 2 only if a newer one shipped |
| Applications | The latest of everything, e.g. LibreOffice 26.8.3.1, GIMP 3.2.8, Krita 6.0.5.1, Blender 5.3.0, OBS 33, digiKam 9.2.0, mpv 0.42.0 |

- [ ] **V1 · Keystones, and test builds before pass 1 (Tier 0, Tue 1 → Wed 2 Dec)**
  - **Setting.** Run only after R1's reclaim, in a chroot over an **overlay** on `build/fs`
    (read-only lower layer, never a full copy). Export `chroot.env`'s flags (memory
    `port-test-needs-tree-flags`). Delete the overlay before pass 1.
  - **The keystones.** Build each one, then its heaviest consumers:
    - Python 3.15.2: `python3-numpy`, `python3-pyside6`, `python3-pyqt6`, `meson`, `libreoffice`;
    - ICU 79: `qt6-qtbase`, `libreoffice`, `nodejs`, `boost`, `webkitgtk`;
    - OpenSSL 4.1.0: `curl`, `openssh`, `python3`, `qt6-qtbase`, `nodejs`;
    - zlib 1.4: `binutils`, `python3`, `libpng`, `rust`, `qt6-qtbase`.
  - A keystone that fails is held: a `series` key and a `ports/holds-v0.3` line. The owner is told
    the same evening.
  - **Test-build every other bump** whose port is on the ISO (`build/image-ledger`) or in
    30_foundation, 31_compilers or 40_lang. Revert the failures (R6) before Thu 3 Dec 18:00.
- [ ] **V2 · Kernel 7.3 and firmware (Tier 0, 1 d + ~1.5 h build)**
  - Bump `linux` and `perf` together.
  - Delete the five config lines, then run `python3 testing/kfscheck.py --only kernel`.
  - Bump the 10 linux-firmware ports together, plus intel-ucode and sof-firmware.
  - Update the 7 docs/kdos and 2 docs/kfs pages that name 7.2.11, `status.md` among them.
  - Verify:
    - `olddefconfig` under `KCONFIG_WERROR=1` is clean;
    - X11's UEFI, BIOS and suspend boots on RC0 pass.
- [ ] **V3 · Toolchains first, then vendor bundles (Tier 0 for pass 1, 1 d)**
  - Bump the LLVM group with spirv-llvm-translator, then Rust, Go, Node, Ruby, Perl and Python
    (per V1).
  - Then rebuild `kdos-fetch` (Debian; its toolchain versions are read from the tree, call 6).
  - Then regenerate every vendor bundle of a bumped cargo, go, npm, python or Haskell leaf.
  - Verify: `make fetch-check` is clean, and each bundle's sha256 is in its recipe.
- [ ] **V4 · Qt 6.12.1 (Tier 1 → pass 1, 0.5 d)**
  - The 29 modules go to 6.12.1. QtWebEngine and QtWebView stay at 6.11.3.
  - Pass 1 is from empty, so the 149 private-ABI users rebuild without being forced.
  - Verify:
    - `make plasmatest` in the dev image passes;
    - `kdos doctor` on RC0 reports no `Qt_6_PRIVATE_API` mismatch.
- [ ] **V5 · Plasma 6.8.4 (Tier 1 → pass 1, 1 d)**
  - Bump the whole set; preflight refuses a mixed one.
  - Rebase Plasma's 57 patches, keeping their `Subject:` lines.
  - Rebuild and test the four KDOS pieces tied to a Plasma release: kdos-discover,
    ksystemstats-kdos, the KWin CRT effect and kdos-welcome.
  - **KF stays at 6.32** (call 7). Update the 11 pages, and README via `make site`, that name 6.8.2,
    and every page that names 6.31.
  - Verify: preflight's family check, plasmatest, and the rig session on RC0.
- [ ] **V6 · Session, graphics and media set (Tier 1 → pass 1, 1 d)**
  - The table above.
  - Verify on the RC0 rig:
    - audio plays (snd-aloop);
    - Haruna plays video;
    - a GL app runs under `--gl`.
- [ ] **V7 · The long tail: everything (Tier 1 → pass 1, 3 d across lanes, Tue 1 → Thu 3 Dec)**
  - Every remaining port in `versions.md` §10.2 goes to its newest stable release:
    - 269 patch, 308 minor, 58 major and 18 date bumps, the 184 library jumps included;
    - minus the V1 holds and call 2's prerelease holds.
  - Lanes split by shelf. A shelf is committed by the owner as soon as it passes `preflight.sh`,
    `kfscheck.py` and `phaseclosure.py`.
  - For each bump:
    - the new `sha256`; `make fetch`;
    - rebase the patches, giving each changed patch a `Subject:` line;
    - remove `rsvg-convert` rasterising if the port has it (57 recipes);
    - check the `kfs.md` flags;
    - write `ports-catalogue.md`'s version with V12's tool.
  - Ports on the ISO go first. A library bump not committed by Thu 3 Dec 18:00 is held for v0.4. A
    leaf may still ride pass 2.
- [ ] **V8 · Gear 26.12.0 (Tier 2, pass 2, 2 d)**
  - Prepare all 247 ports from the packager tarballs of 12-04, and confirm their hashes against the
    public release on Thu 10 Dec before the 18:00 commit.
  - Remove `kcalutils` from 11 ports' depends and add it to `ports/removed-v0.3`.
  - kirigami-addons goes to 1.16.1 (tokodon needs ≥ 1.16.0).
  - Rebase the 33 patches. Update the meta-ports and the catalogue rows.
  - **Go/no-go Wed 16 Dec 18:00.**
    - If pass 2 has not built every Gear port by then, the owner runs `git revert <the Gear
      commit>`. Rehearsed Thu 10 Dec: `gear2612.patch` reversed gives HEAD byte for byte, with
      `kcalutils` back, its `removed-v0.3` line gone, and dragon-media-backend and kissfft gone.
      (`ports/update --revert` cannot do it: it resolves each name in the current tree, where
      `kcalutils` no longer exists.)
    - The 245 recipes then hash as in pass 1, so the 26.08.3 packages are current again and
      nothing rebuilds, provided they are still in `build/binhost`. Pass 2 moves a package whose
      recipe changed to `build/binhost-superseded/`, so move those 26.08.3 files back first (the
      `C:` in their stanzas names them), then run `--phases 70_image`.
  - Verify: an app smoke on RC1 of Kontact, Dolphin, Okular, Kdenlive and Tokodon.
- [ ] **V9 · Browsers (Tier 0)**
  - Firefox ESR, Thunderbird, LibreWolf with NSS and NSPR, and Chromium (stable) are bumped in
    pass 1 like every port. A browser bump that fails is reverted before the build reaches
    44_apps.
  - In pass 2 they are rebuilt only if a newer release shipped. Budget 36.5 port-hours for that.
  - Security respins go up to the tag push on Thu 17 Dec, with `--phases <phase>,70_image
    --rebuild` and `KDOS_MAKE_BINHOST=1`.
- [ ] **V10 · Release data (Tier 0, lands Thu 10 Dec for pass 2)**
  - Refresh:
    - secdb (`src/system/kdos-tools/secdb/vendor.py`);
    - tzdata;
    - ca-certificates (fix its URL template);
    - fwupd-snapshot, debian-dep11, iana-etc, hwdata and mobile-broadband-provider-info.
  - At the cut, refresh only what R5's age limits refuse. D5 rebuilds it.
  - Verify: `kdos cve` on RC1 reports a database less than 30 days old.
- [ ] **V11 · Checker fixes (Tier 1, 1 d)**
  - Write the prerelease and licence `series` holds into recipes:
    - kicad (stable series), cura and curaengine, db 5.3;
    - gtksourceview4 and sonnet-qt5, whose majors are new packages, not bumps.
  - Point chromium at the stable channel, give krita its directory helper, fix ca-certificates.
  - In `kdos-portup`:
    - an oversized group fails instead of being cut (`GROUP_MAX`, `main.c:725`);
    - KF and Gear are grouped by preflight's family rule;
    - **`--revdeps`** prints consumer counts from `/var/lib/kpkg/db/.needs`, used by the Tier 1
      rule.
- [ ] **V12 · Catalogue write mode (Tier 1, 0.25 d)**
  - `python3 testing/bookcounts.py --write` rewrites `ports-catalogue.md`'s version column from the
    recipes. Then `make book-stamp`.
- [ ] **V13 · The 24 flagged pins with nothing newer (Tier 1, 1 d)**
  - Twelve of them are on the ISO, including sudo, cups, tar, avahi and libssh2.
  - For each: carry Alpine's patch, with a `Subject:` line, or record in `kfs.md` why repology's
    range does not apply.
- [ ] **V14 · Sources to the archive (Tier 0, owner, from Thu 3 Dec)**
  - Every new hash goes up with `ports/publish <ports…>`, one yes per batch. Its `sources.idx`
    line is committed with the recipe. About 26 GiB.
  - The pre-push hook refuses without them, so the uploads must finish before the tag push on
    Thu 17 Dec.

## S — Self-hosting: the KDOS SDK image

**Design:**

- One image, `localhost/kdos-sdk:<tag>`, shipped as `kdos-sdk-<tag>.tar.xz` (~600 MB with xz).
- It holds the builder tools, kpkg, and the vendoring toolchains: rust, go, node, ghc and cabal.
- It is a deterministic docker-archive that is also an OCI layout, written without a daemon.
- `ports/sdk.idx` pins it by sha256. The release key is not in git, so the pin is how a clone
  trusts the download.
- `make` picks docker or podman (`KDOS_ENGINE`) and runs with `--pull=never`.
- `KDOS_BUILDER=alpine` keeps the Dockerfile, as the bootstrap from nothing and as the
  reproducibility cross-check.

- [ ] **S1 · Stage the v0.2 SDK root (Tier 0, Day 0, 0.25 d, before R10 empties build/fs)**
  - Copy the SDK closure out of the v0.2 `build/fs` into
    `~/.cache/kdos-portwork/v0.3/sdk-root-v0.2/`: the paths in `sdk.list` (`selfhost.md` §4).
  - Add the `fs/` files as synced, the unowned `/usr/bin/kpkg` and its links, and the kpkg db
    entries. Leave out linux's `boot/` and `lib/modules`.
  - Verify:
    - every path of `sdk.list` exists in the staged root;
    - `tar --numeric-owner --sort=name -cf - -C <root> -T sdk.list | wc -c` is 3,476,992,000.
- [ ] **S2 · Deterministic image writer (Tier 0, Tue 1 → Wed 2, 2 d)**
  - New `script/lib/ociimage.py`, using only the standard library.
    - It writes `manifest.json`, `index.json`, `oci-layout` and `blobs/sha256/*`.
    - Names are sorted, mtimes are `SOURCE_DATE_EPOCH` and owners are numeric. It ends with
      `xz -9 -T0 --block-size=32MiB`.
  - Labels:
    - `org.opencontainers.image.version`;
    - `org.opencontainers.image.revision`;
    - `io.kdos.toolchain.{rust,go,node,ghc,cabal}`.
  - The committed seed list `ports/sdk` is read by a **new** `imageset.py --seeds FILE` mode, which
    preflight runs to check the names.
  - Verify:
    - a selftest writes the image twice and requires byte-identical output;
    - `docker load` (29.x) and `podman load` (5.x) both accept it;
    - `cc`, `kpkg`, `cargo`, `ghc` and `kdosbuild --list` run inside it.
- [ ] **S3 · Engine and Makefile (Tier 0, Tue 1 → Wed 2, 1.5 d — pass 1, S4 and S5 need it)**
  - New `script/lib/engine.sh` picks a real docker (not podman's shim) or podman, and reports
    rootless mode.
  - Under rootless:
    - `HOST_UID` is empty;
    - `--cpu-shares` and `--cpus` are passed only when the cpu controller is delegated;
    - `--userns=keep-id` replaces `--user`.
  - `KDOS_BUILDER ?= kdos`. `KDOS_BUILDER=alpine` keeps `docker build -t os-dev .`.
  - `make sdk-pull` downloads the pinned asset, checks its sha256 and loads it
    (`xz -dc | $ENGINE load`). `make build` pulls once when the image is missing.
  - New targets `make sdk-pull`, `make sdk-load` and `make sdk-shell`. The image alone is
    `make build KDOS_SDK_IMAGE=1 BUILD_ARGS="--phases 70_image --steps 70_image:115_sdk.sh"`; no
    `make sdk` target.
  - Verify: a dry `make build` run under docker, rootful podman and rootless podman.
- [ ] **S4 · Seed `kdos-sdk-v0.2` (Tier 0, owner publish Thu 3 Dec)**
  - Write `kdos-sdk-v0.2.tar.xz` and its `.sha256` with S2 from S1's root. Sign them into a
    `SHA256SUMS` with the release key.
  - The owner publishes it as the prerelease `sdk-v0.2`.
  - Commit the pin in `ports/sdk.idx`: `<sha256> <size> <release> <asset> <ref>`.
  - Verify: in a fresh clone, `make sdk-pull` loads it with no other setup.
- [ ] **S5 · Prove the swap (Tier 0, Thu 3 Dec overnight, ~4–6 h)**
  - **Setting:** a scratch worktree at tag `v0.2`, with S3's `engine.sh` and Makefile applied on
    top (the same files in both runs) and an empty `build/`.
  - **Run (a):** `make build KDOS_BUILDER=alpine KDOS_PKG_STORE=1
    BUILD_ARGS="--fresh --phases 00_cross,10_bootstrap,20_selfhost,30_foundation"`.
  - **Run (b):**
    1. From a container, delete `build/{fs,mark,cross,logs}`. Keep `build/pkgstore`.
    2. Run the same command with `KDOS_BUILDER=kdos KDOS_PKG_STORE=check`.
  - **Verify:**
    - `build/logs/pkgstore-check.log` is absent or empty;
    - **and** `find build/pkgstore -name META | wc -l` did not grow in run (b). A miss under check
      mode is silent, so growth means the keys diverged and the proof failed.
  - **If it fails:** pass 1 runs with `KDOS_BUILDER=alpine`. The SDK still ships, and the owner is
    told on Thu 3 Dec.
- [ ] **S6 · `make fetch` on the SDK (Tier 0, 1 d)**
  - `ports/fetch` uses the SDK when its `io.kdos.toolchain.*` labels equal the tree's
    `ver rust/go/nodejs/ghc/cabal-install`, with `--userns=keep-id` under rootless podman.
  - Otherwise it uses `Containerfile.fetch` while the pin is `kdos-sdk-v0.2`. After that, it falls
    back only with `KDOS_FETCH_BUILDER=debian` (call 6).
  - Verify: in a scratch `KDOS_SRCCACHE`, inside RC1's `kdos-sdk`, regenerate one bundle per
    toolchain and match each recipe's sha256.
- [ ] **S7 · The dev image on the SDK (Tier 0, owner decision, 2–3 d; lands Thu 10 Dec)**
  - `testing/devdeps-image.sh` builds `kdos-devdeps` FROM the SDK, plus the dev closure of the Qt,
    KF and Plasma the tree ships. It replaces `alpine:edge`.
  - Needs:
    - a new `weston` port, or KWin's virtual backend, for the headless AT-SPI dumps;
    - a `duk` CLI from duktape.
  - Verify: `make plasmatest` and `make atspi` pass inside it.
- [ ] **S8 · Release integration (Tier 0, 1 d)**
  - New `script/phases/70_image/115_sdk.sh`, gated by `KDOS_SDK_IMAGE=1`.
    - Two edits: the Makefile's `-e` and the forward in `script/chroot/exec.sh`.
    - It reads `/kdos/build/fs` and writes `build/sdk/kdos-sdk-<tag>.tar.xz`.
  - `ports/publish --release --sdk <path>`:
    - refuses labels that are not the tag and its commit;
    - uploads the image beside the ISO and lists it in the signed `SHA256SUMS`;
    - names the load command in the notes.
  - `script/hooks/pre-push` refuses a `ports/sdk.idx` line whose asset is not in its release, the
    same check `sources.idx` gets.
  - The pin for v0.3 is committed on main after the release (D5).
- [ ] **S9 · Rootless podman and engine-aware scripts (Tier 1, 1.5 d)**
  - Read `KDOS_ENGINE` in:
    - `testing/quick.sh` (its unpinned `alpine` at :90 becomes the SDK);
    - `rig-image.sh`, `devdeps-image.sh`, `session-cost.sh`;
    - `atspi/golden.sh`, `atspi/headless.sh`, `flows/lib.sh`;
    - `siteshots.sh`, `usability.sh`, `bios-boot.sh`;
    - `Makefile:469`.
  - Verify:
    - a rootless-podman build through 20_selfhost;
    - one 70_image run under rootless podman; the 017_stage overlay may need `-o userxattr`;
    - `build/logs` and `build/iso-build` come back owned by the user.
- [ ] **S10 · Retire `kdos-base-test` (Tier 1, 0.25 d)**
  - Delete `testing/prepare_base.py`, `mini_build.py` and `Dockerfile.base`; they run sudo. Point
    `test_runner.py` at the SDK.
- [ ] **S11 · Documentation (Tier 0, 2 d)**
  - The KDOS book:
    - `how-kdos-is-built.md`, `build-system.md`, `developing.md` (machine needs, targets,
      `build/sdk`, call 6's pin rule), `testing.md`, `build-troubleshooting.md`;
    - `how-kdos-differs.md#self-hosting`, `why-kdos.md`, `decisions.md` (a new entry),
      `packaging.md#publishing-a-release`;
    - the glossary, the repository layout, the command index, configuration, `known-gaps.md`.
  - KDOS from Scratch:
    - rewrite `01-preparing/host-container.md`;
    - touch `intro.md`, `sources.md`, `build-tree.md`, `04-chroot/entering.md`,
      `00-front/conventions.md`, `preface.md` and `README.md`.
  - `site/pages/build.md` and `CLAUDE.md`.
  - Correct the false claim that the base keeps the compilers (`how-kdos-differs.md:321`,
    `kdos-command.md:2497`). The base keeps kpkg and gcc's run-time libraries; the first step is
    `sudo kdos update install build-tools`.
  - Then `kfscheck --repin`, `make book-stamp` and `make site`.

## U — The v0.2 → v0.3 update (a release gate)

- [ ] **U1 · Slot image and RC lanes (Tier 0)**
  - **Mon 7 Dec:** run `release-image.sh` over RC0's real root. It has never run over a released
    root; its owner, capability and ACL refusals show up now, not on the 17th.
  - **New `testing/rclanes.sh <dir>` (0.5 d).** It writes three lanes the v0.2 client accepts, for
    an untagged RC:
    1. the recipe tree from `build/image-ports`, packed as `release_tree` packs it and signed with
       `kpkg sign` and the release key; its `TREE` names the commit and no release;
    2. `build/binhost`'s files with their own `kdos-update.idx` (`-` lines, version = the short
       commit);
    3. the output of `release-image.sh … --version <short commit>`.

    U2 and U4 use that directory.
  - **At the cut**, `make release-image TAG=v0.3` (R5) writes `build/release/v0.3/image`, published
    as `image-v0.3`.
  - Verify: the v0.3 index has `image/` lines, and R5 refuses without them.
- [ ] **U2 · The v0.2 client contract, checked on the host (Tier 0, 1.5 d, before RC0)**
  - New `testing/updatecompat.sh`:
    - compile kdos-tools and kpkg from `git archive v0.2 src/`;
    - unsquash the v0.2 ISO into a sysroot whose world file names all 2,446 v0.2 packages;
    - run `fetch --from`, image verify, `check --json` and `apply --dry-run --image` against the
      candidate's directories, through `KDOS_UPDATE_*`.
  - Assert:
    - `B: af1015679c7c…`;
    - both signatures are by the v0.2 keys;
    - asset names stay within the limits;
    - `RELEASE` ≤ 16 KiB;
    - **v0.2's kpkg runs `check --all --brief --root <candidate root>` and exits 0**;
    - the candidate's kpkg accepts the five argument vectors v0.2's `update.c` uses, against a
      scratch root;
    - **every image part decodes with the v0.2 root's own `/usr/bin/zstd`**;
    - **`limine.conf` written by the candidate's `kdos-bootctl` parses under Limine 12.9.0**
      (`limine --print-config` or a boot in U4).
  - It is a `make check` member that skips, with a message, when no candidate exists.
- [ ] **U3 · Port continuity (Tier 0, inside U2)**
  - Every v0.2 package name is a port in the v0.3 tree, or is listed in `ports/removed-v0.3`.
  - Every port is in binhost-v0.3 (R3).
  - No `firmware-*` port is renamed or removed (N6).
- [ ] **U4 · Rehearsal on RC0 (Tier 0, Tue 8 → Thu 10 Dec, ~1 rig day; needs X16)**
  - **Setup:**
    1. Install the preserved v0.2 ISO (`--iso`) with `testing/install-to-disk.sh`, using
       `INSTALL_GROUPS=<heavy group>`.
    2. Boot the disk with network. As root, run `kdos update install --source <small port>` and
       `kdos update install firmware-atheros`.
    3. As the user, run `kdos app install <one id>`, then add one data pack with a `graft`.
    4. `sync`, power off, and only then freeze the qcow2 as the backing file. Tests run on overlays
       (memory `rig-parallel-vms`).
  - **One-slot:** the same setup on a disk too small for two slots, or with `INSTALL_LVM=0` (X16).
  - **The run:** point `tree`, `binhost` and `image` in `update.conf` at U1's RC0 directory on a
    data disk. Update via the CLI, reboot, confirm, roll back.
  - Verify:
    - `VERSION` is RC0's (`0.3+<commit>`) and the kernel is 7.3;
    - the world packages are at their v0.3 versions, `firmware-atheros` included, with its files
      present;
    - `kpkg check --all` is clean;
    - the box and the pack are intact;
    - `df` of both slots and of the ESP;
    - the **Limine menu on the v0.2 ESP (12.9.0) is themed, lists both slots, and each one
      boots**, before and after an accent change in v0.3.
- [ ] **U5 · The release gate (Tier 0)**
  - **(a) RC1, Mon 14 → Thu 17 Dec:**
    - U4 again, through Discover (Refresh → Update → Restart) and through the CLI;
    - a failed trial and a cut network injected;
    - one run on the smallest two-slot layout: 20.5 GiB with `swap = none`, or 24.5 GiB with
      `INSTALL_SWAP` (X16);
    - the one-slot run.
  - **(b) The shipped bytes, Sat 19 → Mon 21 Dec, after the upload and before `release-publish`:**
    1. On fresh overlays of the U4 disks (two-slot and one-slot), attach a data disk holding
       `build/release/v0.3/{kdos-ports.tar.xz,.sig,kdos-update.idx,.sig}`.
    2. Set `tree`, `binhost` and `image` in `update.conf` to it. The index's `releases` line pulls
       every bundle and package from the public `image-v0.3` and `binhost-v0.3-NN` prereleases.
    3. Run the full CLI update, reboot and confirm, plus one rollback, with U4's checks.
  - **(c) After `release-publish`, Tue 22 Dec:** a fresh overlay with no `update.conf` runs
    `sudo kdos update fetch && kdos update check --json`. It must show lane `image`, version
    `v0.3`.
- [ ] **U6 · Trust continuity (Tier 0, 0.1 d)**
  - Sign everything with `ccb53bac7fdba3cd` and `68d153e8bd271d30`.
  - The keys reach the builder container by bind mount, never baked into the SDK.
  - Never `--unsigned`.
- [ ] **U7 · v0.3 client fixes, for v0.4 (Tier 1, 2.5 d)**
  - Judge installed-app coverage under the **target** release's `B:`. Today `update.c:4584,4722`
    call `build_env_for(NULL)`; `:5433` already uses the target.
  - Add a stall limit and Range resume to image bundles (`image.c:741-790`), as `relidx.c` already
    has.
  - Print, record and show in Discover the world packages a release drops (`update.c:4332`).
  - Verify: a selftest case for each.
- [ ] **U8 · Slot growth (Tier 0, with R7)**
  - The v0.3 base plus a heavy world set must fit a slot sized at v0.2 install time. The image lane
    has no room check: measure it. U5's smallest-layout run proves it.
- [ ] **U9 · "Coming from 0.2" (Tier 0, in D4)**
  - The download is a full image of about 2 GiB, plus the user's apps.
  - After Refresh, installing apps is refused until the update is applied. A rollback leaves the
    v0.3 tree on the v0.2 slot.
  - What one-slot machines see, as measured in U5.
- [ ] **U10 · Ship the ISO's signed image manifest (Tier 2, 1 d)**
  - Write it to `/var/lib/kdos/image/MANIFEST`, so fresh v0.3 installs get deltas in v0.4.

## B — The boxed catalogue: complete and robust

**Files:**

- `src/system/kdos-appbox/`: `catalogue`, `catalogue.c`, `store.c`, `launchers.c`, `box.c`,
  `keeper.c`;
- `src/system/kdos-boxsock/main.c`;
- `src/system/kdos-tools/app.c`;
- `src/desktop/kdos-discover/`: `featured.json`, `KdosBackend.cpp`;
- `src/system/kinstall-core/probe.c`;
- `testing/appsweep.sh`.

**Docs:** `docs/kdos/04-programs/kdos-appbox.md`, `02-user-guide/applications.md`, `kinstall.md`,
`discover.md`, `kdos-command.md` and `known-gaps.md`.

- [ ] **B1 · Default selection, featured list, groups (Tier 0, 1 d)**
  - The installer preselects no boxed app (`probe.c:2026-2085`). Its default, `essential`
    (Zathura), duplicates Okular.
  - `featured.json` allows `kdos-ports` resources. It features native prebuilt apps (Krita,
    Blender, VLC, GIMP, Endless Sky) and no GTK 4 row.
  - Each group holds what its description promises.
  - Verify: Discover's `featuredIcons` and `featuredComplete` tests, and the installer's probe test.
- [ ] **B2 · One name rule (Tier 1, pass 2)**
  - `kb_name_ok` in libkbase: 1–63 characters of `[A-Za-z0-9._-]`, the first a letter or digit.
    Used by kdos-appbox, kdos-packd, kdos-boxsock and ksvc.
  - Add a `_x` case to `boxtest.c`.
  - libkbase reaches the shipped kpkg and kinstall only through R8's 10_bootstrap runs.
  - Verify: `strings build/fs/usr/bin/kpkg` on RC1 shows the new code.
- [ ] **B3 · Runtimes and theme (Tier 1, 0.5 d)**
  - Add the Debian package `breeze-gtk-theme` to the catalogue's `base` box layer
    (`catalogue:169`) and drop it from `rt-gtk` and `rt-qt`. It costs box size, not ISO size.
  - Okteta (until N8) and KStars get a Qt 5 platform theme or `rt-qt`. Sonic Pi moves to `rt-qt`.
  - Correct `catalogue:56-58`.
  - Verify: B8's luminance check against the session theme.
- [ ] **B4 · Re-install and apps-pending (Tier 1, 0.75 d)**
  - Reinstalling an existing box over the same image exits 0.
  - kinstall writes `apps-pending` owned by the created user, so `kdos app install --pending` can
    clear it.
- [ ] **B5 · GitHub rows without the API (Tier 0, 0.75 d)**
  - Resolve the tag from the `github.com/<repo>/releases/latest` redirect, and build asset URLs
    from a template.
  - Accept a tag prefix (Bitwarden's `desktop-v*`).
- [ ] **B6 · Pin Debian (Tier 0, lands Thu 10 Dec for pass 2)**
  - Set `snapshot = <date>` and `image base debian:trixie-<date>-slim`.
  - The uninstall messages and `catsizes.py` follow the pin. Add `Acquire::Retries`.
  - RC1's sweep tests the pinned snapshot.
- [ ] **B7 · Stale comments and tests (Tier 1, 0.25 d)**
  - GLX is on. Fix `catalogue:70-71,192-193` and the skip pattern at `appsweep.sh:249`.
  - Retarget `appbox-smoke.sh`, or delete it along with its `testing.md` line.
- [ ] **B8 · Proof (Tier 0, 2.5 d + two ~3.5 h rig passes)**
  - **`testing/catcheck.py`** (static, needs network, no VM) checks for every row:
    - its chain resolves at the pinned snapshot;
    - its launcher or command is shipped;
    - each vendor source answers;
    - its toolkit matches its runtime.
  - **A store lane in `appsweep.sh`:**
    - takes the ids from `kdos-appbox catalogue` and installs each;
    - waits for the window with `kdos hey list`;
    - checks the screenshot's luminance against the theme;
    - checks the GPU driver in `/proc/<pid>/maps`, and a PipeWire node for audio rows;
    - probes the portal dialog, the tray and notifications.
  - Pass 1 runs on RC0; pass 2 runs on RC1 with `--gl`.
- [ ] **B9 · Electron (Tier 1, 1.5 d)**
  - Detect Electron at genlaunchers time (a `chrome-sandbox` or `app.asar` beside the binary) and
    set `ELECTRON_OZONE_PLATFORM_HINT=auto` on `rt-electron`.
  - Measure `--disable-setuid-sandbox` in place of `--no-sandbox`. Nested user namespaces work in
    rootless podman.
- [ ] **B10 · Popular free rows (Tier 1, 1.5 d)**
  - Joplin, Bruno, LocalSend, Vesktop and Bitwarden.
  - New catalogue keywords `grant <id>` and `args <id>`.
- [ ] **B11 · Automatic runtime for Debian-lane apps (Tier 1, 1.5 d)**
  - Simulate the install in `kdos/base` and choose `rt-gtk`, `rt-qt` or `rt-kde` from what it
    pulls. This fixes the look of ~1,500 offered apps.
- [ ] **B12 · Discover and look parity (Tier 1, 1.5 d)**
  - Ship the DEP-11 64×64 icons (7.4 MB, counted in R7).
  - Bind the host's fonts read-only into boxes.
  - Give boxes the host's hostname, so X11 titles lose `<@box.host>`.
  - Add the system-bus apps to `debian-exclude`: nm-connection-editor, gnome-firmware,
    gnome-power-manager, corectrl, mintstick and gnome/mate-control-center.
- [ ] **B13 · Tray proof (Tier 1, 0.5 d rig)**
  - A boxed StatusNotifierItem shows its icon and its menu.
- [ ] **B14 · Vendor sources and the labelled sets (Tier 2, 2.5 d + sweep)**
  - **New source kinds:**
    - E2: a vendor `.deb` URL, with an optional sha256;
    - E3: a vendor apt repository with a pinned key fingerprint, which brings signatures and
      updates.
  - **Proprietary, labelled.** Fetched on the user's machine, never hosted by KDOS. Each row has an
    `about` licence line that Discover and `kdos app` show before installing.
    - Google Chrome, Microsoft Edge, VS Code;
    - Discord, Spotify, Zoom, Slack;
    - Obsidian, 1Password, Sublime Text, Opera.
  - **Free, from vendor sources, with no proprietary label:** Brave, Signal and Element.
  - Verify: catcheck, then a sweep of both sets. The licence line appears before the download.
- [ ] **B15 · Gaming boxes (Tier 2, 2–3 d + the owner's desktop on Tue 8 or Wed 9 Dec)**
  - A new `rt-gaming` runtime: Vulkan, `i386` multiarch, and Mesa from trixie-backports or newer.
  - Steam (`repo.steampowered.com`; pressure-vessel's nested user namespaces), Heroic, and Lutris
    (the first app on `rt-wine`).
  - A catalogue group `gaming`.
  - Verify: on RC0 on the owner's desktop, Steam starts a free game, and the game shows MangoHud's
    overlay (N4).
- [ ] **B16 · `kdos app update` (Tier 2, 2.5 d)**
  - Rebuild a box's chain at a new snapshot or deb release, keeping its profile.
  - A per-row image digest lets Discover show "update available".
- [ ] **B17 · Retire BleachBit; demote the GNOME duplicates (Tier 1, 0.25 d)**
  - baobab, simple-scan, gnome-chess, quadrapassel, pcmanfm and xarchiver stay offered, but leave
    the featured list and the groups.
- [ ] **B19 · Discover says how each app installs (Tier 0, owner request, 1.5 d, pass 2)**
  - Every app shows one install-method label, in the list rows, on the app page next to the
    Install button, and as a Discover filter. The labels come from `originOf()`
    (`src/desktop/kdos-discover/model/KdosParse.cpp`) and `KdosBackend::originName()`:

    | Method | Label | One-line explanation on the app page |
    |---|---|---|
    | `kdos-ports`, prebuilt available | **Prebuilt** | Downloads a ready-made KDOS package, signed by the release |
    | `kdos-ports-source`, or a port with no prebuilt for this release | **Built from source** | Compiles on this computer; it takes longer and needs the build tools |
    | `kdos-store` / Debian lane / catalogue row | **Box app** | Runs in its own container with a Debian userland; built on this computer the first time |
    | A B14 proprietary row | **Box app · Proprietary** | Same, and downloaded from its vendor under the vendor's licence (the `about` line) |
    | `kdos-packs` / `medium` | **Pack** | Unchanged meaning, clearer name |

  - When an app is offered by more than one method (a native port and a box row), the app page
    lists both, with the native prebuilt first.
  - The install confirmation repeats the method. `KdosPlan.cpp`'s summary already counts
    prebuilt against built packages, so a mixed plan says "installs 12 prebuilt, builds 2 from
    source".
  - `kdos app` and `kdos update install --dry-run` print the same words on the command line.
  - Docs: `discover.md`, `applications.md`, `getting-started.md`. The site's tour shot of
    Discover is retaken in X15.
  - Verify:
    - a Discover unit test maps every `Lane` to its label;
    - plasmatest passes;
    - on the RC1 rig, one app of each method is photographed with its label;
    - an AT-SPI golden carries the label text.
- [ ] **B20 · The catalogue and its groups, revised end to end (Tier 0, owner request, 1.5 d)**
  - One pass over `src/system/kdos-appbox/catalogue` and `ports/groups` together, so that one
    list of groups covers native ports and box apps:
    - every group has a description that matches its contents;
    - a native port and a box row never sit in a group for the same job unless the box is the
      only way;
    - the B10, B14 and B15 rows and the N8 `kde-extras` and N4 `gaming` groups are placed.
  - Discover's categories follow the same groups, so a user browsing "Graphics" sees prebuilt,
    source-built and boxed apps together, each with its B19 label.
  - Write the resulting table, group → apps → method, into `applications.md`.
  - Verify: B8's catcheck plus `imageset.py --check`; every catalogue row and every port named by
    a group exists.
- [ ] **B18 · Tarball, zip and AppImage sources (Tier 2, 3 d)**
  - Telegram, Zotero, Prism Launcher, Anki, Logseq, Tor Browser, Postman and the JetBrains IDEs.

## N — New native ports

**Each new port needs:**

- a recipe on its shelf (`ports/shelves`);
- phase wiring, checked by `phaseclosure.py`;
- a `kfs.md` when needed;
- `ports/publish` and its `sources.idx` line;
- `make book-stamp`.

Test-build each in the dev image first (memory `musl-port-traps`).

- [ ] **N1 · YouTube in Haruna, mpv, PlasmaTube and AudioTube (Tier 0, 1 d)**
  - New ports: `quickjs-ng` (shelf `lang`) and `python3-yt-dlp-ejs` (shelf `python-libs`, through
    the npm vendor lane).
  - `yt-dlp` moves in lockstep with them and depends on both.
  - `/etc/yt-dlp/config` sets `--js-runtimes quickjs`.
  - Verify: on the rig, with network, Haruna plays a YouTube URL.
- [ ] **N2 · Indian-language input (Tier 1, 2 d)**
  - `m17n-lib`, `m17n-db` and `fcitx5-m17n` on the base.
  - New ports `fcitx5-table-other` and `fcitx5-sayura` on the `input` shelf.
  - New group `lang-in` in `ports/groups`: the two ports above plus fcitx5-gtk, as
    `lang-zh/ja/ko` are built.
  - The installer asks for no locale. It preselects `lang-in` for the XKB layout `in` and for the
    zone `Asia/Kolkata`: new `lang_map` rows in `kinstall-core/probe.c`, which needs R4.
  - `session-common.sh`'s fcitx5 profile gains m17n items (`m17n_hi_inscript`, `m17n_ta_tamil99`)
    when the engine is present. T3 rewrites its comment at :167.
  - Verify: on the rig, type Hindi (Inscript and phonetic) and Tamil in Kate.
- [ ] **N3 · VPN (Tier 1, 1.75 d)**
  - `networkmanager-openconnect` (`--without-gnome`), with plasma-nm built with
    `BUILD_OPENCONNECT=ON` at V5's Plasma version.
  - `vpnc` and `networkmanager-vpnc`.
  - Both on the base. Remove their known-gaps rows.
- [ ] **N4 · Gaming tools (Tier 1, 2.25 d)**
  - `gamemode`: its sd-bus provider is basu if the build allows, otherwise a patch offered
    upstream.
  - `mangohud` and `winetricks`.
  - A native group `gaming` in `ports/groups`. The boxes live in B15's catalogue group.
- [ ] **N5 · VM guest integration (Tier 1, 3 d + owner VM runs)**
  - New ports:
    - `virtualbox-guest-additions`: the utilities and services, no kernel module build;
    - `spice-vdagent`;
    - `open-vm-tools`.
  - **`kdos in-vm --name`** prints `qemu`, `virtualbox`, `vmware`, `hyperv` and so on from
    `sys_vendor`. It goes in kdos-tools' `machine.c`, not libkbase. Document it in
    `kdos-command.md` and the completion.
  - Each rcS service starts only in its own hypervisor. spice-vdagent also needs
    `/dev/virtio-ports/com.redhat.spice.0`.
  - Verify:
    - on the rig with `--spice` (X16), only spice-vdagent runs, and the clipboard and resize work;
    - the owner checks VirtualBox and VMware (H2).
- [ ] **N6 · Laptop firmware on the medium (Tier 1, 1 d + 70_image)**
  - Move ath10k/11k/12k, qca, brcm and cypress, and a Cirrus+TI amplifier set out of
    firmware-misc, into packages on the base.
  - Change `fw_vendor()` identically in all the `firmware-*` `build.sh` files and in
    `firmware-map`. No v0.2 `firmware-*` port is renamed or removed (U3).
  - About +88–99 MiB, admitted through R7.
  - Verify:
    - no file is owned twice;
    - `kdos firmware sync --dry-run` names the new ports.
  - Update the release text's "What it needs" and `known-gaps.md`.
- [ ] **N7 · Guest 3D (Tier 1, 0.75 d + qemu rebuild)**
  - `virglrenderer`, and qemu built with `--enable-virglrenderer`.
- [ ] **N8 · KDE apps outside Gear (Tier 1, 1.3 d)**
  - Okteta, Krusader, Kid3 and KPhotoAlbum, in a new group `kde-extras`.
  - Okteta's box row leaves the featured list and the groups.
- [ ] **N9 · EasyEffects 8 and lsp-plugins (Tier 1, 1.5 d)**
  - Qt 6 and KF6. It replaces the Debian GTK box row.
- [ ] **N10 · nextcloud-desktop and podman-compose (Tier 1, 1.5 d)**
- [ ] **N11 · Printers and more input (Tier 1, 1 d)**
  - `epson-inkjet-printer-escpr` and `escpr2`.
  - `fcitx5-unikey` and `fcitx5-table-extra`.
- [ ] **N12 · Tier 2 "could" ports**
  - libvpl and vpl-gpu-rt, pam_u2f, fish, tor, fcitx5-rime and chewing, v4l2loopback (inside
    `linux`), qpwgraph.
  - **Owner 2026-12-07:** stellarsolver and KStars, emacs (pgtk), ECL and maxima, subversion and
    mercurial, and godot go to v0.4.
- **Not in v0.3:** DXVK and vkd3d-proton (they need a mingw-w64 toolchain), and gamescope.

## T — KDOS's own tools

- [ ] **T1 · `kdos report` (Tier 0, 2 d)**
  - One redacted bundle holding:
    - the version, `doctor --json` and `kinstall --dump probe`;
    - bootctl status and `slot.json`;
    - `lspci -nnk`, `lsusb` and the kernel command line;
    - the tails of dmesg, `/var/log/messages`, `sddm.log`, `wayland-session.log`,
      `/run/kdos-svc.*.log` and the ksvc logs;
    - the firmware-sync dry run.
  - Users, hosts, MACs, IPs and SSIDs are redacted. Run under sudo, it adds the root-only parts.
  - A button on the Health KCM.
  - Verify: a selftest on a fixture root; the bundle contains no string from a planted secret
    list.
- [ ] **T2 · Completion and a drift test (Tier 1, 1 d)**
  - `fs/usr/share/bash-completion/completions/kdos` offers `remove` and `removable` after
    `kdos update`, and the options of each `kdos update` verb.
  - New `testing/clicheck.py` compares each CLI's usage verbs with its completion.
  - Fix `kdos-command.md:115`.
- [ ] **T3 · Wrong comments (Tier 1, pass 2)**
  - `src/art/kdos-bb/src/main.c:98`;
  - `src/system/kdos-tools/app.c:381-383`;
  - `session-common.sh:167-168`, with N2;
  - the orphaned block at `kinstall-core/install.c:2638-2650`.

  Then sweep for more.
- [ ] **T4 · Recipe hygiene (Tier 1, folded into V7)**
  - gzip gets `depends = less`.
  - gnutls drops `sed -i` for a flag, measured against its readelf check. Preflight refuses
    `sed -i` and `perl -pi` in any `build.sh`.
  - caddy's Caddyfile moves beside its recipe.
  - The 57 icon rasterisers are dropped as they are bumped, and preflight refuses new ones.
- [ ] **T5 · Discover resumes a running update job (Tier 1, 1 d)**
  - The KDOS backend calls `kdos-sysupdated`'s `ListJobs` on start.
- [ ] **T6 · Binhost cache prune and a parallel `kpkg check` (Tier 1, 1.5 d, pass 2)**
  - Keep only the files the index names.
  - `kpkg check` hashes with N workers. It takes 241 s on one core today, and runs on every slot
    apply. It says "unreadable" for a file it cannot read.
  - **Additive only:** no change to an existing verb's arguments, exit codes or output (frozen
    contract).
  - Ships through R8's `120_kpkg.sh` run. Verify with `strings build/fs/usr/bin/kpkg` on RC1.
- [ ] **T7 · `FETCH_JOBS ?= 8` (Tier 1, 0.1 d)**
- [ ] **T8 · CI (Tier 1, 1 d)**
  - `.github/workflows/checks.yml` on push and on PRs: selftest, preflight's tree-only checks,
    docscheck, anchorcheck, booknav, kfscheck and sitecheck.
  - It runs on a hosted runner; it needs no SDK.
- [ ] **T9 · KDE patches and rule 5 (Tier 1, 0.5 d)**
  - Each of the 73 KDE patches gets "offered upstream: <MR>" or "KDOS-only: <reason>" in its
    `kfs.md`.
  - A kfscheck rule enforces it.
- [ ] **T10 · Tier 2 tools**
  - `kdos search` across ports, the catalogue and groups, offline.
  - One CLI convention across kpkg, ksvc, kdos-pack, kdos-appbox and kdos-boxsock, checked by
    `clicheck.py`: `--help` prints to stdout and exits 0, a usage error exits 2, errors go to
    stderr.
    - **For kpkg, additive only:** v0.2's `update.c` verbs keep their exit codes.
  - A `kdos(1)` man page generated from `kdos-command.md`.
  - zsh completions.

## X — Usability and look and feel

- [ ] **X1 · The three checks never run (Tier 0, 0.5 d rig on RC0)**
  - Thunderbird in Europe/Berlin: account setup and Calendar.
  - The installer's progress while it installs `lang-ja` and one more group, filmed.
  - Kate's Print to File writes `~/print.pdf`.
- [ ] **X2 · Installer (Tier 1, 1.5 d)**
  - A "Connect to a network" button on the Applications page, opening `kcm_networkmanagement`
    through QProcess.
  - Region formats from the time zone's country: `plasma-localerc [Formats] LANG=en_<CC>`, taken
    from `zone1970.tab`.
  - Reword "binary host" and "prebuilt" for end users.
- [ ] **X3 · Guest crashes under `-cpu host` (Tier 0, 1 d soak, needs X16)**
  - Soak RC0 with `-cpu host` and with `-cpu host,-svm`.
  - Then fix the cause, or change the command in `site/pages/download.md:107` (then `make site`)
    and `getting-started.md:135`, or add a known-gaps entry.
- [ ] **X4 · Make It Yours fetches the index itself (Tier 1, 0.75 d)**
  - It calls `kdos-sysupdated`'s `CheckNew` over D-Bus, and rereads the groups when that ends.
- [ ] **X5 · Screen reader at the login screen (Tier 1, 2 d)**
  - The greeter's speech-dispatcher gets an audio path.
  - A "KDOS Live (screen reader)" entry on the **ISO's** Limine menu starts Orca for the live user.
    The ISO carries its own Limine, so this is not v0.2's ESP.
  - Verify: snd-aloop capture on the rig.
- [ ] **X6 · Quick visible fixes (Tier 1, 1 d)**
  - The lock screen's Virtual Keyboard works with fcitx5, or is hidden.
  - The `setup.tui` route runs a real subcommand.
  - KSystemLog reads logs that are `0640 root:wheel`.
- [ ] **X7 · AT-SPI goldens (Tier 1)**
  - On RC0, write `testing/atspi/goldens` with `--update` for:
    - Welcome pages 85 and 95;
    - both plasmoids;
    - the key card;
    - the installer past its first page.
  - On RC1, F2's Welcome page.
- [ ] **X8 · HiDPI pass (Tier 1, 0.5 d rig)**
  - 3840×2160 at scale 2: the Limine menu, the splash, the KSplash handover, the greeter, the
    installer and the marks.
  - Any change to `kcol_limine_conf` or to bootctl's entry writer is checked on a 12.9.0 ESP too.
- [ ] **X9 · Small-memory boots (Tier 1, 0.5 d rig, needs X16)**
  - 2 GB and 3 GB, live and installed.
  - Record the honest minimum in the book, on the download page and as an installer warning.
- [ ] **X10 · Opt-in captive-portal detection (Tier 2, 0.5 d)**
  - Off by default, offered on the Privacy page.
- [ ] **X11 · Installed-system paths (Tier 0, 2 d + rig on RC0, needs X16)**
  - `install-to-disk.sh` with `INSTALL_LUKS=1` on the LVM A/B layout, on UEFI and on BIOS
    (`--seabios`). Boot each, type the passphrase over VNC, and run an A/B trial.
  - One plain one-slot install (`INSTALL_LVM=0`).
  - Run flows 02 and 03: the password login and the logout.
  - One NVMe target (`--disk-if nvme`).
  - If LUKS fails after Thu 10 Dec, the tick box is hidden for v0.3.
- [ ] **X12 · Use-sweep of the base apps (Tier 1, 1.5 d rig on RC1)**
  - Open, play, save and print in Dolphin, Kate, Okular, Haruna, KolourPaint, Skanpage, Discover,
    the browser and print-to-PDF.
- [ ] **X13 · Dual boot (Tier 2, 1.5–2 d)**
  - Limine EFI chainload entries for the loaders found on the ESPs, such as
    `EFI/Microsoft/Boot/bootmgfw.efi`.
  - The entries must parse under Limine 12.9.0.
  - Verify: the rig, with a fake Windows ESP.
- [ ] **X14 · Tier 2 look items**
  - The Welcome tour cut to about 10 pages.
  - A fixed neutral brand-mark set from `genmarks.py`.
  - A KDOS install icon instead of Breeze's green one.
- [ ] **X15 · The site gallery (Tier 0, on RC1)**
  - One `testing/siteshots.sh` run retakes every shot. That includes the eight accent heroes,
    which disagree today: Bone has no Sleep button.
  - Also take the festive shots for the news page.
- [ ] **X16 · Rig knobs (Tier 0, 0.5 d, before Mon 7 Dec)**
  - `testing/vnc-shot.py` gains:
    - `--iso PATH`, `--mem SIZE`, `--cpu MODEL`;
    - `--seabios`;
    - `--disk-if virtio|nvme`;
    - `--spice`: a SPICE server plus a virtio-serial `com.redhat.spice.0` port.
  - `testing/install-to-disk.sh` gains `INSTALL_LVM` and `INSTALL_SWAP`.
  - Document them in `testing.md`.

### F — The festive set (opt-in, Tier 1)

- [ ] **F1 · Winter wallpapers (1 d)**
  - New SVG generators in `src/art/kdos-addons/genaddons.py`, drawn from `KCOL_SCHEMES`.
  - Light and dark variants for all eight accents.
  - Installed, never set by default.
- [ ] **F2 · `kdos season` and the December Welcome page (2.5 d)**
  - `kdos season on|off|status` in kdos-tools, modelled on `kdos phosphor`.
    - It records every key it changes, and touches only KDOS-owned values. `off` restores them
      exactly.
    - It sets the winter wallpaper of the current accent, the snow wallpaper if chosen, the winter
      sound theme, and the snow splash if chosen (F5).
  - A Welcome page `05-Season.qml` shows only in December, and only offers the switch.
  - Nothing changes by date. After 6 Jan, a machine whose season is on gets one "Put the holiday
    look away?" notice.
  - Docs: `kdos-command.md`, `design-language.md`, the Welcome page table.
  - Verify: a selftest proves that `on` then `off` leaves every recorded key byte-identical.
- [ ] **F3 · Animated snow wallpaper `org.kdos.snowfall` (2 d)**
  - A Plasma wallpaper package in kdos-addons: the accent's winter picture with QtQuick.Particles
    flakes, coloured from `Kirigami.Theme`.
  - Static under `AnimationDurationFactor=0`, and paused behind maximised windows.
  - Verify: its llvmpipe CPU cost on the rig (`session-cost.sh`). If it is over budget, the switch
    offers it only with GPU acceleration.
- [ ] **F4 · Winter sound theme `kdos-winter` (0.75 d)**
  - `src/system/kdos-tools/sfx.c`: a `--voice winter` set, with a public-domain Jingle Bells login
    phrase and a bell blip.
  - `src/art/kdos-sounds/build.sh`: a second render into `/usr/share/sounds/kdos-winter`.
  - A new `src/art/kdos-sounds/winter.theme`, installed as that theme's `index.theme`, with
    `Inherits=kdos,ocean,freedesktop`.
  - Selectable in System Sounds and through `kdos season`.
- [ ] **F5 · Opt-in snow boot splash (Tier 1, 2.5 d; owner 2026-12-10: decided on the RC1 gate,
  Fri 18 → Tue 22, and disabled before the Wed 23 cut if RC1's UEFI or BIOS boot is not clean)**
  - A new splash motion word `kdos.splash=snow`, written by bootctl only after `kdos season on`.
    Its end state is Modern's settled frame.
  - The greeter background comes from the winter wallpaper, through kdos-powerd's copy.
  - v0.2's splash falls back to Modern on an unknown word (`kdos-splash.c:1344-1345`), so a
    rollback stays safe. The entry must parse under Limine 12.9.0.
  - Verify: UEFI and BIOS boots on RC1, a rollback to the v0.2 slot, and the Limine menu on a
    12.9.0 ESP.

## P — The public front door

- [ ] **P1 · Issue forms, SECURITY.md, CONTRIBUTING.md (Tier 0, 1 d)**
  - Forms in `.github/ISSUE_TEMPLATE/`:
    - a bug report that asks for the `kdos report` file (T1), the release, and live, installed
      or VM;
    - a hardware report;
    - a feature request;
    - a `config.yml` linking the known gaps, the FAQ and Discussions.
  - `SECURITY.md`: the supported releases, private vulnerability reporting, and security fixes
    shipped as point releases (call 11).
  - `CONTRIBUTING.md`: writing-ports, the hard rules, `core.hooksPath`, and that the owner commits.
- [ ] **P2 · Owner settings (Tier 0, owner, minutes)**
  - Turn on Discussions (Q&A and Hardware reports) and private vulnerability reporting.
  - Repository topics, and homepage `https://kdos.dev`.
  - Confirm that Pages stays on GitHub Actions.
- [ ] **P3 · Site (Tier 0 / 1)**
  - Tier 0:
    - `site/news/v0.3.md`, presenting the Winter edition and the festive opt-in;
    - the download and specs facts (`make site`);
    - a "Tested on" list from H1, on `site/pages/specs.md` and `status.md`.
  - Tier 1: a privacy statement (no telemetry).
  - Tier 2: an Atom feed for `/news/`.

## D — Docs, books and the cut

- [ ] **D1 · Stale pages, now (Tier 0, 0.5 d, before pass 1)**
  - `status.md:37-40,119,222` and `known-gaps.md:1177-1180,965-968`: image-v0.2, oomd's "real
    machine", the LVM layout.
  - `developing.md:1149-1170`: the image is mandatory, and `--prev` is unusable from v0.2.
  - `how-kdos-differs.md:321` and `kdos-command.md:2497` (S11).
  - `writing-ports.md`, against the 57 rasterisers (T4).
  - `installation.md`'s LUKS caveat, until X11 proves it.
- [ ] **D2 · Version sweep (Tier 0, by Thu 10 Dec for pass 2)**
  - Every page that names 7.2.11, 6.8.2, 6.31 or Gear 26.08, and `ports-catalogue.md` (V12).
  - A version that changes after Thu 10 Dec rides D5's book rebuild.
- [ ] **D3 · Gaps and status (Tier 0, by Thu 17 Dec)**
  - Every closed gap is **removed** from `known-gaps.md`, not marked.
  - `status.md`'s release line and rows say what was measured.
  - `testing.md`'s "What is not tested" follows U5.
- [ ] **D4 · `ports/RELEASE` (Tier 0, by Thu 17 Dec)**
  - Sections "What's new in 0.3", "Known issues" and "Coming from 0.2" (U9), within 16 KiB.
    What's New shows it after the first update any machine has applied.
- [ ] **D5 · The cut checklist (Tier 0, Thu 17 → Tue 22 Dec)**
  1. The last pass is green. Every gate passes: R3, U2/U3, R7, `kdos cve`. `make check` passes.
  2. `make book-data BUILDFS=build/fs`, `make site`, `make sitecheck`.
  3. The owner commits D2–D4 together with the deletion of `plan.v0.3.md`, `plan.site.md` and
     `plan.site.impl.md` (owner 2026-12-10), copies kept in `~/.cache/kdos-portwork/v0.3/`. No
     untracked file stays, because one sets `KDOS_GIT_DIRTY` and drops the release name.
  4. **Owner:** tag `v0.3` on the `release/v0.3` commit and push the tag. This closes the respin
     window.
  5. `git switch --detach v0.3`. `git status --porcelain` prints nothing.
  6. Rebuild the book ports and the image from the tag, with whatever
     `testing/passplan.sh <RC1 commit>` prints. At least:
     ```
     make build KDOS_MAKE_BINHOST=1 KDOS_SDK_IMAGE=1 BUILD_ARGS="--phases 10_bootstrap,41_system,70_image --steps 10_bootstrap:000_file_system.sh"
     ```
     41_system rebuilds `kdos-doc` and `kdos-kfs`, whose hashes moved with D2–D4 and book-data.
     The 70_image log shows `names release v0.3`.
  7. `make release-image TAG=v0.3`, then `make release-check TAG=v0.3`, then `make book`.
  8. `make release TAG=v0.3 PUBLISH_ARGS=--dry-run`, then **Claude** (owner 2026-12-10, after the
     owner's yes): `make release TAG=v0.3` (~13 h; resume on a 422). The draft is titled
     `KDOS v0.3 — Winter edition`.
  9. U5 (b) on the uploaded bytes. Then **Claude**, after the owner's yes: `make release-publish
     TAG=v0.3`. Then U5 (c),
     and check Latest, the download and the signatures as for v0.2.
  10. **Owner:** merge the PR to main (kdos.dev deploys); confirm no Jekyll run. Commit the
      `ports/sdk.idx` pin for `kdos-sdk-v0.3` on main.
  11. Keep `build/release/v0.3/image/` and a copy of the released root (`build/fs` at the tag) in
      `~/.cache/kdos-portwork/v0.4/v0.3-artefacts/`, with their sha256. They are v0.4's `--prev`
      and `--prev-root`.
- [ ] **D6 · DistroWatch and the announcement (Tier 0, owner, Tue 22 Dec)**
  - Once `/news/v0.3/` is live, email `distro@distrowatch.com` with the version, the announcement
    link and the ISO link.
- [ ] **D7 · After the books rewrite (Tier 0, with the next pass)**
  - Rebuild the ports whose recipes changed since `4777863eb`: `testing/passplan.sh 4777863eb`
    prints the commands. The set includes `qt6-qtwayland` and `python3-ytmusicapi`
    (held at 1.12.2, the version AudioTube 26.08.3 names).
  - Then `make book-data BUILDFS=build/fs`, and commit `docs/kfs/data`.
  - `gst-plugins-base` owns `libgstcdparanoia.so` in pass 1's tree; `pdf4qt`'s OCR is off.
  - `kdos-splash.c`'s hold comment gives KWin's first frame as 0.6 to 0.7 s (greeter) and 1.0 to
    1.1 s (live session) after master, and then 0.6 to 1.8 s for the margin. Measure on the rig
    and make the two agree, with `src/art/kdos-splash/kfs.md` and `boot-and-init.md`.
  - `known-gaps.md`, "The applications from their publishers": say which of the 30 rows have
    been opened in a box on a KDOS machine once B's rig runs exist.
  - The facts in both books that need the rig or the network to confirm are listed in
    `~/.cache/kdos-portwork/v0.3/books-unsettled.md`.

## L — The live ISO's everyday apps (owner, 2026-12-01, revised after measurement)

The measurements are in `~/.cache/kdos-portwork/v0.3/liveapps/`: `measure.md`, `upstream.md`, `options.md` (variant V2), and the tool `bin/optset.py`. The budget: the v0.3 base is ~1,843 MiB before apps (v0.2's 1,698, plus ~105 planned in R7, plus ~40 of version growth), which leaves ~197 MiB under the 2,040 MiB gate.

- [ ] **L1 · Gate and split threshold (Tier 0)**
  - Set `KDOS_ISO_MAX` to 2,040 MiB (`Makefile`, `110_iso.sh`, `release-check.sh`, developing.md, filesystem-and-ipc.md).
  - **Give the ISO its own split threshold.** Today `ports/publish` (`:2264`, `:2393`) splits any ISO at `SRC_PART_SIZE` (1,900 MiB, `srclib.sh:118`). The ISO must be split only at ≥ 2,147,483,648 B, so that a 2,040 MiB ISO stays one file. Update the release-notes text at `publish:2128`.
  - The batch-2 lane wrote 1,990 MiB; the integrator changes it to 2,040.
- [ ] **L2 · Seeds on the base, in this order (Tier 1; the final cut line is set on RC0 and again on RC1)**
  - Kwave (2.2), eight KDE games (21.8), GIMP (30.9), Calligra (51.3), Kdenlive (29.4), retro (6.6 + 6.7), Kamoso and KTorrent (6.4), Luanti (12.0). Each number is the MiB it adds to the ISO.
  - Changing `ports/base` changes no recipe hash, so admitting and cutting needs no build pass, only 70_image.
  - If growth exceeds the estimate, cut from the last row upward.
  - Verify: `imageset.py --sizes` and the ISO size on RC0 and RC1; X12's use-sweep opens, edits and saves in each new app.
- [ ] **L3 · LibreOffice lean (Tier 1, ~4 h of build, rides pass 1 if in by Thu 3 Dec)**
  - Only the Breeze and Colibre icon themes, no local help, no galleries or templates. The binhost package shrinks to match.
  - It is not on the ISO: it installs in one click from the Everyday apps group (L6).
  - No switch drops Impress alone, so there is no "LibreOffice without Impress".
- [ ] **L5 · Recipe trims (Tier 1, by Thu 3 Dec for pass 1, at the latest Thu 10 Dec)**
  - gimp: `gimp-help` leaves `depends` and becomes installable separately.
  - mlt: `-DMOD_OPENCV=OFF`. This rebuilds kdenlive, shotcut and krita, and loses Kdenlive's motion tracker: say so in `kfs.md` and the release text.
  - retroarch: its assets and database leave `depends`, with RGUI as the default menu.
- [ ] **L6 · One-click groups (Tier 1, folded into B20)**
  - Groups `everyday` (LibreOffice lean, Thunderbird) and `games` (SuperTux, Neverball, Wesnoth, the other free games).
  - Offered by the installer, by Welcome's Make It Yours page and by `kdos update install everyday`. The full offline ISO carries them, so they install without a network.
- [ ] **L7 · Free game content (Tier 2, only if RC0 leaves ≥ 30 MiB)**
  - Freely licensed homebrew ROMs (MIT/CC-BY, GPL-3, Zlib) for the bundled emulators.
  - ScummVM with an engine subset and its freeware games (~25–30 MiB).
  - No content whose licence is not verified.
- [ ] **L4 · Docs (Tier 0, with D2)**
  - The download page's "What is on the ISO", `specs.md`, `applications.md` and the release text name the apps, the two groups, and Kdenlive's lost motion tracker.

## O — The full offline ISO (owner, 2026-12-01; Tier 1)

- [ ] **O1 · Build (1 d + a ~20 GB image at the cut)**
  - A second ISO, `kdos-full-<tag>.iso`, built from the same tag with `KDOS_ISO_SOURCES=1`, which puts the tree and the binhost on the medium under `/sources`.
  - The live session and the installer install apps from `/mnt/iso/sources/binhost` with no network:
    - confirm that `kdos update install` and Discover read it (the docs lane left this unverified);
    - if they do not, add the medium as a binhost source (kdos-tools, Discover), as small as it can be.
  - No size gate applies to this image, so `110_iso.sh` takes a separate setting for it.
  - Verify on the rig:
    - boot it with the network off;
    - install GIMP from the medium in the live session;
    - install to disk with a group selected, offline;
    - the installed system installs another app from the medium.
- [ ] **O2 · Parts and signing (0.5 d)**
  - `ports/publish --release --full-iso <path>` splits the image into parts under 2 GiB (`kdos-full-<tag>.iso.part01`…), with the `SRC_PART_SIZE` rule. It lists every part and the whole image's sha256 in the signed `SHA256SUMS` and uploads the parts into the release (well under 1,000 assets).
  - The release notes give the join command.
- [ ] **O4 · `kdos-get-full.sh` (0.5 d)**
  - A POSIX script, published in the release and listed in `SHA256SUMS`. It:
    - downloads the parts from GitHub, resuming each and fetching a corrupt one once more;
    - verifies `SHA256SUMS` against the release key, as the download page's OpenSSL procedure does;
    - checks each part, joins them and checks the whole image.
  - Verify: kill it mid-part and rerun; a corrupted part is fetched again.
- [ ] **O5 · Site and docs (0.25 d)**
  - The download page gets a "Full offline ISO" section: what it is for, its size, the script and the manual commands.
  - Also `developing.md` (the second image, the publish flags) and `packaging.md`.
- **Schedule:** built in D5 after step 7, uploaded after the normal release (+~3–6 h to GitHub), and published with the release on Tue 22 Dec. If it is not ready by then, it follows within days. Disk: ~45 GB at the peak (the image plus its parts).

## H — Owner hardware

- [ ] **H0 · Steam proof (Tue 8 or Wed 9 Dec, on RC0, the desktop with a GPU)**
  - B15's `rt-gaming` box, built from the lane's worktree catalogue, starts a free game in Steam.
    This is the Tier 2 proof for call 8.
- [ ] **H1 · Laptop and desktop (Mon 14 → Thu 17 Dec, on RC1)**
  - A live boot from USB.
  - Wi-Fi, Bluetooth, audio, brightness, the lid, suspend and resume.
  - An install with LUKS on NVMe, then an A/B trial and a rollback on real firmware.
  - The F5 splash, opted in.
  - The results become the "Tested on" list (P3) and the known gaps.
- [ ] **H2 · VirtualBox and VMware (on RC1)**
  - The guest tools (N5), the screen size and the clipboard, and the VBoxSVGA path.

---

## Risks and their answers

| Risk | Answer |
|---|---|
| "Everything to latest" fails in many ports at once | V1 test-builds the keystones, the ISO set and the early phases before pass 1. Pass 1 has written time-boxes, and failures are reverted (R6) to v0.4 |
| Pass 1 runs long (52.5 h measured with no failures) | Started from a terminal under the TUI with a failure alert, plus the time-boxes. **A late RC0 eats the RC0 rig days (U4, X11, X3) day for day: there is no other slack** |
| The seed SDK fails S5 | Pass 1 runs with `KDOS_BUILDER=alpine`. The SDK still ships. The owner is told on Thu 3 Dec |
| The first real cross-release update fails | U2 catches contract breaks on the host in minutes. U4 rehearses it on RC0, two weeks early. U5 (b) gates the uploaded bytes before publishing |
| A v0.2 ESP's Limine 12.9.0 meets v0.3's menu | U2 parses it, and U4 and U5 photograph and boot it. Any change to the theme or the entry writer is checked on 12.9.0 |
| Gear 26.12.0 lands 14 days before the release | Go/no-go Sat 12 Dec 18:00. Reverting rebuilds 247 ports before RC1 |
| The ISO outgrows the gate | RC0 is built with the gate off. R7's ledger admits additions in order |
| The disk fills mid-pass | R1 reclaims to ≥ 200 GB free before pass 1 |
| A `src/` or `docs/` change ships unbuilt | R4 (the installer), R8 (kpkg, kinstall, the book ports) and D5 step 6 |
| Mozilla ships after the tag | Respins until the tag push on Thu 17 Dec; after that, v0.3.1 |
| Owner review bandwidth | Rolling commits in three windows, one batch per shelf or lane |
| Upload 422s or GitHub's anonymous quota | R9 reads Latest without the API. Sat 19 → Mon 21 Dec is the resume window |

## Not in v0.3 (v0.4 unless noted)

- Secure Boot: it stays "turn it off"; sbctl comes later.
- A Microsoft-signed shim.
- Translations, which are a packaging-policy change.
- NVIDIA's proprietary driver: impossible on musl. NVK and nouveau only, and the release text says
  so.
- DXVK, vkd3d-proton and gamescope.
- A KDOS QEMU rig image.
- Binhost dedupe and package deltas.
- Session cgroup delegation for boxes.
- KF 6.33: v0.3.1 takes 6.34.
