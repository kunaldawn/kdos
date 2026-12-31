# Build troubleshooting

This chapter helps you when a KDOS fetch, build or push has failed. You might be a contributor
adding a port or bumping one to a newer version, or you might be building the system from source
for the first time. A [port](../06-reference/glossary.md#port) is one piece of software as this
repository describes it, and its [recipe](../06-reference/glossary.md#recipe) is the set of files
that say how to build it.

Most failures in this repository are one of a few dozen recurring problems. Many of them report
something other than what is wrong. A missing type can turn out to be an empty generated header,
and a compiler that "cannot create executables" can be a compiler that is fine. The chapter lists
those problems by the message you will see. For each one it gives the cause and the fix that works
in this repository.

The chapter assumes you have read two other pages:

- [Developing](developing.md), for how a build is run.
- [Writing ports](writing-ports.md), for what a recipe looks like.

Two more pages give the background. [The build system](build-system.md) explains the phases, the
chroot and the orchestrator that the entries below refer to.
[How KDOS is built](how-kdos-is-built.md) tells the whole build as one story for a first read.

To use the chapter:

1. Start with [Reading a failure](#reading-a-failure), which shows where the logs are.
2. Find your message in the [symptom index](#symptom-index) and follow its link.
3. If nothing matches, work through [When the failure is not here](#when-the-failure-is-not-here)
   at the end.

The entries are grouped by where the failure arises: fetching and publishing sources, the
orchestrator and the build tree, toolchains and language runtimes, the base userland, upstream
build systems, and KDE's modules.

## Reading a failure

This section shows where a failed build leaves its logs and how to read them. It also defines
the terms the entries in this chapter use.

A build is a sequence of steps, and every step writes its whole output to its own log. The log
sits in a directory named after the step's [phase](../06-reference/glossary.md#phase), one stage
of the build:

```text
build/logs/<phase directory>/<NNNN>_<name>.log
```

The `<name>` part depends on the kind of step:

- For a script step, it is the script's file name without its numeric prefix
  (`build/logs/10_bootstrap/0000_file_system.sh.log`).
- For a port built from a phase's package list, it is the port name followed by `.install`
  (`build/logs/42_graphics/0123_mesa.install.log`).
- Under `--port-jobs`, the option that builds several ports of a phase at once, level by level,
  the step that installs a finished level is `L<n>.commit`.

The orchestrator is the program that runs the build, and it names the failing step. Its failure
panel takes three keys:

- `O` opens the log.
- `C` copies the path.
- `R`, once the fix is made, runs the phase again in the same run (see
  [Retrying a failed phase](build-system.md#retrying-a-failed-phase)).

The message at the very end of a build's output is usually not the error: read upward from the
end of the log.

Three other files sit under `build/logs/`:

- `snapshots.log` holds every notice the build showed.
- `chroot.log` holds warnings from `script/chroot/exec.sh`.
- `<phase>/expansion.log` says why a phase's package list could not be resolved.

[Step logs](build-system.md#step-logs) has the details.

A few terms recur throughout the chapter:

- **`kpkg`** is KDOS's package manager. It builds each port from its recipe and installs it.
  `kpkgdepends` is its dependency solver, the part that works out which ports a port needs and in
  what order.
- **musl** is the C library KDOS uses in place of glibc. A C library supplies the basic functions
  that almost every program calls, and a program written with only glibc in mind can fail to build
  against musl.
- **The base userland** is the set of basic command-line tools. KDOS uses the GNU tools (coreutils,
  grep, sed, gawk, findutils, diffutils, patch, tar) as its base userland.
- ***Preflight*** is `testing/preflight.sh`, a static check of the repository's wiring. Static
  means it inspects the repository and does not run a build.
- **The *target tree*** is `build/fs`, the root filesystem the build assembles. Every phase from
  `10_bootstrap` onward installs into it.
- **A *shelf*** is the subject directory an upstream port is filed in,
  `ports/core/<shelf>/<port>/`. A port is always named by its bare name, and
  `ls -d ports/core/*/<port>` shows where it is filed.

The [Glossary](../06-reference/glossary.md) defines the rest.

When a port's own build fails, `kpkg` leaves its work directory in place. The unpacked source is
at `/var/cache/kpkg/work/<name>/<name>-<version>/` inside the target tree, which is
`build/fs/var/cache/kpkg/work/…` on the host, the machine you are building on. A configure
script's `config.log` is there. A configure script is the script many projects ship to inspect
the system before they compile, and `config.log` is its record of every test it ran. The work
directory stays until one of two things happens:

- That port is built again, which empties it first.
- `70_image`'s cleanup removes the whole work directory from the target tree.

No other phase clears it. The target tree is owned by root, as the shipped system is, so reading
it from the host needs a container or `sudo`.

Two checks run without a build and catch whole classes of failure before one starts:

```sh
testing/preflight.sh     # the wiring: layout, phase lists, dependencies, hashes, meson options, recipe syntax
make fetch-check         # offline: every archived source present and matching its hash
```

`testing/preflight.sh` takes two to three minutes. Run it after `make fetch`, the command that
downloads the sources, because several of its checks read the fetched tarballs and skip a port
whose tarball is absent. `make fetch-check` hashes every archived source, which takes about a
minute. [preflight.sh](testing.md#preflightsh) lists everything preflight checks.

## Symptom index

Use this table to get from a message to its explanation. Find the text you saw in the left
column, then follow the link on the right to the entry that gives the cause and the fix. Angle
brackets such as `<file>` or `<port>` stand for the name your own message shows.

| What you see | Section |
|---|---|
| `Source not found: <file> (checked <port directory> and /var/cache/kpkg/sources)` | [A source that was never fetched](#a-source-that-was-never-fetched) |
| `sha256 MISMATCH for <file> from <url>` from `ports/fetch`, or `sha256 MISMATCH for <file>` from `kpkg` | [A downloaded source that fails its hash](#a-downloaded-source-that-fails-its-hash) |
| `No sha256 for <file> in the recipe — refusing to extract an unverified source` | [A source with no hash](#a-source-with-no-hash) |
| Preflight: `declares <file>, which is neither in the port directory nor hashed`, or `ships <file> with no sha256 line` | [A source with no hash](#a-source-with-no-hash) |
| Preflight: `ships <file>, whose first bytes are none of gzip, bzip2, xz, zstd, lzip, zip or tar`, or `ships <file> as an empty file` | [An error page saved as a tarball](#an-error-page-saved-as-a-tarball) |
| Preflight: `recipe-hashed archives are tracked by git`, or `make fetch-check` counting fewer sources than the recipes name | [Sources still in the git index](#sources-still-in-the-git-index) |
| `sha256 MISMATCH for the generated <name>-vendor-<version>.tar.xz` | [A sha256 mismatch on a vendor bundle](#a-sha256-mismatch-on-a-vendor-bundle) |
| `cannot generate <bundle> without its source`, `this needs docker or podman`, `failed to build the recipe reader`, or `--tree never generates` | [A vendor bundle that cannot be generated](#a-vendor-bundle-that-cannot-be-generated) |
| `pre-push: the ports layout is broken at <commit>:` | [Pre-push refused: the ports layout](#pre-push-refused-the-ports-layout) |
| `pre-push: a new or changed patch has no Subject: header`, or preflight's `has no Subject: line before its first diff` | [A patch with no Subject line](#a-patch-with-no-subject-line) |
| `pre-push: the books or README.md do not match the tree`, or `kfscheck` reporting `STAMP … is stale` | [The books do not match the tree](#the-books-do-not-match-the-tree) |
| `pre-push: these sources are named by a recipe but not in the archive at that commit` | [Pre-push refused: an unpublished source](#pre-push-refused-an-unpublished-source) |
| Preflight: `shelf <shelf> has no volume`, or `ports/publish` saying `shelf <shelf> has no volume; run ports/publish --plan` | [A shelf with no volume](#a-shelf-with-no-volume) |
| `Failed to download` for every file, `is in no cache, and the archive is off`, or `pre-push: cannot reach the source archive` | [Fetch cannot reach the archive](#fetch-cannot-reach-the-archive) |
| `package resolution failed - see build/logs/.../expansion.log` | [A package list that does not resolve](#a-package-list-that-does-not-resolve) |
| `port <name> is filed twice: <path> and <path>`, or `is in two places` | [A port filed twice](#a-port-filed-twice) |
| Preflight: `phase closure` fails, with `installed by <phase> (pulled in: …) but not named in its list`, `but named by <phase>`, or `so the phase table puts it in <phase>` | [A phase that installs a port it does not name](#a-phase-that-installs-a-port-it-does-not-name) |
| `kdosbuild: <phase> has both packages.txt and packages.d/`, `holds no *.txt`, `has no packages.txt, no packages.d/ and no *.sh`, or `no phase under script/phases/` | [A phase the orchestrator will not run](#a-phase-the-orchestrator-will-not-run) |
| The startup picker offers only *start fresh* on a tree that has snapshots | [Snapshots the orchestrator does not see](#snapshots-the-orchestrator-does-not-see) |
| `build/iso-build/kdos.iso is open by another process` | [The ISO is in use](#the-iso-is-in-use) |
| `snapshot <phase> FAILED: only <size> free, need ~<size>` | [A snapshot the orchestrator refuses](#a-snapshot-the-orchestrator-refuses) |
| `snapshot <phase> FAILED: build/ is mid-restore of <phase>`, or `a restore of <phase> never finished` | [A snapshot the orchestrator refuses](#a-snapshot-the-orchestrator-refuses) |
| `snapshot <phase> FAILED: mounts still active under build/fs: <paths>` | [A snapshot the orchestrator refuses](#a-snapshot-the-orchestrator-refuses) |
| `refusing to remove <path>: a directory above it is a symlink`, `refusing removal of '<path>' listed by <file>`, or `the snapshot of <phase> is unusable` | [A snapshot the orchestrator refuses](#a-snapshot-the-orchestrator-refuses) |
| `deleted <phase>; kept as the base of <phases>` | [A snapshot the orchestrator refuses](#a-snapshot-the-orchestrator-refuses) |
| A port you changed is marked `installed` in the build, or `kpkg` reports `Skipping <port> (already installed)` | [A recipe change that did not rebuild its port](#a-recipe-change-that-did-not-rebuild-its-port) |
| A variable passed to `make build` has no effect on a chroot phase | [A variable that does not reach the chroot](#a-variable-that-does-not-reach-the-chroot) |
| A CMake port fails or misbehaves and the compiler cache is suspected | [A compiler cache under suspicion](#a-compiler-cache-under-suspicion) |
| `Reusing <port> from the store (<key12>)`, or a port that behaves like an older build of itself with `KDOS_PKG_STORE=1` | [A port that came from the package store](#a-port-that-came-from-the-package-store) |
| `Removing orphan` for a file another package still lists, then `not found` on that tool | [A package manager older than its source](#a-package-manager-older-than-its-source) |
| A port that fails, or builds without a feature, only under `--port-jobs` | [A port that needs `--port-jobs 1`](#a-port-that-needs---port-jobs-1) |
| `<port> took paths from <port>; the serial order had <port> last` | [A port that needs `--port-jobs 1`](#a-port-that-needs---port-jobs-1) |
| `its kpkg has no --build-only; building one port at a time` | [A port that needs `--port-jobs 1`](#a-port-that-needs---port-jobs-1) |
| `internal error: invalid --jobserver-auth string` | [A make older than the jobserver](#a-make-older-than-the-jobserver) |
| `10_bootstrap` installing its early builds over a later tree, or a later tree filed under that phase's snapshot | [Re-running an early phase on a later tree](#re-running-an-early-phase-on-a-later-tree) |
| A `ports/` helper that fails to start after you ran it in a container | [Helpers compiled against the other C library](#helpers-compiled-against-the-other-c-library) |
| `Dynamic loading not supported` from a Rust crate, or a static archive's undefined references at its link | [Rust with a binding generator](#rust-with-a-binding-generator) |
| `'cstddef' file not found` from clang or bindgen, in a header that compiles with gcc | [An LLVM that guessed its triple](#an-llvm-that-guessed-its-triple) |
| `'+amx-tf32' is not a recognized feature for this target` from rustc | [A Rust release older than the system LLVM](#a-rust-release-older-than-the-system-llvm) |
| `rustc <version> is not supported by the following packages` | [A crate newer than the toolchain](#a-crate-newer-than-the-toolchain) |
| `no matching package named …` with the vendor tree present | [A vendor bundle in the wrong place](#a-vendor-bundle-in-the-wrong-place) |
| CMake being compiled from source during a download step | [A Python backend resolving a system tool](#a-python-backend-resolving-a-system-tool) |
| `unknown type name 'bool'` inside a GCC target header, while building libgcc | [A language standard reaching the compiler's own runtime](#a-language-standard-reaching-the-compilers-own-runtime) |
| `'fenv_t' has not been declared`, then `Cannot compile std module`, in `10_bootstrap` | [The installed C++ headers shadowing the ones being built](#the-installed-c-headers-shadowing-the-ones-being-built) |
| `undefined reference to libintl_gettext` | [Gettext on musl](#gettext-on-musl) |
| `checking if libtool supports shared libraries... no`, then only a `.a` installed, and a consumer that links it fails on the library's own dependencies | [A libtool 1.x package on musl](#a-libtool-1x-package-on-musl) |
| `'sem_clockwait' was not declared`, or `invalid operands of types 'int' and 'std::nullptr_t'` at a `strerror_r` call, `execinfo.h: No such file or directory`, `'canonicalize_file_name' was not declared`, `'stat64' ... has incomplete type`, or a program that runs but dies with `segfault at 28 ... in libc.so` when it reports an error | [A glibc-only call on musl](#a-glibc-only-call-on-musl) |
| `'TCGETS2' undeclared`, or another kernel `ioctl` request missing, with the matching structure found | [A kernel ioctl request missing on musl](#a-kernel-ioctl-request-missing-on-musl) |
| A wide-character curses function as an implicit declaration | [The wide curses API](#the-wide-curses-api) |
| `ubrk_*` missing at link | [An ICU component not propagated](#an-icu-component-not-propagated) |
| `cp: not writing through dangling symlink` in an install step | [A link at a copy's destination](#a-link-at-a-copys-destination) |
| `ERROR: lint: <path>: mode 0600: not readable by users`, or `a program with no x bit` | [A file installed unreadable](#a-file-installed-unreadable) |
| A test suite whose expected `env` output differs by quotes: `+FOO='a b'` against `-FOO=a b` | [Quoted `env` output](#quoted-env-output) |
| `ERROR: lint: <path>: …` with any other reason, then `the staged tree failed <N> lint check(s)` | [A package the lint refuses](#a-package-the-lint-refuses) |
| A package index or a clone reached during the offline build | [A build that reaches the network](#a-build-that-reaches-the-network) |
| `Unknown options: …` at meson setup | [An unknown meson option](#an-unknown-meson-option) |
| A meson option value that `is not one of the choices` | [A meson feature given a boolean](#a-meson-feature-given-a-boolean) |
| `Error loading shared library` at run time, or a stale package-config file shadowing a fixed one | [A missing meson prefix or library directory](#a-missing-meson-prefix-or-library-directory) |
| `find_package called with invalid argument "1"`, or a config file `not compatible with requested version "1"` | [A requirement a find module misreads](#a-requirement-a-find-module-misreads) |
| `Missing Qt6::GuiPrivate`, or another `Qt6::<Module>Private` target that does not exist | [A Qt private module not loaded](#a-qt-private-module-not-loaded) |
| `Eigen3 library NOT FOUND` with Eigen installed, or `#error Eigen requires at least c++14 support` | [Eigen without its legacy variables](#eigen-without-its-legacy-variables) |
| `cannot mix girepository 1.0 (via libpeas) and 2.0 (via pygobject)` | [Two introspection runtimes in one process](#two-introspection-runtimes-in-one-process) |
| `glib.h: No such file or directory` in one plugin of an explicit plugin list | [A plugin built with no compiler flags](#a-plugin-built-with-no-compiler-flags) |
| `cairo.h: No such file or directory` from `FL/Fl_Cairo.H` | [FLTK's headers needing Cairo's](#fltks-headers-needing-cairos) |
| `'class QTextStream' has no member named 'setCodec'`, `'QRegExp' was not declared`, in a Qt program built with `qmake6` | [A Qt 5 program built against Qt 6](#a-qt-5-program-built-against-qt-6) |
| `qt6_wrap_cpp: TARGET parameter is empty` | [A source file in a moc list](#a-source-file-in-a-moc-list) |
| `#error "Qt requires a C++17 compiler"` with `-std=c++17 -std=c++11` on the compile line | [An older standard after CMake's](#an-older-standard-after-cmakes) |
| `unsupported Lua version (i.e. not Lua 5.1, 5.2, 5.3, or 5.4)` from sol2 | [A bundled header shadowed by the system's](#a-bundled-header-shadowed-by-the-systems) |
| `expected unqualified-id before numeric constant` inside a library header | [A project macro that breaks a library header](#a-project-macro-that-breaks-a-library-header) |
| `call of overloaded 'pow10(...)' is ambiguous` (or another GNU math name) at a project's own function | [A project function named like a C library extension](#a-project-function-named-like-a-c-library-extension) |
| `fatal error: <module>.h: No such file or directory` in a stub module built because the real one is off | [A stub that includes the real module's header](#a-stub-that-includes-the-real-modules-header) |
| `ninja: error: '<dir>/lib<name>d.a', needed by '<program>', missing and no known rule to make it` in a Release build | [An imported library that names only its Debug build](#an-imported-library-that-names-only-its-debug-build) |
| `Argument <module>_qml is not a target!` from `qt_add_qml_module`, after a module was switched off | [A stub whose QML target is off with its module](#a-stub-whose-qml-target-is-off-with-its-module) |
| `has no member named '<old>'; did you mean '<new>'?` against a library port | [A library member renamed under a consumer](#a-library-member-renamed-under-a-consumer) |
| `incompatible types in assignment of 'char*' to 'char [N]'` at a library's structure member | [A library member whose type changed](#a-library-member-whose-type-changed) |
| `cannot convert 'std::nullptr_t' to '<integer type>'` at a `NULL` | [`NULL` used as an integer](#null-used-as-an-integer) |
| `Compatibility with CMake < 3.5 has been removed` | [An old CMake policy floor](#an-old-cmake-policy-floor) |
| `Unsupported class file major version 69` (or another number) from Groovy or another JVM build tool | [A JVM tool older than the JDK](#a-jvm-tool-older-than-the-jdk) |
| `Policy CMP0026 may not be set to OLD behavior` | [A policy set to its removed behaviour](#a-policy-set-to-its-removed-behaviour) |
| `too few arguments to function 'GifFileType* DGifOpen(void*, InputFunc, int*)'`, or `'GifLastError' was not declared` | [A version test that excludes a newer major release](#a-version-test-that-excludes-a-newer-major-release) |
| An option you passed had no effect, with a warning about unused variables | [A misspelt CMake option](#a-misspelt-cmake-option) |
| Every static link failing on unwinder symbols | [A CMake file with no project declaration](#a-cmake-file-with-no-project-declaration) |
| `Installing:` a library under `/var/cache/kpkg/work/…` instead of `/usr/lib` | [A library installed into the source tree](#a-library-installed-into-the-source-tree) |
| `cp: -r not specified; omitting directory` on a path that looks like the binary | [Go building into its own directory](#go-building-into-its-own-directory) |
| `C compiler cannot create executables` | [`C compiler cannot create executables`](#c-compiler-cannot-create-executables) |
| The same, with a working compiler on the search path | [A configuration script preferring another compiler](#a-configuration-script-preferring-another-compiler) |
| `SyntaxError: Missing parentheses in call to 'print'`, `python2: command not found`, or `make: python2: No such file or directory` | [A build calling `python`](#a-build-calling-python) |
| A crash or failure in a tool the port does not depend on, such as `inkscape`, run by the build | [An optional tool found in the tree](#an-optional-tool-found-in-the-tree) |
| `g++ -std=gnu++11` on every compile line, then `requires a C++17 capable compiler` or a missing `std::` member | [Autoconf lowering the C++ standard](#autoconf-lowering-the-c-standard) |
| `no matching function for call to 'std::basic_string<char>::basic_string(const char8_t [N])'`, or `invalid conversion from 'const char8_t*' to 'const char*'` | [`u8` literals under C++20](#u8-literals-under-c20) |
| `error: incompatible pointer types` | [Newer-compiler diagnostics as errors](#newer-compiler-diagnostics-as-errors) |
| `Error: operand type mismatch for 'shr'` from `lto-wrapper` | [A shift count out of range in inline assembly](#a-shift-count-out-of-range-in-inline-assembly) |
| `implicit declaration of function 'strdup'` (or `fileno`, `exp10`) in a KDE project built with `-std=c99` | [A POSIX function hidden by a strict C standard](#a-posix-function-hidden-by-a-strict-c-standard) |
| `Checking for availability of switch -std=c++11 in g++ ... no` after `g++ works`, or `checking whether g++ supports C++20... configure: error: no` | [C flags handed to the C++ compiler](#c-flags-handed-to-the-c-compiler) |
| `unknown type name 'bool'` in a port's own source, with a note naming `<stdbool.h>` | [A source written for C23](#a-source-written-for-c23) |
| `error: 'int64_t' was not declared in this scope` or `'int64_t' does not name a type` (or another fixed-width type), with a note naming `<cstdint>` | [A standard header the source never includes](#a-standard-header-the-source-never-includes) |
| `error: invalid use of incomplete type 'const ASN1_GENERALIZEDTIME'`, or another `ASN1_*` type | [An OpenSSL structure read field by field](#an-openssl-structure-read-field-by-field) |
| Warnings you have never seen upstream, made fatal | [An upstream `-Werror`](#an-upstream--werror) |
| An undeclared constant that reads like a missing header | [Compiler flags passed as make arguments](#compiler-flags-passed-as-make-arguments) |
| `undefined reference to` a symbol of a library that is on the link line, or a plugin or codec that registers itself missing at run time | [A library dropped by `--as-needed`](#a-library-dropped-by---as-needed) |
| `<library>.so: undefined reference to 'vtable for <Class>'` from a library the port itself built | [A guessed virtual call into a class the library never compiles](#a-guessed-virtual-call-into-a-class-the-library-never-compiles) |
| `Error relocating <library>: <symbol>: symbol not found` when a program opens a plugin | [A plugin that needs lazy binding](#a-plugin-that-needs-lazy-binding) |
| `No rule to make target` printed from the middle of an unrelated step | [A backtick inside double quotes](#a-backtick-inside-double-quotes) |
| `No rule to make target '\'` during an install | [A parallel install race](#a-parallel-install-race) |
| `Killed signal terminated program cc1plus`, or a compiler or linker ending with no message | [A compiler that was OOM-killed](#a-compiler-that-was-oom-killed) |
| A BSD header missing on a fresh build only | [A dependency the list happened to satisfy](#a-dependency-the-list-happened-to-satisfy) |
| GStreamer's core compiling or failing in a Rust helper (`gst-ptp-helper`) | [The time-protocol helper](#the-time-protocol-helper) |
| `binary file matches` where `grep` should print a line, or a version a configure script extracted with `grep` comes back empty; or, in `00_cross` or `10_bootstrap`, `invalid or incomplete multibyte or wide character` from a tool reading a file | [A file that is not UTF-8](#a-file-that-is-not-utf-8) |
| A submodule directory present but empty | [An empty submodule in a release archive](#an-empty-submodule-in-a-release-archive) |
| A downloaded archive that does not exist, or unpacks oddly | [Source URLs and archive layouts](#source-urls-and-archive-layouts) |
| Preflight: `release set` fails, `<family> is more than one release` | [A KDE family at two releases](#a-kde-family-at-two-releases) |
| Preflight: `Qt set` fails, `the Qt set is more than one release`, `Qt WebEngine and Qt WebView are two releases` or `not at the Qt set minor version` | [The Qt 6 set at two releases](#the-qt-6-set-at-two-releases) |
| `Could not find a configuration file for package "KF6<Name>" that is compatible with requested version` | [A Frameworks version the configure refuses](#a-frameworks-version-the-configure-refuses) |
| `module "org.kde.<name>" is not installed` at run time, or a QML module under `RUNTIME packages have not been found` | [A QML module missing at run time](#a-qml-module-missing-at-run-time) |
| `fatal error: qwayland-<name>.h: No such file or directory`, or another generated protocol header, in a parallel build | [A generated Wayland header missing in a parallel build](#a-generated-wayland-header-missing-in-a-parallel-build) |
| `ERROR: lint: usr/lib/systemd/…: outside the layout: KDOS runs no systemd units` | [Systemd user units refused by the lint](#systemd-user-units-refused-by-the-lint) |
| A Region & Language action that fails, or a configure asking for polkit-qt6 for `localegenhelper` | [The locale generator on musl](#the-locale-generator-on-musl) |
| `<port>: depends names <N> ports; the limit is 128` | [A recipe that names too many dependencies](#a-recipe-that-names-too-many-dependencies) |
| Preflight: `gear metas` fails, `is a Gear application no kde-gear-* meta names` or `is named by 2 metas` | [A Gear application no meta names](#a-gear-application-no-meta-names) |
| Preflight: `KDOS ELF links` fails, `links <library>, which no KDOS code may` or `only src/desktop code … may` | [KDOS code that links a toolkit its area does not allow](#kdos-code-that-links-a-toolkit-its-area-does-not-allow) |
| `kdos-discover is written against discover <version>` | [A Discover plugin built against another Discover](#a-discover-plugin-built-against-another-discover) |
| `attempting to make an HTTP request, but --offline was specified` from cargo under Corrosion, in a KDE module with Rust | [A vendor bundle in the wrong place](#a-vendor-bundle-in-the-wrong-place) |

---

## Sources, fetching and publishing

The failures in this section are about getting the source files that the ports are built from,
and about the checks that run when you push your work.

Upstream sources, the files each project's own authors release, are not in git. A recipe names
each source by its `sha256 =` line. A SHA-256 hash is a fingerprint computed from a file's
contents, so a file that matches the hash is the right file wherever it came from.

`make fetch` (which runs `ports/fetch`) resolves every hash from the first place that has a copy
that verifies. It looks in this order:

1. The port directory.
2. The local cache `ports/.srccache`.
3. The `kunaldawn/kdos` source archive (numbered pre-releases, `sources-<N>`, located through the
   committed index `ports/sources.idx`).
4. The URL in the recipe's `source =` line.

`make fetch` is the only step that downloads a source. `make build` runs its container with
`--network none` and mounts `ports/` read-only, so the build can only read what the fetch has
already put beside each recipe. [Where sources come from](developing.md#where-sources-come-from)
and [Publishing sources](writing-ports.md#publishing-sources) describe the whole arrangement.

### A source that was never fetched

```text
Source not found: <file> (checked <port directory> and /var/cache/kpkg/sources)
```

This message means the build wanted a source file that is not where `kpkg` looks. `kpkg` reads
sources only from the port directory and its own source directory, `/var/cache/kpkg/sources`
(`SOURCE_DIR` in `/etc/kpkg.conf`). Three things leave a port without its archive:

- A fresh clone.
- A recipe edited since the last fetch.
- A branch switch that changed a version.

`make fetch-check` lists every archived source that is missing or fails its hash, without touching
the network, and names the fix. `make fetch` then downloads what is missing:

```sh
make fetch-check
make fetch                   # or, for one port: ports/fetch <port>
```

If the file is on disk under another name, the recipe names it differently from how it was saved.
The name a source is saved under follows these rules:

- A `file::url` entry is saved as `file`.
- The first `source` of a recipe, when its URL ends in a recognised archive suffix (`.tar.gz`,
  `.tgz`, `.tar.bz2`, `.tbz2`, `.tar.xz`, `.txz`, `.tar.zst`, `.zip`), is saved as
  `<name>-<version>.<ext>` whatever the URL's own file name is. The short suffixes `.tgz`,
  `.tbz2` and `.txz` are written out as `.tar.gz`, `.tar.bz2` and `.tar.xz`.
- Every other entry keeps the URL's file name.

See [Sources, and what each one becomes](writing-ports.md#sources-and-what-each-one-becomes).
Preflight reports a stray file as one `which no 'source =' line resolves to`.

### A downloaded source that fails its hash

```text
✗  <port>: sha256 MISMATCH for <file> from <url>
   expected <recipe hash>
   got      <hash of what arrived>
```

This message means a file that arrived does not have the hash the recipe records, so it is not
the file the recipe means. Who prints it tells you how serious it is.

**From `ports/fetch`.** `ports/fetch` deletes a download that does not match the recipe and tries
the next location, so this line on its own is not a failure. A resumed download that fails its
hash is first asked for once more from zero, from the same URL. The port fails only when every
location has given the wrong bytes.

**From `kpkg`.** `kpkg` prints `sha256 MISMATCH for <file>` at build time. It checks every file a
`sha256 =` line names that is present in the port directory or in `kpkg`'s source directory
(`SOURCE_DIR`, `/var/cache/kpkg/sources`), not only the ones a `source =` line reaches. The usual
cause is therefore a recipe whose hash was changed after the file beside it was fetched. Run
`ports/fetch <port>` again: it replaces a file that does not match.

**From every location.** When every location disagrees with the recipe, upstream has changed the
file under the same name. Forges, the sites that host projects' code, regenerate archives, and
some projects re-roll a release, which means they publish different contents under the same
version. What to do depends on whether the source was ever published to the KDOS source archive:

- If it was, the archive still holds the bytes the recipe names, so check that the archive is
  reachable (see [Fetch cannot reach the archive](#fetch-cannot-reach-the-archive)).
- If it never was, compare the new file with upstream's announcement or signature before you trust
  it. Then replace the `sha256 =` line and [publish](writing-ports.md#publishing-sources) the file.

### A source with no hash

```text
No sha256 for <file> in the recipe — refusing to extract an unverified source (KDOS_ALLOW_UNVERIFIED=1 to override)
```

or, from preflight, `declares <file>, which is neither in the port directory nor hashed`, or
`ships <file> with no sha256 line`.

These messages mean a recipe names a source file but records no hash for it, so nothing can
confirm that the file is the right one.

Every source a recipe names needs a `sha256 = <hash>  <file>` line, matched by file name. Without
one, two tools hold back:

- `kpkg` refuses to extract the file.
- `ports/fetch` can fetch the file only from its upstream URL, never from the cache or the
  archive, and warns `no sha256 for <file> in the recipe`.

The usual cause is a version bump whose `sha256 =` lines still name the old file. That happens
with a bump made by hand, with `ports/update --no-fetch`, or as a group bump, which rewrites the
versions of every member but not their hashes. A single-port bump through `ports/update` rewrites
the hash itself.

To fix it, fetch the new file and record its hash. The first command downloads the port's
sources, and the second prints the hash to put in the recipe:

```sh
ports/fetch <port>
sha256sum ports/core/*/<port>/<file>
```

`KDOS_ALLOW_UNVERIFIED=1` lets a build extract an unhashed source while you bring a port up.
Preflight fails if any `kpkgbuild` mentions the variable, so it cannot stay in a recipe.

### An error page saved as a tarball

Preflight reports `ships <file>, whose first bytes are none of gzip, bzip2, xz, zstd, lzip, zip or
tar`, or `ships <file> as an empty file`; without preflight, the build fails at
`tar: Error is not recoverable`.

These messages mean a file with a tarball's name does not hold an archive. A tarball is an
archive made with `tar`, usually compressed.

A mirror that answers a download with an error page writes HTML under the tarball's name, and an
interrupted download can leave an empty file. A hash recorded from either verifies, since it is
the hash of those bytes. To fix it:

1. Delete the file.
2. Fetch it again from a working URL.
3. Replace the `sha256 =` line with the hash of the real archive.

`ports/fetch` itself refuses an empty file as a download, so this arises from a hash recorded by
hand.

### Sources still in the git index

Preflight fails with `<N> recipe-hashed archives are tracked by git — git rm --cached them`, and
`make fetch-check` counts fewer archived sources than the recipes name, down to
`All 0 archived sources present and verified` when none are left.

These messages mean git is tracking source tarballs that the fetch is meant to supply. The git
index is git's list of the files it tracks.

`ports/fetch` treats every file in the git index as carried by git and skips it: it neither
fetches nor checks it. A source tarball still in the index, for example as a Git LFS pointer, is
therefore invisible to `make fetch` and `make fetch-check`. A Git LFS pointer is a small text file
that git stores in place of a large one. `ports/publish` and the pre-push hook, on the other hand,
treat an LFS pointer as a file to archive.

Take the tarballs out of the index and commit that change. The command below removes them from
the index only; the files on disk stay where they are:

```sh
git rm --cached ports/core/*/<port>/<file>
```

`make fetch-check` then counts and verifies them, and `.gitignore` keeps them out of the index.
Preflight also fails if `.gitignore` stops covering any source suffix or `ports/.srccache/`.

### A vendor bundle that cannot be generated

A *vendor bundle*, `<name>-vendor-<version>.tar.xz`, holds the crates, modules or packages a port's
language would otherwise download during the build (see [Vendoring](writing-ports.md#vendoring)).
The build has no network, so those dependencies have to arrive as a source file like any other.

`ports/fetch` generates a bundle only when no copy that verifies exists in the port directory, the
cache or the archive. Generating needs the language toolchains at the versions the recipes name, so
by default it runs in a container. It uses one of two:

- The KDOS SDK, when its toolchain labels match the recipes.
- Otherwise `kdos-fetch`, built from `ports/Containerfile.fetch` (see
  [Fetching sources in a container](build-system.md#fetching-sources-in-a-container)).

These messages mean it could not:

| Message | Cause and fix |
|---|---|
| `cannot generate <bundle> without its source` | Another of the port's files, usually its main tarball, also failed to download, and the bundle is generated from it. Fix that download first |
| `engine.sh: no container engine` | Neither container engine is on `PATH`. Install one, or set `KDOS_FETCH_HOST=1` to generate with this machine's own `cargo`, `go`, `npm`, `pip` or `cabal`, which then have to be the versions the recipes name |
| `ports/fetch: localhost/kdos-sdk:<tag>'s toolchains are not this tree's: …` | The pinned SDK's `io.kdos.toolchain.*` labels differ from the `rust`, `go`, `nodejs`, `ghc` or `cabal-install` recipe, and the pin is not one `ports/fetch` falls back to Debian for. Pin an SDK made from this tree, or run with `KDOS_FETCH_BUILDER=debian` to generate in `kdos-fetch` |
| `failed to build the recipe reader` | `ports/fetch` compiles `kpkg` on the host to read recipes (`ports/.kpkgbin/kpkg`), and there is no C compiler (`$CC`, default `cc`). A plain fetch hands the whole run to the container instead; `--check`, `--tree` and `KDOS_FETCH_HOST=1` need the host compiler |
| `--tree never generates` | `ports/fetch --tree <dir>` fetches for another checkout and does not generate bundles. Run that checkout's own `ports/fetch <port>` |

### A sha256 mismatch on a vendor bundle

```text
✗  <port>: sha256 MISMATCH for the generated <name>-vendor-<version>.tar.xz
   expected <recipe hash>
   got      <hash of what was generated>
```

This message means `ports/fetch` generated a vendor bundle on your machine and the result does
not have the hash the recipe records.

A generated bundle is held to the recipe's hash like a download. `ports/fetch` packs it with
sorted names, a fixed time stamp and fixed ownership, so the same resolution produces the same
bytes twice. Resolution is the step where the language's tool chooses the exact version of every
dependency. A mismatch means the resolution itself differed from the one the hash records. Three
things can cause that:

- A registry that moved.
- A yanked crate, which is a Rust package withdrawn from its registry.
- A toolchain version that changed the lock file, the file that records the chosen versions.

The generated file is deleted and the port fails, because keeping it would put a bundle nothing
verifies in front of the build.

What to do depends on whether the bundle was ever published:

- If it was, it is in the archive and the fetch would not have generated it. Check that
  `KDOS_SOURCES_BASE` is not empty and the archive is reachable.
- If it never was, the recipe's hash names bytes that exist nowhere. Replace the `sha256 =` line
  with the hash printed on the `got` line, build the port, and run `ports/publish <port>` so every
  other clone fetches that bundle instead of generating its own.

### Pre-push refused: the ports layout

```text
pre-push: the ports layout is broken at <commit>:
  ports/core/<name>/kpkgbuild: not at ports/core/<shelf>/<name>/kpkgbuild
  port <name> is in two places: <path> and <path>
  shelf <shelf> is not listed in ports/shelves
pre-push: (KDOS_SKIP_LAYOUT_CHECK=1 git push … skips this check)
```

This message means `git push` was stopped because the ports tree breaks its layout rules. The
pre-push hook is a script that git runs before each push, and it can refuse the push.

The hook's first check needs no network. It reads the tree at the tip of each pushed ref that no
remote already holds, and refuses the push when the ports tree breaks the layout every tool
assumes. Each line names one breach:

| Line | Fix |
|---|---|
| `…/kpkgbuild: not at ports/core/<shelf>/<name>/kpkgbuild` | A recipe sits directly under `ports/core`, or a level too deep. Move the port with `git mv` to `ports/core/<shelf>/<name>/`; the placement rules are in [Writing ports](writing-ports.md) |
| `port <name> is in two places: <path> and <path>` | Two directories hold the same bare name, across `ports/core` and the `src/` areas. A port is found by name, so neither resolves; remove or rename one |
| `shelf <shelf> is not listed in ports/shelves` | Add the shelf to `ports/shelves`, with a one-line description, or move its ports to a listed shelf |
| `shelf <shelf>: the name is reserved`, `an id is lowercase letters, digits and -`, or `shares its name with the port at <path>` | A shelf is never `libs` or `core`, never named after a port, and uses only `[a-z0-9-]`. Rename it |
| `ports/shelves is missing or lists no shelf` | The commit lost or emptied `ports/shelves` |

`testing/preflight.sh` checks the same rules and more, so run it first. The hook catches what
reaches a push without it.

`KDOS_SKIP_LAYOUT_CHECK=1` skips this check only, and
`KDOS_SKIP_PUBLISH_CHECK=1` skips only the SDK pin and archive checks that follow.

### A patch with no Subject line

```text
pre-push: a new or changed patch has no Subject: header at <commit>:
  ports/core/<shelf>/<name>/<file>.patch: no Subject: line says what it changes
pre-push: (KDOS_SKIP_PATCH_CHECK=1 git push … skips this check)
```

This message means a patch file does not say what it changes. A patch is a file of changes that a
port applies to its upstream source.

A `.patch` or `.diff` that is new, or edited, since the remotes last saw it must open with a mail
header. The header's `Subject:` line says in one line what the patch changes, and it comes ahead
of the patch's first `diff `, `--- ` or `Index: ` line. `testing/preflight.sh` and
`testing/kfscheck.py` report the same patch as
`<path>: new or changed, and has no Subject: line before its first diff`.

To fix it, add the line at the top of the patch (or regenerate it with `git format-patch`).
`patch` ignores the text before the first `---`, so the port builds the same.

Three details decide what counts:

- A `Subject:` holding only a `[PATCH]` tag does not count.
- A `Subject:` inside a hunk, one of the blocks of changed lines, does not count either.
- Moving a patch unchanged to another shelf is not a change and does not trigger this.

### The books do not match the tree

```text
pre-push: the books or README.md do not match the tree (testing/docscheck.sh, testing/kfscheck.py, script/site/mksite.py --check)
pre-push: (KDOS_SKIP_BOOK_CHECK=1 git push … skips this check)
```

This message means the books or `README.md` are out of step with the rest of the tree, and the
pre-push hook has refused the push.

The hook runs three checks on the working copy, not on the pushed commit, so push from a checkout
of what you are pushing. The lines above the refusal are their own reports. The reports you are
likely to see are these:

**A diff of `README.md`.** This comes from `script/site/mksite.py --check`. `README.md` is
generated from `site/home.md`, the source of the kdos.dev homepage, so edit that file and run
`make site` rather than editing `README.md` by hand.

**`STAMP docs/kfs/data/recipes.stamp is stale`.** This is the common report after a recipe
change. *KDOS from Scratch* renders every package page from its recipe and its `kfs.md`, reads the
phase lists, and quotes lines of phase scripts, files under `fs/` and other files of the tree. The
stamp is one digest, a single hash, over all of them. It lives under `docs/kfs`, which the
`kdos-kfs` port that builds the book hashes, so rewriting it is how such a change rebuilds the
book. Run `make book-stamp`, which needs no built tree, and commit `docs/kfs/data/recipes.stamp`.

**An `INCLUDE` line saying the pinned lines are now elsewhere.** A script the book shows gained or
lost lines above a range. `python3 testing/kfscheck.py --repin` moves the range, and a range whose
own lines changed is fixed by hand.

**A `NOTE` line.** It names a new or changed port that carries a patch, vendors its dependencies,
has a long `build.sh` or many reverse dependencies, and so needs a `kfs.md` beside its recipe with
an About or a Notes section. A reverse dependency of a port is another port that depends on it.

**A `SIDECAR` line.** It names a `kfs.md` that describes a flag `build.sh` does not pass.

Every report is explained under [kfscheck.py](testing.md#kfscheckpy) and
[docscheck.sh](testing.md#docschecksh).

### Pre-push refused: an unpublished source

```text
pre-push: these sources are named by a recipe but not in the archive at that commit:
  <port>/<file> — indexed in sources-<N> as <asset> but absent  (<hash>)
pre-push: publish them and commit the index first:  ports/publish <port> && git commit ports/sources.idx
```

This message means your commits name a source file that the KDOS source archive does not hold, or
that its index does not list.

The pre-push hook (`script/hooks/pre-push`, enabled with `git config core.hooksPath script/hooks`)
checks every source hash the pushed commits add. Each hash has to pass two tests:

- It has a line in `ports/sources.idx` as of the pushed commit.
- The release that line names holds the asset, or every one of its parts for a split file. The
  message line names the first asset found absent.

Two other lines can appear:

- `<port>/<file> — not in ports/sources.idx` means the index line is missing. The upload may have
  happened, but the index change was not committed, and without it `ports/fetch` cannot find the
  file.
- `ports/sources.idx is not format 2; the archive is skipped` is printed first when the index is
  not format 2 at the pushed commit. Such an index counts as naming nothing.

To fix it, run the command the hook prints, which uploads from the port directory or the cache and
writes the index lines. Then commit the index and push again.

Uploading needs a token with write access to the archive. The token, pacing and flags are in
[`ports/publish`](writing-ports.md#portspublish), and what the hook checks is in
[The pre-push hook](writing-ports.md#the-pre-push-hook). Without that access, push with the check
bypassed and name the ports in your pull request, so a maintainer publishes them:

```sh
KDOS_SKIP_PUBLISH_CHECK=1 git push …
```

### A shelf with no volume

```text
ports/shelves                                              FAIL
    shelf <shelf> has no volume (field 2 is a positive integer; make publish-plan assigns one)
```

This message means a shelf has not been told where in the source archive its files go. The
archive is split into numbered volumes, and each shelf belongs to one of them.

The second field of every `ports/shelves` line is the number of the source-archive volume,
`sources-<N>`, that keeps the shelf's files, and `ports/publish` cannot place a file of a shelf
without one. A new shelf is written with `-` there, or with nothing.

To fix it, run `make publish-plan`, which gives a volume to each shelf without one and changes no
other line, and commit `ports/shelves` with the shelf. `make publish-plan PUBLISH_ARGS=--dry-run`
shows the plan first. See [Publishing sources](writing-ports.md#publishing-sources).

### Fetch cannot reach the archive

This entry covers a fetch or a push that cannot get an answer from the KDOS source archive. It
describes what you see from each tool first, and then what to check.

**What `ports/fetch` shows.** `ports/fetch` asks the source archive before upstream, so an
unreachable archive shows as every archived source falling through to its upstream URL: each file
prints a download line for the archive and then one for upstream. That is slower, and fails
outright with `Failed to download <file>` for any file whose upstream has gone.

An archive that answers 404 for a file behaves the same way for that file: either it was never
published, or the archive repository is not publicly readable. With the archive switched off and
no upstream URL for a file, the message is
`<file> is in no cache, and the archive is off and no source names it`.

**When the index is the cause.** When every archived file goes upstream and fetch printed
`ports/sources.idx is not format 2; the archive is skipped` first, the index is of another format
or was edited by hand. `testing/preflight.sh` names the lines it objects to.

**Files stored in parts.** A file in parts prints one download line per part. A part that fails
its own hash sends the whole file upstream. A download that stops keeps the parts already verified
in `ports/.srccache/.parts-<hash>/` for the next run to resume. Joining needs about twice the
file's size free on the cache's and the port directory's filesystem.

**What the pre-push hook and `ports/publish` show.** The pre-push hook refuses rather than
passing, since absence cannot be ruled out offline. It prints
`cannot reach the source archive at <base> (curl exit N)`, or
`source archive unreachable at <base> (HTTP N)` when the archive answers anything but 200 or 404.
`ports/publish` stops the same way.

**What to check.** Check that the machine can reach `https://github.com` at all. Then look at the
variables `ports/fetch`, `ports/publish` and the hook all read (from `ports/srclib.sh`):

| Variable | Default | Effect |
|---|---|---|
| `KDOS_SOURCES_REPO` | `kunaldawn/kdos` | The GitHub repository holding the archive |
| `KDOS_SOURCES_BASE` | `https://github.com/$KDOS_SOURCES_REPO/releases/download` | The download base. A mirror or a directory laid out as `<tag>/<asset>`, parts as `<asset>.partNN`, works unchanged for fetching. Empty skips the archive and fetches from upstream alone. `ports/publish` and the pre-push hook refuse to run with it empty or naming a local directory, since neither can confirm what the published archive holds |
| `KDOS_SRCCACHE` | `ports/.srccache` | The local cache, one file per hash. Files already there need no network |
| `KDOS_SOURCES_INDEX` | `ports/sources.idx` | Which release and asset hold each hash, read only in format 2. A hash it does not name is fetched from upstream |

---

## The orchestrator and the build tree

The failures in this section come from how the build is run, and no single port is at fault. They
involve four things:

- The package lists, which say what each [phase](../06-reference/glossary.md#phase) of the build
  installs.
- `kpkg`'s record of what is installed.
- The environment of the [chroot](../06-reference/glossary.md#chroot), the directory the build
  enters and treats as the root of the filesystem so that it runs inside the system it is building.
- The order in which phases have touched the build tree.

### A package list that does not resolve

```text
<phase>: package resolution failed - see build/logs/.../expansion.log
```

This message means the build could not work out an order in which to build the ports of a phase.

Before a package phase runs, the orchestrator asks `kpkgdepends` to turn the phase's list into a
build order. When that fails, nothing in the phase is built. `build/logs/<phase>/expansion.log`
holds the solver's output. The cause is usually a port name that does not exist, or a `depends`
entry naming one.

To fix it, run preflight before you run the build again. Preflight checks both causes: every
package named in a phase list has a port, every `depends` entry names a port, and every list
resolves to a dependency order.

### A port filed twice

```text
kpkg: port <name> is filed twice: /ports/core/<shelf>/<name> and /ports/core/<other>/<name>
ERROR: port <name> is in two places: <path> and <path>
```

These messages mean two directories in one repository hold a port of the same name.

The first line comes from `kpkg`, `kdos update` or `kdos cve`. The second comes from
`script/lib/port.sh`, in `00_cross` or `10_bootstrap`.

A port is known by its bare name and looked up at `<repository>/<name>/` and
`<repository>/<shelf>/<name>/`. Two directories holding the same name inside one repository leave
no right answer, so every tool refuses and does not pick one. The usual cause is one of two:

- A `git mv` to a new shelf that left a copy behind.
- A new port given a name that is already taken.

To fix it, remove one of the two directories.

A recipe below its shelf (`port <name> is nested below its shelf`) is refused the same way.
Preflight and the pre-push hook both report either before a build does.

### A phase that installs a port it does not name

```text
  phase closure                                              FAIL
      <N> line(s), first: FAIL <port>: installed by 41_system (pulled in: <port> <- <port>) but not named in its list
```

This message means a phase would install a port that its own package list does not mention.

Every package phase from `30_foundation` on names exactly the ports it installs (see
[Every phase installs exactly its list](build-system.md#every-phase-installs-exactly-its-list)).
A new `depends =` entry, or a port removed from a list, can make a phase pull in a port its list
does not name. `testing/phaseclosure.py` then names four things:

- The port.
- The phase that installs it.
- The chain of dependencies that pulled it in.
- The later phase that names it, if one does.

Run `python3 testing/phaseclosure.py` for the whole report. The end of each line says what to do:

- **`but not named in its list`.** Add the port to that phase's list. Where the phase has a
  `packages.d/`, the list is the file of the port's shelf, `<shelf>.txt`, or for a port of KDOS's
  own `src-<area>.txt`; otherwise its `packages.txt`.
- **`but named by <later phase>`.** A dependency reaches forward, into a later phase. Either move
  the port to the earlier phase's list, which also moves everything that needs it into order, or
  remove the new dependency. The port cannot stay in the later phase: the earlier one would build
  it anyway. The one exception is a `50_desktop` port named by an application phase's port,
  usually a Plasma module a Gear application talks to at run time. The session is never moved into
  an application phase, so remove the dependency, and let the application find the session's
  service when it runs.
- **`so the phase table puts it in <phase>`.** The four phases from `41_system` to `44_apps` are
  split by what a port's dependency closure reaches. The closure is the port's dependencies, their
  dependencies, and so on. The four cases are: neither the graphics stack nor a toolkit, the
  graphics stack, a toolkit, or, for a port nothing depends on, an application. The port is
  listed in a phase its closure does not fit, often after a new `depends =` entry. Move it to the
  phase the line names. The rule is in
  [Which phase lists a port](writing-ports.md#which-phase-lists-a-port).

The same run also refuses four other things. In this list `PORT_REPO` is the variable in a
phase's `phase.env` that lists the port repositories the phase searches:

- A name that is not a port on the phase's `PORT_REPO`.
- A name listed twice in one phase.
- A dependency that resolves only on a later phase's `PORT_REPO`, such as a port of `src/desktop`
  needed before `50_desktop`.
- A name an earlier phase installs (`is installed by <phase>; a later phase may re-name it only in
  its order run`).

On the last of these: a later phase names such a port again only in its order run. The order run
is `00-order.txt` in a `packages.d/` and the names a `packages.txt` gives ahead of its first shelf
banner. Naming the port there means it is rebuilt there, in a pinned order, when its recipe
changes.

Preflight adds that a file in `packages.d/` names only ports filed on its shelf or `src/` area.

### A phase the orchestrator will not run

```text
kdosbuild: 41_system has both packages.txt and packages.d/: a phase reads one list, and which one would be a guess
kdosbuild: 41_system/packages.d/ holds no *.txt: the phase would install nothing and report success
kdosbuild: 41_system has no packages.txt, no packages.d/ and no *.sh: the phase would run nothing and report success
kdosbuild: no phase under script/phases/
```

These messages mean a phase directory is laid out in a way the orchestrator, `kdosbuild`, cannot
act on.

`kdosbuild` names such a phase on every run and refuses to start a build, with exit status 2. To
fix it, do whichever of these the message calls for:

- Keep one kind of list per phase.
- Give a `packages.d/` at least one `.txt` file.
- Remove a phase directory that holds nothing.

The last message means `--script-dir` does not name the directory holding `phases/`; it defaults
to `script`.

### The ISO is in use

```text
ERROR: build/iso-build/kdos.iso is open by another process — a running VM?
```

This message means another program, usually a virtual machine, has the built ISO open. An ISO is a
disc image, a single file that holds the contents of a bootable disc.

`make build` refuses to start while another process holds the ISO open, because rewriting it would
give that guest I/O errors on anything it has not already cached. To fix it, shut the virtual
machine down.

`make build ALLOW_ISO_IN_USE=1` overrides the check. The check asks `fuser`, so on a host without
it `make build` does not check at all.

### A recipe change that did not rebuild its port

This entry covers a port you have just changed that the build does not rebuild. The build marks
the port `installed` and runs no step for it, or `kpkg` prints
`Skipping <port> (already installed)` for it.

`kpkg` decides whether an installed port is current by comparing a *recipe hash* with the one it
recorded for the build that installed it. A
[recipe hash](../06-reference/glossary.md#recipe-hash) is a checksum taken over the port's files,
so it changes when one of them changes. The orchestrator asks the same question, through the same
function, before it starts a step for the port.

The hash covers every file in the port directory, subdirectories included, except three kinds:

- The tarballs a `sha256 =` line names, which that line covers.
- The port's book note `kfs.md`, so editing it rebuilds nothing.
- Any `__pycache__` directory.

A port under `src/` with no `source =`, which builds out of its own directory, also counts all of
`src/libs`. Editing a shared library therefore rebuilds every such port.

Two cases follow from this, and each explains a port that was not rebuilt:

- **The edit is outside the port directory.** A file under `fs/` that the port installs is one
  example. Such an edit changes nothing `kpkg` sees. Bump `release =` in the same change, or
  rebuild the port by name.
- **The edit was made while the port was building.** The hash is taken from the port directory
  when the build *starts*, and recorded only after the install succeeds. An edit made while the
  port's rebuild is running is therefore not recorded as built. The next build, which sets
  `KPKG_STRICT_RECIPE=1` (`script/env/common.env`), sees a mismatch and rebuilds the port.

To force a rebuild, name the port and the phase whose list holds it:

```sh
make build BUILD_ARGS="--phases <its phase>,70_image --rebuild <port>"
```

### A variable that does not reach the chroot

This entry covers a build setting that takes effect in the first two phases and in none after
them.

A variable the `Makefile` passes into the build container reaches the steps that run in the
container itself, `00_cross` and `10_bootstrap`. It has no effect on any step that runs inside
the chroot, which is every phase from `20_selfhost` on, packaging included.

The reason is how the chroot is entered. `script/chroot/exec.sh` enters it with `env -i`, which
clears the environment, the set of named variables a program receives when it starts. The script
names on that line every variable that passes through:

- `TERM`.
- `KDOS_REPLAY` and `KDOS_JOBS`.
- The packaging knobs `KDOS_ISO_SOURCES`, `KDOS_ISO_OFFLINE`, `KDOS_PACK_KDOS`, `KDOS_MAKE_BINHOST`
  (also passed as `KPKG_KEEP_CACHE`), `KDOS_SDK_IMAGE`, `KDOS_ISO_COMP` and `KDOS_ISO_BLOCK`.
- The size gate's `KDOS_ISO_MAX`, `KDOS_ISO_GATE` and `KDOS_ISO_SOURCES_MAX`.
- `KDOS_IMAGE`.
- `KDOS_CCACHE`.
- The package store's `KDOS_PKG_STORE`, `KDOS_PKG_STORE_MAX`, `KPKG_STORE`, `KPKG_STORE_CHECK`
  and `KPKG_STORE_SALT`.
- `KDOS_GIT_COMMIT`, `KDOS_GIT_DIRTY`, `KDOS_GIT_DATE`, `KDOS_GIT_TIME`, `KDOS_GIT_TAG` and
  `KDOS_GIT_RELEASE`, which stamp the image with the commit and release it was built from.

`HOME` and `PATH` are set there to fixed values rather than passed through.

A build variable therefore needs two edits:

1. The `Makefile` passes it into the container with `-e`.
2. `script/chroot/exec.sh` names it on the `env -i` line.

See
[`env -i` means every variable must be named](build-system.md#env--i-means-every-variable-must-be-named).

### A compiler cache under suspicion

This entry is for when you suspect that a port was built from a stale cached object and not from
its current source. ccache is a compiler cache: it keeps the output of each compile and hands it
back when the same input is compiled again.

Once the `ccache` port is installed in `30_foundation`, every CMake port in the chroot compiles
through ccache into `build/ccache` (see [The compiler
cache](how-kdos-is-built.md#the-compiler-cache)).

A cached object is rarely the cause, for two reasons:

- A hit is byte-identical to a compile.
- A change to the recipe of gcc, binutils, LLVM or Clang, to gcc's version or to the build's fixed
  time stamp (`SOURCE_DATE_EPOCH`) misses the whole cache.

To rule the cache out, rebuild the port with the cache off:

```sh
make build KDOS_CCACHE=0 BUILD_ARGS="--phases <phase> --rebuild <port>"
```

To empty the cache, remove `build/ccache`. A build writes it as root and hands it back to your
user when it exits. A build killed before it could do that leaves the directory owned by root. In
that case remove it from a container, where the command runs as root:
`docker run --rm -v $PWD/build:/b alpine rm -rf /b/ccache`.

### A port that came from the package store

This entry is for when a port was not built at all, because a finished package from an earlier
build was reused in its place.

With `KDOS_PKG_STORE=1` the port's log says `Reusing <port> from the store (<key12>)` and no build
ran. Every input the store key covers matched a package built before (see [The package
store](../03-architecture/packaging.md#the-package-store)).

The usual reason to suspect the store is a package that behaves like an older build of itself,
after a change the key cannot see. Three such changes are:

- A file under `fs/`.
- A library the port finds without declaring it and does not link.
- A `dlopen`ed plugin, which is a library the program loads while it runs.

To build the port regardless, use one of these:

```sh
make build BUILD_ARGS="--phases <phase> --rebuild <port>"   # forced: -f never reads the store
make build KDOS_PKG_STORE=check BUILD_ARGS="--phases <phase>"   # build every hit, log differences
```

`check` writes each port whose rebuild differed from its stored package to
`build/logs/pkgstore-check.log`; see [Testing](testing.md#reading-pkgstore-checklog).

One more message can appear:
`<port>: store key unknown (<dep> is installed with no .pkgsha); building, not storing`. It means
the package database holds no package hash for that dependency, so the key cannot name it. The
port builds, and is not stored until that dependency is reinstalled by `kpkg`.

To empty the store, remove `build/pkgstore`, as for the compiler cache.

### A package manager older than its source

This entry covers a build that installs packages with a copy of `kpkg` compiled from older
sources than the ones in your checkout. [`kpkg`](../06-reference/glossary.md#kpkg) is the KDOS
package manager.

`script/phases/10_bootstrap/120_kpkg.sh` compiles `kpkg` straight into the
[target tree](../06-reference/glossary.md#target-tree) and records a hash of its sources in
`build/mark/bootstrap/kpkg`. `41_system` compiles it again as the `kdos-kpkg` package. Whether it is
recompiled depends on where the run starts:

- A run that includes `10_bootstrap` recompiles it when that hash changes.
- So does a retry with `R` in the failure panel of any later phase, which runs that script first.
  The failure panel is what the build screen opens when a step fails.
- A run that starts later, such as `--continue-from 41_system`, uses the older binary in the target
  tree until `41_system` has built `kdos-kpkg`. One that starts after `41_system` uses it
  throughout.

An older binary can behave differently. The current `kpkg` keeps a file another installed package
still lists (`Keeping <path>: <package> claims it`); an older one can remove it as an orphan
instead. The tool is then missing for every port built after it: a removed `cmp`, for example,
makes bzip2's test fail with `make: cmp: No such file or directory`.

To fix it, recompile `kpkg` in the target tree in place before continuing. Either press `R` while
the failure panel is up, or run a plan naming the one step. A plan that names a step writes no
snapshot unless `--snapshot` is given, and runs the step with `KDOS_REPLAY=1`, so its "already
built" guard stands down and the `10_bootstrap` snapshot is not overwritten:

```sh
make build BUILD_ARGS="--phases 10_bootstrap --steps 10_bootstrap:120_kpkg.sh"
```

Files an older `kpkg` has already removed come back only when their owning port reinstalls. That
needs a recipe change to the port, or a `--rebuild` of it.

### Helpers compiled against the other C library

This entry covers `ports/fetch`, `ports/publish` or `ports/update` failing to run a helper
program after you have used the same checkout both on your machine and inside a container. A C
library is the library every C program calls for basic services such as files and memory. KDOS
uses [musl](../06-reference/glossary.md#musl), and glibc is the GNU C library.

`ports/fetch`, `ports/publish` and `ports/update` compile helpers on first use and keep them in
`ports/.kpkgbin/`, `ports/.portup` and `ports/.portup-tools/`. Each is recompiled on its own
rule:

- `ports/.kpkgbin/kpkg` is recompiled when any of its sources is newer than the binary.
- `ports/.portup` is recompiled when a `.c` or `.h` file under `src/devtools/kdos-portup` or the
  libraries it links is newer.
- `ports/.portup-tools/kpkg` is recompiled only when it is missing or fails to execute.

Suppose you run one of those tools inside a container that mounts the repository read-write, such
as an Alpine-based development container. The helpers are then left compiled against that
container's C library. A binary built against musl does not run under glibc, or the reverse, and
the failure does not say why.

`ports/.portup-tools/kpkg` then fails to execute and is rebuilt on its next use, but
`ports/.kpkgbin/` and `ports/.portup` are kept as long as their sources are older.

To fix it, delete those two and let the next run recompile them. If a container running as root
left them owned by root, delete them from a container. `ports/.srccache` is plain data and does
not need clearing. [Where the build puts things](developing.md#where-the-build-puts-things) has
the details.

### A snapshot the orchestrator refuses

This entry covers a snapshot that could not be written, restored or deleted. A
[snapshot](../06-reference/glossary.md#snapshot) is an archive of the build tree as one phase
left it, which a later build can restore and continue from.

A run that writes snapshots archives the build tree to `build/snapshots/<phase>/` after each
phase from `00_cross` to `50_desktop`. A run writes snapshots when it is given `--snapshot`, or
when writing is turned on in the startup picker, the menu a build opens before it runs anything.
Otherwise only `S` on the build screen writes one, a partial snapshot of the current phase (see
[Snapshots](build-system.md#snapshots)).

A snapshot the orchestrator cannot take is reported as a notice, shown in the build and kept in
`build/logs/snapshots.log`. That phase then has no snapshot to restore or continue from. The table
gives each message with its cause and fix:

| Message | Cause and fix |
|---|---|
| `snapshot <phase> FAILED: only <size> free, need ~<size>` | A snapshot is staged beside the one it replaces, so the free space on `build/snapshots` must hold its estimate plus a fifth: the allocated bytes of the files it will archive, the whole tree for a full snapshot or only the changes for a layer, times the base's compression ratio (a half with no base). Free space, delete old snapshots from the startup picker (`D`) or with `--delete <phase>` (the only way to remove a snapshot `--list` marks as a leftover or unusable), or run `make cleanbuild` (keeps `build/snapshots`) or `make clean` (removes them); both keep `build/keys` and `build/binhost-key`. A snapshot other snapshots layer on is held, not freed, until they go; `make snapshots` shows what is held and why |
| `snapshot <phase> FAILED: build/ is mid-restore of <phase>; refusing to snapshot it` | `build/.restore-in-progress` exists: a restore was interrupted and the tree is part-extracted. A new build refuses to start in the same state with `a restore of <phase> never finished - build/ is inconsistent.` Restore a snapshot again, or run `make cleanbuild` |
| `snapshot <phase> FAILED: mounts still active under build/fs: <paths>` | Something is still mounted under `build/fs`, and it is not the chroot wrapper's: `script/chroot/exec.sh` and `script/chroot/enter.sh` mount in a private namespace of their own and leave nothing behind, even when killed. Look for a bind made by hand or by a wrapper from another tree. The orchestrator first unmounts what it finds itself, lazily if it has to (`released leftover mount(s)`), and names at most three it could not release. Find what holds them, stop it, and unmount the paths |
| `refusing to remove <path>: a directory above it is a symlink` | A restore was deleting what a layer's `.gone` list names, and a directory above that path is a symlink in the tree the chain has extracted so far; deleting through it would delete outside `build/`. A chain `kdosbuild` wrote never produces this, so the layers do not belong together. The restore stops with `build/.restore-in-progress` in place: restore an earlier phase, and delete the snapshot that failed with `--delete <phase>` |
| `refusing removal of '<path>' listed by <file>` | A `.gone` list names a path outside the snapshot path, or with a `..`, `.` or empty component. It is refused before anything is deleted. The snapshot was not written by `kdosbuild`, or was edited; delete it with `--delete <phase>` |
| `the snapshot of <phase> is unusable: a snapshot its layers are built on is missing` | The phase's snapshot is a layer, and a snapshot in its chain is gone or damaged, so it cannot be restored and is not offered. `make snapshots` lists it under `unusable` with the base it misses. Restore another phase, or delete it with `--delete <phase>`; its next snapshot is taken again by the build |
| `deleted <phase>; kept as the base of <phases>` | Not a failure. The deleted snapshot is a base of the snapshots named, so it moved to `build/snapshots/.held/` and they still restore. It is deleted with the last of them |

### Snapshots the orchestrator does not see

This entry covers a build that behaves as if it had no snapshots, although `build/snapshots/` is
full. You see three things:

- The startup picker offers only *start fresh*.
- `--restore` answers `no snapshot for <phase>`.
- `10_bootstrap` re-runs every step.

There are two causes.

**State filed under another name.** Snapshots and logs are filed by phase directory name, and the
orchestrator looks only under the names of the directories in `script/phases/`. State filed under
a name no phase directory has is invisible to it. One way to get there is a `build/` shared with
a checkout whose phases are named differently.

To fix it, file each phase's state under the name of the phase's directory. That covers:

- The snapshot directory under `build/snapshots/`, and the `phase` and `phase_dir` fields of its
  `manifest.json`.
- The log directory under `build/logs/`.
- The names in `build/.devplan.json`.

The two host phases' markers are filed by the `MARK=` directory their `phase.env` names,
`build/mark/cross` and `build/mark/bootstrap`. A marker under any other name makes `10_bootstrap`
re-run its steps.

**A `kdosbuild` older than the snapshots.** Snapshots are written with manifest schema 4, whose
per-path array is `paths`. A binary that knows only `entries` reads every such snapshot as
absent. That is the case when `build/.kdosbuild` was compiled from an older checkout, as a host
copy kept with `KDOSBUILD_BIN` can be. `make snapshots` recompiles it from the current sources
whenever they changed, and `make build` does the same in the build image.

### Re-running an early phase on a later tree

This entry explains why running an early phase again on a tree that later phases have already
built causes damage, and what to run in its place.

`10_bootstrap` run on a target tree that has already been through the userland phases works on
files later phases have replaced. Two things can go wrong:

- Its scripts skip on their markers (see
  [Guards in the early phases](build-system.md#guards-in-the-early-phases)). A script whose guard
  stands down, though, installs its early build into `build/fs` over the newer versions. A failure
  that follows looks like an ordinary build error.
- A full run would also overwrite that phase's snapshot with the later tree filed under its name,
  if that run writes snapshots.

Use `--continue-from` or a narrowed plan instead. A plan that narrows the run writes no snapshots
unless `--snapshot` is given. See [Snapshots](build-system.md#snapshots) and
[Build plans](build-system.md#build-plans).

### A port that needs `--port-jobs 1`

This entry covers a port that behaves differently when the build runs several ports at once
(`--port-jobs`) from when it builds them one at a time (a serial run).

**The port fails, or loses a feature.** A port that builds in a serial run and fails under
`--port-jobs`, or builds there without a feature it has in a serial run, is missing a `depends`
entry for a port of its own phase. Under `--port-jobs` the orchestrator gives every port of a
phase a level, and the ports of one level build side by side. A port builds against the earlier
phases and the lower levels only, and its level comes from its `depends` line. In a serial run the
list order may have installed the undeclared dependency first.

To fix it, compare the port's step log with the serial run's. Look for a configure check that
found a library in one and not the other. Name that port in `depends`, and the level follows.
This is the same defect as
[A dependency the list happened to satisfy](#a-dependency-the-list-happened-to-satisfy),
found sooner.

**What a failed level leaves behind.** A failed level is not committed. The ports that built are
held in the package cache as `<name>.pending` records, and a resumed build
(`--continue-from <phase>`) reuses those whose recipe hash has not changed. The failing port's own
log is the step log named in the failure, as in a serial run.

**A notice about taken paths.** The notice reads
`<taker> took paths from <port>; the serial order had <port> last — pin <port> before
<taker> in 00-order.txt`. It means a recipe's `replaces =` took paths from a port of the same
phase that a level had committed first. The serial run would install that port after the taker
and refuse it as a conflict. To fix it, pin both in the phase's order run, with the replaced port
first. The order run is `00-order.txt` or the names ahead of a `packages.txt`'s first shelf
heading, and it builds one port at a time.

**A `kpkg` without the option.** `<phase>: its kpkg has no --build-only; building one port at a
time` means the `kpkg` in the target tree was compiled from sources without the two-part install,
in which a port is first built and then installed in a separate step, as one restored from an old
snapshot can be. The phase runs serially and is correct. `kpkg` is
not a port, so no port rebuild brings the option. Compile it into the tree again with the plan in
[A package manager older than its source](#a-package-manager-older-than-its-source).

### A make older than the jobserver

`internal error: invalid --jobserver-auth string` comes from a make older than GNU make 4.4 that
reads the level's jobserver from `GNUMAKEFLAGS`: kBuild's `kmk`, which is GNU make 4.2.1, is one.
`common.env` hands the jobserver over as a FIFO, `--jobserver-auth=fifo:…`, and such a make knows
it only as a pair of file descriptors. Unset `GNUMAKEFLAGS` in `build.sh` before the first call, as
the recipes of `kbuild` and `virtualbox-guest-additions` do; the make then runs the `-jN` of
`MAKEFLAGS`, the port's share of the level.

---

## Toolchains and language runtimes

The failures in this section come from the compilers and from the languages a port is written in.
A toolchain is the set of programs that turn source code into something that runs: a compiler, a
linker and the libraries they build against.

KDOS is built on [musl](../06-reference/glossary.md#musl), its C library, with GCC as the system
compiler (`CC=gcc` from `30_foundation` onward), LLVM and Clang as ports, and Rust linked against
the system LLVM. Most of the failures in this group come from an upstream that assumes glibc, the
GNU C library, or a toolchain configured by guesswork.

### Rust with a binding generator

A Rust crate fails with `Dynamic loading not supported`, or its final link fails with undefined
references into a library's `.a` (`libcurl.a` and its `nghttp2_*`). A crate is a Rust package,
and cargo is the tool that builds one.

The cause is static linking, where a library's code is copied into the program and not loaded
when it starts. The musl target links statically unless told otherwise. That has three effects:

- A binding generator (bindgen), which writes the Rust declarations for a C library from its
  headers, cannot load `libclang` at build time.
- A crate that links a system library takes that library's static archive without the libraries
  it depends on.
- Where the link succeeds, the binary carries a private copy that no update to the library's port
  reaches.

The fix is a flag that turns static linking off. Every recipe under `ports/core` that runs
`cargo build`, `cargo install`, `cargo cbuild` or `cargo cinstall` sets the flag, and preflight
fails one that does not:

```sh
export RUSTFLAGS="-C target-feature=-crt-static"
```

For two kinds of recipe that line alone is not enough.

**A build that passes `--target`.** `RUSTFLAGS` reaches build scripts only when cargo builds for
the host. Given `--target`, as Firefox's mach always gives it, cargo passes `RUSTFLAGS` to the
target's crates alone, and a build script that runs bindgen is linked statically again. Such a
recipe also sets `RUSTC_WRAPPER` to a script that runs rustc with the same flag appended: cargo
runs every rustc call, host and target, through it. `firefox-esr`, `librewolf` and `thunderbird`
are the recipes that do.

**A meson build with Rust code.** Meson does not read `RUSTFLAGS` when it asks rustc whether the
target is `crt-static` and which native libraries a Rust static library needs. Given the flag
there alone, it still adds Rust's `self-contained` directory, which holds a `libc.a`, to the link
of every shared library that takes a Rust static library. The library then carries an
uninitialised musl that faults on its first allocation. A meson recipe with Rust code puts the
flag in the compiler command instead, as `mesa` does:

```sh
export RUSTC="rustc -C target-feature=-crt-static"
```

A recipe whose crates run bindgen also points it at `libclang`, which saves it a search:

```sh
export LIBCLANG_PATH=/usr/lib
```

### An LLVM that guessed its triple

The symptom is `fatal error: 'cstddef' file not found` from clang, or from bindgen through
libclang, while gcc compiles the same header.

A target triple is a short name for the kind of system a compiler produces code for: the
processor, the vendor, the operating system and the C library. `clang -print-target-triple`
answers with the triple compiled into LLVM.

When the `llvm` port does not set one, LLVM guesses, and on this system the guess is
`x86_64-unknown-linux-gnu`. Clang then looks for a gcc installation under that triple and finds
none beside gcc's `x86_64-pc-linux-musl`. As a result it searches no C++ header directory at all.
It would also link against glibc's loader.

The `llvm` and `llvm21` ports pass gcc's own triple, `$(cc -dumpmachine)`, as `LLVM_HOST_TRIPLE`
and `LLVM_DEFAULT_TARGET_TRIPLE`. Clang and libclang compile the default in from LLVM's
`llvm-config.h`, so a changed LLVM triple needs `clang` rebuilt as well. A stale clang shows as
the wrong answer from `clang -print-target-triple` after `llvm` is fixed.

The same error comes from a clang given another triple explicitly. The `cc` crate passes Rust's
`--target=x86_64-unknown-linux-musl` to clang, and clang looks for gcc under that triple instead.
`--gcc-triple=$(gcc -dumpmachine)` in `CFLAGS`, `CXXFLAGS` and `LDFLAGS` names gcc's own.
`firefox-esr`, `librewolf` and `thunderbird`, whose Rust crates compile C++ with clang, set it. A
gecko build without it fails on `'new' file not found` under `dist/system_wrappers`.

### A Rust release older than the system LLVM

The symptom is `'+amx-tf32' is not a recognized feature for this target` from rustc, at the first
standard-library build.

The `rust` port links rustc against the system LLVM (`llvm-config = "/usr/bin/llvm-config"` in
the configuration its `build.sh` writes), not the copy in its own tarball. When the system LLVM is
a major version ahead of the one a Rust release was cut against, rustc can name something that
LLVM does not have: a target feature, a pass, an intrinsic.

Upstream's fixes for the newer LLVM land on rustc's development branch first. Until a release
contains them, the port carries those commits as patches beside the recipe, each named for the
LLVM series it adapts to (`rust-llvm<N>-<what>.patch`).

Remove a patch from the recipe when the Rust version it targets includes the change. You can tell
because the patch then fails to apply, and the build stops at that line.

### A crate newer than the toolchain

The symptom is `rustc <version> is not supported by the following packages`.

A crate can declare the oldest Rust version it supports. Cargo refuses a crate whose declared
minimum Rust version is higher than the toolchain, rather than degrading.

The repository pins the toolchain (the `rust` port). The `kdos-fetch` container installs the same
version, read from the `rust` recipe, because a Cargo newer than the one that will compile the
port can write a lock file the target's Cargo refuses. The container reads its Go, Node.js, GHC
and cabal versions from their recipes for the same reason.

To fix it, pin the port to the newest release that builds. Bumping the toolchain instead means
bumping the `rust` port and regenerating every Rust
[vendor bundle](../06-reference/glossary.md#vendor-bundle) against it, which touches every Rust
port rather than one.

The declared minimum is not an oracle. It gates the refusal and says nothing about what the code
uses, so a release declaring an older minimum can still fail on a language feature stabilised
later. The only reliable test is compiling. See
[A Rust port's version is pinned by this tree's compiler](writing-ports.md#a-rust-ports-version-is-pinned-by-this-trees-compiler).

### A vendor bundle in the wrong place

The symptom is `no matching package named '<crate>'` under the offline build, with the crate
sitting in the vendor directory the whole time. A
[vendor bundle](../06-reference/glossary.md#vendor-bundle) holds the dependencies a port's build
would otherwise download.

Cargo finds its configuration by walking up from the current directory. A build that invokes it
from a subdirectory, or with an explicit manifest path from a parent, never reads a configuration
placed next to that manifest.

To fix it, unpack the bundle where the tool will be standing. The recipe's `vendordir` key says
where the *vendoring* must run, which is beside the manifest. The two directories are not always
the same place.

The same message has a second cause. It names a crate that is missing from the bundle when the
build runs a second Cargo manifest outside the workspace, such as an `xtask` crate that writes a
manual page. That manifest resolves against its own lock file. List every such manifest in
`vendorsync`, relative to `vendordir`, and `ports/fetch` passes each to `cargo vendor --sync`. See
[Where the bundle goes](writing-ports.md#where-the-bundle-goes).

### A Python backend resolving a system tool

The symptom is a build system compiled from source inside a step that is supposed to be
downloading. pip is Python's package installer, and the index is the online catalogue it downloads
packages from. A build backend is the tool a Python package names to build itself.

`pip download --no-binary :all:` builds each source distribution's metadata while it downloads. A
build backend that cannot find a system build tool on `PATH` resolves it as a package of the same
name from the index. The index's `cmake` package is CMake's entire source tree, compiled from
scratch; its `patchelf` is patchelf's source tree with an autotools build inside it.

There are two fixes, and which applies depends on the tool:

- Give the fetch image what a metadata build needs, so the installer never reaches for the index's
  copy of a system tool. That is why `ports/Containerfile.fetch` carries `cmake`, `ninja-build`,
  `patchelf`, a compiler and the `python3-dev`, `libffi-dev` and `libssl-dev` headers.
- Name the backends as ports and disable build isolation, when they are packages KDOS should
  have anyway. Most Python recipes install with `--no-build-isolation`.

Where a recipe names an explicit closure with `pypackages`, `ports/fetch` vendors it with
`--no-deps`. Letting pip resolve would drag in every dependency that is already a port and build
each one's metadata to find that out.

### A language standard reaching the compiler's own runtime

The symptom is `unknown type name 'bool'` in a header under `gcc/config/`, while `libgcc` is
being compiled. It comes from a flag meant for ordinary programs reaching the libraries that GCC
builds for itself.

Every phase's `CFLAGS` pins a C standard older than C23 (`-std=gnu99` in `00_cross` and
`10_bootstrap`, from `script/env/host.env`, and `-std=gnu11` from `20_selfhost` onward, from
`script/env/chroot.env`). GCC's configure copies `CFLAGS` into `CFLAGS_FOR_TARGET`, the flags for
the runtime libraries it builds with the compiler it has just built. That runtime includes the
target's own headers, which are written for the new compiler's default standard and use `bool`
without `<stdbool.h>`.

`script/phases/10_bootstrap/100_gcc.sh` and the `gcc` port each pass `CFLAGS_FOR_TARGET` with the
`-std=` flag removed:

```sh
CFLAGS_FOR_TARGET="${CFLAGS/-std=gnu[0-9][0-9]/}"
```

The bare-metal compilers, which build code for microcontrollers, take nothing from the host's
flags. `gcc-arm-none-eabi`, `gcc-avr`, `gcc-riscv64-unknown-elf`, `libstdcxx-arm-none-eabi` and
`libstdcxx-riscv64-unknown-elf` pass `-Os -pipe -ffunction-sections -fdata-sections` as
`CFLAGS_FOR_TARGET` (and, for libstdc++, `CXXFLAGS_FOR_TARGET`), as Alpine's `gcc-cross-embedded`
does. Each choice has a reason:

- **`-Os`.** Every byte of `libgcc` and `libstdc++` a firmware links lands in the part's flash,
  which is kilobytes on an AVR and rarely more than a megabyte on a Cortex-M. The host tree's
  `-O2` would grow each image for speed a microcontroller seldom needs.
- **No `-fPIC` and no `-fstack-clash-protection`.** They would make every microcontroller's
  `libgcc` position-independent and probed.
- **The per-function sections.** They let `--gc-sections` drop what a firmware image does not
  call.

The picolibc ports `unset CFLAGS CXXFLAGS LDFLAGS` before `meson setup` for the same reason:
meson adds the exported flags to the cross compiler's command line as well as the native one's.

### The installed C++ headers shadowing the ones being built

The symptom is `'fenv_t' has not been declared in '::'`, followed by `Cannot compile std module`,
in the `10_bootstrap` GCC log. Make carries on past it, so the step succeeds and the compiler
ships with no `import std;`.

`10_bootstrap` builds the system compiler with the cross-compiler, whose own C++ headers are on
its default search path. A libstdc++ wrapper such as `fenv.h` reaches the C library's header with
`#include_next`, which asks for the next file of that name on the search path. The next directory
holding that name is the cross-compiler's copy of the same wrapper. Its include guard is already
set, so the C library's declarations never arrive.

`script/phases/10_bootstrap/100_gcc.sh` passes `CXXFLAGS_FOR_TARGET="$CXXFLAGS -nostdinc++"`,
which leaves only the headers of the libstdc++ being built. GCC's own configure adds
`-nostdinc++` when it builds the target libraries with the compiler in its own build directory.
`10_bootstrap` builds them with the cross-compiler instead, so the flag has to be passed.

### A libtool 1.x package on musl

The symptom is a library that builds only as a static archive, and a program that then fails to
link against it.

A source whose libtool predates 1.5 configures it with `ltconfig`, which knows Linux as
`linux-gnu*` only. On `x86_64-pc-linux-musl` it answers `dynamic linker characteristics... no`,
turns shared libraries off and builds the static archive whatever `--disable-static` says.

A static library carries no `NEEDED` entries, the records in which a shared library names the
other libraries it needs. A consumer that links it therefore fails on the symbols it needs from
elsewhere: GStreamer's aasink on `libaa.a`'s curses calls.

Refreshing `config.sub` does not help, because the host is recognised and then not matched.
`aalib`'s `ltconfig-musl.patch` adds `linux-musl*` to the `linux-gnu*` case, and its recipe checks
that `libaa.so.1` names ncurses.

### Gettext on musl

The symptom is `undefined reference to libintl_gettext` (or `libintl_ngettext`) at link, from a
program that compiled without complaint. Gettext is the set of functions a program calls to look
up the translation of a message.

musl has `gettext()` and its relatives in libc, and `/usr/include/libintl.h` is musl's, which
declares those plain names. GNU's own `libintl.h` maps every call to a `libintl_`-prefixed name,
`libintl_gettext` and the rest, which only GNU's libintl defines. A program whose objects were
built against GNU's header, a copy it carries or one its build generates, therefore needs that
library to link. Upstream build systems routinely test `uname -s` and take Linux to mean glibc, so
the one platform that needs `-lintl` is the one their test excludes.

There are two fixes. Try them in this order:

1. **Turn translation support off.** No message catalogue ships, so first look for the build's
   own switch: autotools' `--disable-nls`, or a named option such as neovim's
   `-DENABLE_LIBINTL=OFF`. With it the program needs no `libintl` at all; shadow and cryptsetup
   are built that way.
2. **Link the library.** Where the build has no switch (gdk-pixbuf's meson links `intl` whenever
   it finds it, fcitx5 requires it), depend on `libintl` and put `-lintl` where that project's
   link line will keep it.

For the second fix, check which variable survives before choosing one. A `LIBS`-style variable
set with `=` is clobbered by the Makefile, while `LDFLAGS` is usually appended to with `+=` and
sits last on the link line, which is where a library reference belongs. Leave `-liconv` out, even
if habit suggests adding it alongside: musl carries iconv in libc and there is no library of that
name.

`libintl` exists because the `gettext` port is built `--disable-nls` and installs neither GNU's
`libintl.h` nor its library, which is right for a system that ships no message catalogues. The
`libintl` port builds only the runtime library, from the same tarball and version as `gettext`,
and installs no header: `/usr/include/libintl.h` stays musl's.

### A kernel ioctl request missing on musl

The symptom is a request such as `TCGETS2` or `TCSETS2` that is undeclared, although `configure`
found the structure it reads (`struct termios2`, from `<asm/termbits.h>`). An ioctl is a call a
program makes to send a device a request, and each request has a named number.

glibc's `<sys/ioctl.h>` includes the kernel's `<asm/ioctls.h>`. musl's defines its own list of
requests and leaves out the ones glibc gets from the kernel.

To fix it, add the kernel header rather than turning the feature off:
`CPPFLAGS="$CPPFLAGS -include asm/ioctls.h"` on the `configure` line. The `libmodbus` port does
this, and keeps the serial rates only `termios2` can set.

### A glibc-only call on musl

Code written against glibc alone fails on musl in a few recurring ways. All but the last need a
`.patch`:

- `sem_clockwait` and `pthread_cond_clockwait` are glibc's. Wait with `sem_timedwait` (or
  `pthread_cond_timedwait`) and take the deadline from `CLOCK_REALTIME` instead of
  `CLOCK_MONOTONIC`, everywhere the same deadline is computed.
- glibc's `strerror_r` returns the message as a `char *`; the POSIX one musl has returns an `int`
  and fills the buffer. C++ always defines `_GNU_SOURCE`, so a test on that macro picks the glibc
  form on musl too. Add `!defined(__GLIBC__)` to the test that selects the POSIX form, or use
  `strerror`.
- A header that names `siginfo_t` (or another type) without including its header compiles on glibc,
  whose headers include `<signal.h>` on the way to others. Add the include.
- `<execinfo.h>` (`backtrace`, `backtrace_symbols`) is glibc's, and musl has no such header. Where
  it serves only a debugging aid, put the include and its function under `#ifdef __GLIBC__`. A
  crash handler that exits after the backtrace still has to exit without it, or it returns into
  the fault.
- `canonicalize_file_name(path)` is glibc's; `realpath(path, NULL)` returns the same allocated
  string.
- glibc's `strerror_l` takes a null `locale_t` as the current locale; musl's reads the locale's
  `LC_MESSAGES` slot and faults at address `0x28` inside `libc.so`. It compiles and runs until
  the first error is formatted, so it shows as a crash on an error path. Pass
  `newlocale(LC_ALL_MASK, "C", (locale_t) 0)`, which returns the static C locale on both C
  libraries.
- `stat64`, `fstat64`, `lseek64` and `off64_t` exist on musl only as macros for the plain names, and
  only under `_LARGEFILE64_SOURCE`, which `_GNU_SOURCE` does not imply. `aggregate '...::stat64 buf'
  has incomplete type` is the sign. Define it rather than patch: `libreoffice` exports
  `ENVCFLAGS=-D_LARGEFILE64_SOURCE` and `ENVCFLAGSCXX=-D_LARGEFILE64_SOURCE`, which gbuild adds to
  every library it compiles, for the CLucene it bundles.

These ports carry the fixes, counting the items in the list above:

- `freedv-gui`'s `musl.patch` and `backend-musl.patch` carry the first three.
- `labplot`'s `musl-execinfo.patch` carries the fourth.
- `avidemux`'s `musl-glibc-calls.patch` carries the fourth and fifth.
- `libblockdev`'s `c-locale-strerror.patch` carries the sixth.

### `NULL` used as an integer

The symptom is `cannot convert 'std::nullptr_t' to 'uint32_t'` (or another integer type) at a
`NULL`, often the last element of an array of structures whose first member is an integer.

The two C libraries define `NULL` differently in C++. musl's headers define `NULL` as `nullptr`,
which converts only to pointers. On glibc, GCC's own `<stddef.h>` defines it as `__null`, which
also converts to an integer.

To fix it, ship a `.patch` that writes what was meant: `0`, or `{}` for an empty terminating
element. `avidemux`'s `mp4-menu-sentinel.patch` ends a menu list with `{}`.

### A private library loaded by full path, then not found

The build succeeds, and the program fails at start with `Error loading shared library libfoo.so:
No such file or directory (needed by …)`. The missing library sits beside the one that names it, in
a private directory such as `/usr/lib/firefox-esr`.

The two C libraries differ in how they find such a library. The program's launcher loads the
libraries there by full path. Another library then asks for one of them by bare name, in a
`DT_NEEDED` entry, the record in which a library names another it needs. glibc takes the copy
already loaded for a bare-name `DT_NEEDED`. musl looks the name up again on its search path and
does not find it.

To fix it, link with a run path into the directory, `LDFLAGS="$LDFLAGS -Wl,-rpath,<directory>"`.
A run path is a list of directories, stored in a program or library, where the loader looks for
the libraries it needs. Then check `readelf -d` shows `RUNPATH` on the libraries. The
`firefox-esr`, `librewolf` and `thunderbird` ports do this.

### The wide curses API

The symptom is `wget_wch`, `mvwaddnwstr` or another wide-character curses function reported as an
implicit declaration, against an ncurses that has it. Curses is the library family that
text-mode programs use to draw on a terminal, and ncurses is an implementation of it.

KDOS builds one ncurses, with wide-character support (`--enable-widec`), with its headers flat
in `/usr/include` and no `ncursesw/` directory. Two things follow:

- An include of `<ncursesw/ncurses.h>` resolves nowhere.
- `curses.h` declares the wide functions only when `NCURSES_WIDECHAR` is 1, which it derives from
  `_XOPEN_SOURCE_EXTENDED`. Without that define you get the narrow API from the wide library.

To fix it, pass `-D_XOPEN_SOURCE_EXTENDED`, and for the include path build a directory of one
symlink, added with `-I`, as the `stfl` port does:

```sh
mkdir -p compat/ncursesw && ln -sf /usr/include/ncurses.h compat/ncursesw/ncurses.h
export CFLAGS="$CFLAGS -I$PWD/compat -D_XOPEN_SOURCE_EXTENDED"
```

Both are build flags; neither edits the source. How you pass them matters:

- Passed through the environment, they are extended by a Makefile that appends its own with `+=`.
- Passed on the command line, they replace that variable. The assignment then has to carry
  whatever the Makefile's line added that the build needs, such as `-fPIC`.

`stfl` takes the command line, with `-I.`, `-D_GNU_SOURCE` and `-fPIC` spelled out, so that its
Makefile's `-Os -ggdb` never reaches the compiler.

### An ICU component not propagated

The symptom is break-iterator symbols (`ubrk_*`) missing at link. ICU is a library for Unicode
text, and its break iterator finds the boundaries between characters, words and lines.

The break iterator lives in ICU's core library, `libicuuc`. In a shared build, ICU's
`icu-i18n.pc` lists `icu-uc` under `Requires.private`, so `pkg-config --libs icu-i18n` does not
emit `-licuuc`. A program that asks only for the i18n component and calls the core directly then
fails to link. To fix it, add the core library:

```sh
export LDFLAGS="$LDFLAGS -licuuc"
```

---

## The base userland

The failures in this section come from the basic command-line tools a build runs, such as `cp`,
`sed` and `env`, and from the checks a finished package has to pass. The userland is every
program on the system outside the kernel, and the base userland is the small set of tools
everything else is built with.

KDOS's base userland is GNU at every name: coreutils as separate programs, grep, sed, gawk,
findutils, diffutils, patch and tar, cross-built in `10_bootstrap` and rebuilt as ports in
`30_foundation`. A build system that assumes GNU behaviour gets it from the first configure
script on. Examples of that behaviour are `sed -i`, `expr length`, `ln --relative`, `date --date`,
`\|` in a basic `grep` pattern, and a `mkdir` that configure accepts as thread-safe.

`which` is GNU's. `getconf`, `getent` and `iconv` are musl's own (the `musl-utils` port), so they
answer for musl's limits, databases and converters, not glibc's.

### A link at a copy's destination

This entry covers a copy that fails with `not writing through dangling symlink`, or that
overwrites a file outside the package. A symlink is a file that points to another path, and it
dangles when nothing exists at that path.

`cp` writes through a link at the destination, and GNU `cp` refuses one that dangles with
`not writing through dangling symlink`. An absolute link inside `$PKG` names a path on the build
root, not in `$PKG`. So one of two things happens:

- The link dangles there.
- When the package is already installed, the link leads to the installed file and the copy
  overwrites that instead.

To replace a link with the file it names, read it, `rm` it, then copy. The `libreoffice` recipe
does this for its `.desktop` entries, which upstream installs as absolute links into
`/usr/lib/libreoffice/share/xdg`; a copy is what preflight's name, icon and command checks can
read.

### A file installed unreadable

This entry covers a package refused because of a file's mode, the permission bits that say who
may read, write or run it.

A package with a regular file that users cannot read, or a file in `usr/bin` or `usr/sbin` with no
`x` bit, is refused by the [package lint](../03-architecture/packaging.md#the-package-lint). An
unreadable file in `/etc` or `/usr` breaks every non-root user of it, and silently:

- `git` stops on an unreadable `/etc/gitconfig`.
- `/etc/profile` skips an unreadable `profile.d` script.
- `pkgconf` fails every module that `Requires` an unreadable `.pc`.

Root reads the file, so nothing in the build notices.

What to do depends on how the file gets its mode:

- **A file placed with `install`.** GNU `install` writes the mode `-m` names, whatever the source,
  `/dev/stdin` included, so `install -Dm644` in a recipe is enough.
- **A file a build writes with a generator, a heredoc or `cp`.** It takes the generator's mode or
  the umask's. neverball's `mapc` writes its compiled levels 0600, and its recipe follows the
  copy with `chmod -R a+rX`.
- **A state file its daemon creates when missing and rewrites at every start.** It belongs in no
  package. nfs-utils' recipe removes `/var/lib/nfs/state`, which `rpc.statd` writes 0600 as root.
- **A file that must stay private, such as a credential.** It belongs on the lint's allowlist,
  with the reason, in `src/system/kdos-kpkg/lint.c` and in the table on the package lint's page.

### Quoted `env` output

This entry covers a port's test that fails because the environment it printed has quotes it did
not expect.

coreutils' `env` and `printenv` print each value in shell-escape quoting whenever it holds a
space or a shell metacharacter (`FOO='a b'`), as `ls` quotes names. A test that compares
`env` output against a file written for the unquoted form fails on every such variable.

`QUOTING_STYLE=literal` in the test's environment restores the bare form. A harness that starts
each test under `env -i` drops it, so the variable has to go through the harness's own per-test
environment. bmake's recipe passes it as `ENV.<test>`. For `export`, which prints the whole
environment, the recipe filters it back out of the compared output.

### A package the lint refuses

This entry covers a port that compiled and installed into its staging directory, and was then
refused when `kpkg` checked the result. The build ran and the staged tree broke a packaging rule.
The rules refuse:

- A path outside the layout.
- A world-writable file.
- A patch leftover.
- A pkg-config module that does not resolve.
- An ELF object with an executable stack, a text relocation or a build-directory `RPATH`. ELF is
  the file format of Linux programs and libraries.

Each `ERROR: lint:` line names the path and the rule, and no package file is written. [What the
package lint refuses](writing-ports.md#what-the-package-lint-refuses) gives the fix for each rule;
fix the recipe and build again.

---

## Upstream build systems

The failures in this section come from a port's own build system. Upstream is the project that
writes a piece of software, and its build system is the set of scripts it ships to compile and
install that software: a `configure` script, a makefile, or a description for CMake or meson.

Those scripts meet four constraints in KDOS:

- The build has no network.
- The C library is musl.
- The compiler is newer than the one upstream tested.
- `make` runs in parallel.

### A build that reaches the network

The symptom is `is the internet available?`, `cannot compute hash on failed download`, or
`Could not resolve host`, hours in.

The build container runs with `--network none`, so nothing a build tries to download arrives.
Four shapes cause this:

| Shape | Looks like |
|---|---|
| A meson subproject fallback | `script/bin/meson` gives every setup `--wrap-mode=nodownload`, so the setup stops with the subproject's name instead of fetching its wrap |
| A CMake download call | A hash computed on a failed download |
| A dependency fetched from version control at configure time | A clone attempt |
| A Python build backend resolving a package | A package index request |

Which fix is right depends on what the build is trying to fetch:

- **A real library** becomes a port. Look for the project's own escape hatch first; many have a
  "use the system copy" switch. A meson subproject is never fetched: the setup fails on it. Then
  either the library's port goes in `depends`, or `--wrap-mode=nofallback` makes the system copy
  required.
- **A header-only submodule nobody else uses** becomes a second `source`, extracted where the
  probe already looks.
- **A build-time generator** becomes a host dependency.

CMake's `FetchContent`, its command for downloading a dependency while it configures, has a
generic override:

- `-DFETCHCONTENT_FULLY_DISCONNECTED=ON` forbids downloads.
- `-DFETCHCONTENT_SOURCE_DIR_<NAME>=<dir>` points one dependency at a directory you supply.

Two ports show the override in use. The `libavif` port does this for `libargparse`, which it
carries as a second source. `minizip-ng` does it for PPMd, which it clones from 7-Zip whatever
its own `MZ_FETCH_LIBS` says. Its second source is the 7zip port's tarball under the same name
and hash, so the archive holds the file once and both ports read it.

The `qemu` port is the worked example of the fourth shape. Its configuration builds a Python
environment. With downloads enabled, which is its default, it drops the offline flag. The
installer then goes to the network for packages that are vendored in the tarball itself, that is,
shipped inside it. It fails naming whichever it asked for first.

`--disable-download` is the flag. It also stops a device-tree submodule being fetched, so a
target that needs one then fails configuration. The port supplies the library instead, with
`--enable-fdt=system` and a dependency on the `dtc` port.

### An unknown meson option

The symptom is `Unknown options` at setup, before a line is compiled. Meson is a build system,
and its setup step reads the options a recipe passes with `-D`.

Option names have no universal spelling: one project's test-disable option is fatal in the next.
To get the names right:

- Read the option file (`meson_options.txt` or `meson.options`) out of the tarball.
- Use meson's built-in options when you want a meson-level setting, because those are always
  valid.

Preflight checks every `-D` a recipe passes against the port's own option file. That catches the
mistake in the few minutes preflight takes, where the build would catch it only when the port's
turn comes.

### A meson feature given a boolean

The symptom is a configure-time error saying the value is not one of the choices, on a line that
looks correct.

Meson has two option types that look alike in a recipe:

- The *feature* type takes `enabled`, `disabled` or `auto`, and refuses a boolean.
- The *boolean* type takes `true` and `false`.

Match the type in the option file. Preflight validates these two types, the ones with a closed
value set.

### A missing meson prefix or library directory

The build and install succeed, and at run time a shared library cannot be loaded
(`Error loading shared library`).

meson's default library directory is not on the runtime linker's search path. The runtime linker
is the program that finds and loads a program's shared libraries when it starts. Pass
`--prefix=/usr --libdir=lib` on every `meson setup`.

A stale package-config file under the old prefix can also shadow the fixed one. After correcting a
prefix, delete the old files and the old package-config file, then rebuild the consumers, the
ports that build against this one.

### Two introspection runtimes in one process

The symptom is `cannot mix girepository 1.0 (via libpeas) and 2.0 (via pygobject)`, or a program
whose Python plugins crash on load.

A typelib is the compiled description of a library's interface that lets a language such as
Python call it. PyGObject from 3.52 on loads typelibs through glib's `girepository-2.0`. A library
built on the `gobject-introspection-1.0` runtime cannot share a process with it. So every library that loads
Python into a program must be on the same runtime as PyGObject. `libpeas` 1.38 is, and `rhythmbox`
needs it for its Python plugins.

### An old CMake policy floor

The symptom is `Compatibility with CMake < 3.5 has been removed`, from a project whose
`cmake_minimum_required` predates CMake 3.5. The `cmake` port (4.x) refuses such a floor unless
told otherwise:

```sh
-DCMAKE_POLICY_VERSION_MINIMUM=3.5
```

A `-D` reaches only the CMake run it is given to. Sometimes the floor is in a library the project
builds from source through `ExternalProject`. In that case export the variable instead, because
every nested CMake run reads it from the environment. `kodi` does this for its internal PCRE.

### A policy set to its removed behaviour

The symptom is `Policy CMP0026 may not be set to OLD behavior`, from a
`cmake_policy(SET <policy> OLD)` in the project.

CMake 4 has only the new behaviour of the policies CMake 3.0 introduced, and no flag selects the
old one. Ship a `.patch` that does one of two things:

- Drops the `cmake_policy` line.
- Sets it to `NEW` and rewrites the code that depended on the old behaviour. `lmms`'s
  `fix-cmake-policy.patch` reads a target's path through `$<TARGET_FILE:...>` instead of its
  `LOCATION`.

A library the project builds from source is patched through the project's own patch list for it.
`kodi`'s `pcre-cmp0026.patch` adds a PCRE patch to the list in `FindPCRE.cmake`, and that PCRE
patch drops the line. The `LOCATION` reads the line covered are in parts Kodi does not build.

### A JVM tool older than the JDK

The symptom is
`BUG! exception in phase 'semantic analysis' ... Unsupported class file major version 69`, from a
Groovy script (or another tool built on the ASM bytecode library) that the build runs on the JDK.
The JDK is the Java development kit, and the JVM is the virtual machine that runs Java programs.

The tool reads the JDK's own class files, and its bundled ASM rejects a class file format newer
than it knows. Major version 69 is Java 25, the `openjdk` port.

Move the tool to a release whose ASM reads that format. This is a new source, so it needs
`ports/publish`. `kodi`'s binding generator needs Groovy 4.0.33 or later.

### A version test that excludes a newer major release

The symptom is `too few arguments to function 'GifFileType* DGifOpen(void*, InputFunc, int*)'`,
with `'GifLastError' was not declared in this scope`, in code that supports two giflib interfaces.

The code tests `GIFLIB_MAJOR == 5` for the current interface and takes the giflib 4 calls for any
other version. The `giflib` port is 6, which keeps the 5 interface, so the test picks calls giflib 6
does not have.

Ship a `.patch` that tests `>= 5` (and `< 5` for the old branch). `kodi`'s
`texturepacker-giflib6.patch` does this for its TexturePacker build tool.

### A requirement a find module misreads

The symptom is `find_package called with invalid argument "1"`, or
`Could not find a configuration file for
package "<Name>" that is compatible with requested version "1"`. It comes from a find module the
project ships, with `CMAKE_REQUIRE_FIND_PACKAGE_<Name>=ON` on the command line. A find module is
a CMake script that locates one library.

The module passes `${<Name>_FIND_REQUIRED}` to its own config-package search as a bare argument,
expecting it empty or `REQUIRED`. A requirement sets it to `1`. The search reads that `1` as a
version when no version comes before it, and rejects it as an unknown argument when one does.

Leave that package unrequired. After the configure, check the generated build for the definition
the package enables, as `labplot` does for Cantor and NetCDF:

```sh
grep -q -- -DHAVE_NETCDF build/build.ninja
```

### A Qt private module not loaded

The symptom is `Missing Qt6::GuiPrivate`, or a link to a `Qt6::<Module>Private` target CMake does
not know. It comes from a project that asks for Qt's private API through
`find_package(Qt6<Module> ... Private)` or only tests `TARGET Qt6::<Module>Private`.

Qt keeps each private module in its own package, `Qt6<Module>Private`, and finding the public one
does not load it. `-DQT_FIND_PRIVATE_MODULES=ON` makes every Qt module found load its private
counterpart too (`labplot`).

### The Qt 6 set at two releases

This entry covers a preflight failure that reads:

```text
  Qt set                                                     FAIL
      the Qt set is more than one release: 1 at 6.12.0 (qt6-qtsvg); 28 at 6.12.1
```

Every `qt6-*` module but `qt6-qtwebengine` builds against `qt6-qtbase`'s private headers, which
change from one Qt release to the next. Preflight therefore refuses a tree whose modules are at two
versions, and names the ones apart from the rest.

Three more rules have their own messages:

- Qt WebEngine must be on the line made for the set's minor release
  (`not the line made for the Qt set minor version`).
- A Qt WebEngine line the check's table does not name is refused
  (`no row of the table names the Qt minor release line … is made for`). The fix is a row in the
  `webline` table of `qt_set()` in `testing/preflight.sh`, naming the Qt minor release the line is
  made for.
- `python3-pyside6` is held to the set's first two version components
  (`not at the Qt set minor version`).

Bump the set in one change; [How Qt 6 is built](writing-ports.md#how-qt-6-is-built) says what moves
with it.

### Eigen without its legacy variables

The symptom is `Eigen3 library NOT FOUND`, or Eigen's headers not found, with the `eigen` port
installed.

The Eigen 5 config file defines the `Eigen3::Eigen` target only. A project that tests
`EIGEN3_FOUND` or reads `EIGEN3_INCLUDE_DIR` or `EIGEN3_VERSION_STRING` gets none of them.

Keep `CMAKE_REQUIRE_FIND_PACKAGE_Eigen3=ON`, so a missing library still stops the configure. Then
give the three variables from `eigen3.pc`, as `labplot` does:

```sh
-D EIGEN3_FOUND=ON \
-D EIGEN3_INCLUDE_DIR="$(pkg-config --variable=prefix eigen3)/include/eigen3" \
-D EIGEN3_VERSION_STRING="$(pkg-config --modversion eigen3)" \
```

Two more traps come with Eigen 5:

- **A bundled copy.** A project that falls back to its bundled Eigen when the variables are
  missing builds with no error and ships its own copy. `solvespace` names `EIGEN3_INCLUDE_DIRS`
  for that reason.
- **The C++ standard.** Eigen 5 also needs C++14, so a project that sets `CMAKE_CXX_STANDARD` to
  11 stops with `#error Eigen requires at least c++14 support`. A normal `set()` in the project
  overrides a `-D` cache value, so the standard is raised by a patch to that line (`solvespace`'s
  `eigen5-cxx14.patch`).

### A plugin built with no compiler flags

The symptom is `fatal error: glib.h: No such file or directory` (or another dependency's header)
in one plugin of a project whose plugin list the recipe names, where the rest of the build found
that header.

The plugin's configure fragment declined it for this configuration and set no flags, but the
explicit list still puts it in the build. AbiWord's `rsvg` plugin is declined under the GTK front
end, which draws SVG itself, and `abiword`'s list leaves it out.

Read the plugin's `plugin.m4` (or equivalent) for the condition, and drop the plugin from the
list.

### A Qt 5 program built against Qt 6

The symptoms are `'class QTextStream' has no member named 'setCodec'`,
`'QRegExp' was not declared in this scope` and
`no matching function for call to 'QString::indexOf(QRegExp)'`, across many files of a program
whose project file adds `core5compat` under Qt 6.

The project file accepts Qt 6, but the code does not. Qt 6 removed these interfaces, and
`core5compat` restores only some of them, and only where a file includes their header.

Read the packaging files upstream ships (`*.spec`, `debian/control`) for the Qt it builds with.
When that is Qt 5, depend on the `qt5-*` ports and run `qmake-qt5` with Qt 5's `lrelease` from
`/usr/lib/qt5/bin`. `smplayer` is built this way.

### A source file in a moc list

The symptom is
`qt6_wrap_cpp: TARGET parameter is empty. Since the file .../X.cpp is a source file, the TARGET
option must be specified.` moc is Qt's code generator, which reads a class marked `Q_OBJECT` and
writes the extra C++ that Qt needs for it.

Qt 6 runs moc on a `.cpp` file only for a named target, so it can add the target's build directory
to the include path for the `X.moc` the file includes. The fix depends on the file:

- A `.cpp` with no `Q_OBJECT` class gives moc nothing to generate. Ship a `.patch` that drops it
  from the list.
- One with a `Q_OBJECT` class keeps it and gains `TARGET <target>`, after that target is
  declared.

`avidemux`'s `qt6-moc-headers-only.patch` drops two of the first kind.

### An older standard after CMake's

The symptom is `#error "Qt requires a C++17 compiler"`, then
`'is_integral_v' is not a member of 'std'` from Qt 6's headers, with `-std=c++17 -std=c++11` on
the compile line.

The project asks CMake for C++17 through `CMAKE_CXX_STANDARD`, but also passes `-std=c++11`
through `add_definitions()` or `add_compile_options()`. CMake puts compile options after the
standard flag it derives, so the older one wins, and no `CXXFLAGS` value can come later.

Ship a `.patch` that drops the option: `avidemux`'s `qt6-no-cxx11.patch`.

### FLTK's headers needing Cairo's

The symptom is
`/usr/include/FL/Fl_Cairo.H:40:11: fatal error: cairo.h: No such file or directory`, compiling an
FLTK interface.

The `fltk` port is built with Cairo, so `FLTK_HAVE_CAIRO` is set in `FL/fl_config.h` and its
headers include `<cairo.h>`, which sits in `/usr/include/cairo`. `fltk-config --cxxflags` names that
directory, but a project that finds FLTK through CMake's `FindFLTK` gets FLTK's include directory
alone.

Add Cairo's flags to the C++ flags and `cairo` to `depends`. `lmms` appends
`$(pkg-config --cflags cairo)` to `CMAKE_CXX_FLAGS` for its ZynAddSubFX editor.

### A bundled header shadowed by the system's

The symptom is `unsupported Lua version (i.e. not Lua 5.1, 5.2, 5.3, or 5.4)` from sol2, with
`LUA_ERRGCMM` and `lua_newstate` errors after it, in a project that bundles its own Lua.

The `lua` port is Lua 5.5, whose headers sit in `/usr/include`. A project that compiles a bundled
Lua puts that copy's directory first with `-I`. A header the bundle lacks is still found in
`/usr/include`, though, and it then includes the system's `lua.h` from beside itself. sol2
includes `<lua.hpp>` whenever one exists, and the bundled Lua usually ships none.

`-DSOL_NO_LUA_HPP=1` has sol2 include `lua.h`, `lualib.h` and `lauxlib.h` directly, which the
bundle has (`satdump`).

### A misspelt CMake option

The option had no effect, and the build did the thing you disabled.

CMake prints a warning about manually-specified variables that were not used and carries on.
Meson does the opposite and fails at setup. Read that warning in the log rather than trusting the
exit status, and take option names from the project's own `option()` declarations.

### A CMake file with no project declaration

The library builds and installs, and then every static link against it fails on unwinder symbols.
An unwinder is the code that walks back up the call stack, for example when a C++ exception is
thrown.

A `CMakeLists.txt` with no `project()` gets an implicit one covering only C and C++. Assembly
sources are then silently dropped, and the archive is missing the routines written in assembly.

The fix is to configure from a directory whose `project()` enables the `ASM` language. LLVM's
standalone `libunwind/` directory has no `project()` of its own, so the `libunwind` port
configures LLVM's `runtimes/` directory (`project(Runtimes C CXX ASM)`) with
`-D LLVM_ENABLE_RUNTIMES="libunwind"`.

### A library installed into the source tree

The install step reports `Installing: …/pkg/var/cache/kpkg/work/<port>/<source>/lib/lib….so`, and
the check that the library is under `/usr/lib` fails.

Two things combine to cause this:

- The project declares an install directory itself, with `set(CMAKE_INSTALL_LIBDIR lib CACHE PATH
  …)` rather than through `GNUInstallDirs`.
- The recipe passes `-DCMAKE_INSTALL_LIBDIR=lib`.

A relative value given on the command line without a type is made absolute when the project then
declares the entry a `PATH`, and it is made absolute against the build's working directory.

Leave the variable out when the project's default is already the one wanted, or give it a type,
`-DCMAKE_INSTALL_LIBDIR:PATH=lib`. `shapelib` leaves it out.

### Go building into its own directory

The install step reports `cp: -r not specified; omitting directory` on a path that looks exactly
like the binary it wanted.

Building with an output name equal to an existing directory of the same name writes the binary
inside that directory. Build into a directory of your own and install from there.

### `C compiler cannot create executables`

The symptom is exactly that message, from an old configuration script.

The message blames the toolchain and is almost never about the toolchain. Read the port's own
`config.log` (see [Reading a failure](#reading-a-failure)): the real error is next to the failing
test program.

For a configuration script generated by an old autoconf, the cause is the test program's old-style
C (implicit `int`, implicit declarations, unprototyped definitions). GCC 14 and later treat these
as errors, and the `gcc` port builds GCC 16. Suppress the whole family at once, because otherwise
each one costs another failed build to discover:

```sh
export CFLAGS="$CFLAGS -Wno-implicit-function-declaration -Wno-implicit-int \
  -Wno-int-conversion -Wno-incompatible-pointer-types -Wno-return-mismatch \
  -Wno-declaration-missing-parameter-type"
```

### A configuration script preferring another compiler

The symptom is `C compiler cannot create executables` from a configuration script, with a
working compiler on the search path the whole time.

The standard compiler-detection macro walks a preference list, and some projects put an
alternative compiler first. The moment that alternative becomes a port, every such recipe silently
changes toolchain.

The environment of `30_foundation` and every later phase therefore sets `CC=gcc` by name. A
distribution that builds itself cannot have its toolchain depend on which ports happen to be
installed. A configuration script that ignores `CC` needs its own switch, passed in the recipe.

### An optional tool found in the tree

The build runs a program the recipe never named, such as `inkscape` or ImageMagick's `magick`, and
fails inside it.

`configure` looks the tool up with `AC_PATH_PROG`, and the build uses it when it is found. It is
found because another port installed it into the tree before this one. Whether the step runs then
depends on the build order, not on the recipe.

Pass the cache variable empty on the `configure` line, so the lookup is recorded as having found
nothing:

```sh
./configure --prefix=/usr ac_cv_path_INKSCAPE=
```

`mkvtoolnix` does this. Its Rakefile renders the Windows icon set with Inkscape and ImageMagick
whenever both are found, and Inkscape crashes in the chroot.

### A build calling `python`

This entry covers a build that runs `python` and fails inside a Python script, or that cannot
find `python2`.

The `python3` port installs `python` as a link to `python3`. A makefile or a script that runs the
unversioned program therefore gets Python 3, and there is no Python 2 on the system. A script
written for Python 2 fails at the first construct Python 3 dropped:

- `SyntaxError: Missing parentheses in call to 'print'`.
- `invalid syntax` on `except E, e:`.
- `ModuleNotFoundError` for a renamed module such as `urllib2` or `ConfigParser`.

What to do depends on where the script is used:

- A script the build runs needs a `.patch` porting it.
- A script the package would install with a `python2` shebang is deleted from `$PKG`, so it is not
  shipped unable to start. `john` and `tuxpaint` do this. A shebang is the first line of a script,
  which names the interpreter that runs it.

A makefile that names `python2`, or an interpreter by absolute path, usually reads it from a
variable. Pass the variable on the `make` line, which also reaches the makefiles it calls:

```bash
make -C roms bios PYTHON=python3
```

The `qemu` port does this for SeaBIOS, iPXE and the option ROMs.

### Autoconf lowering the C++ standard

Every compile line reads `g++ -std=gnu++11`, and the code fails on a C++17 feature: a
`static_assert` demanding C++17, or `'exchange' is not a member of 'std'`. `configure` shows
`checking for g++ option to enable C++11 features... -std=gnu++11`.

A `configure` generated by Autoconf 2.72 probes for C++11 with a test program that assigns a
`u8""` literal to a `const char *`. Under GCC's default of C++20 that literal is `char8_t`, so
the probe fails. `configure` then adds the first option that passes, `-std=gnu++11`, to `CXX`
itself.

The fix is to set the probe's cache variable empty. That records that no option is needed and
keeps the compiler's default. The alternative, naming a standard in `CXXFLAGS`, pins one the code
may outgrow.

Where the variable is set depends on the phase:

- `script/env/chroot.env` exports it empty for every package phase from `30_foundation` to
  `60_kernel`, so a port built in them does not meet this.
- `20_selfhost` unsets it, because it builds the compiler itself.
- A recipe that must not depend on the phase environment, such as one also built by hand or on an
  installed system with `kpkg`, passes it on its own `configure` line, as `rdfind` does:

```bash
./configure --prefix=/usr ac_cv_prog_cxx_cxx11=
```

### `u8` literals under C++20

The symptom is
`error: no matching function for call to 'std::__cxx11::basic_string<char>::basic_string(const
char8_t [4])'`, or `invalid conversion from 'const char8_t*' to 'const char*'`, at a `u8"..."`
literal.

GCC 16 compiles C++ as C++20 unless told otherwise. C++20 gives a `u8` literal the type
`const char8_t[]`, which converts to neither `std::string` nor `const char *`. Code written for
C++17 assumed plain `char`.

Build the port as C++17. Use the project's own switch where it has one, so its configure checks
see the same standard: `ardour` passes waf's `--cxx17`. A project with no switch takes
`-std=gnu++17` in `CXXFLAGS`.

### Newer-compiler diagnostics as errors

The symptom is `error: incompatible pointer types`, or a similar diagnostic that is a warning
with older compilers. GCC 14 made this one an error. Disable it for the port:

```sh
export CFLAGS="$CFLAGS -Wno-incompatible-pointer-types"
```

### A shift count out of range in inline assembly

The symptom is `Error: operand type mismatch for 'shr'` (or `sar`, `shrd`) at an `asm` line,
reported through `lto-wrapper` while a library links.

The source hands x86 inline assembly a shift count under the `"ci"` constraint, which means an
immediate or `%cl`. Link-time optimisation can propagate a count as a constant outside 0 to 31.
Once it does, the assembler gets an immediate it cannot encode.

FFmpeg 4.4.2 does this in `libavcodec/x86/mathops.h`. FFmpeg's own fix, in its later releases,
masks the constant and takes `%cl` otherwise. A program that builds a private FFmpeg 4 from a
tarball it carries takes that fix through its own patch list. `avidemux`'s
`ffmpeg-mathops-shift.patch` adds it to `avidemux_core/ffmpeg_package/patches/upstream/`, which
Avidemux applies to that tree.

### A POSIX function hidden by a strict C standard

The symptom is `error: implicit declaration of function 'strdup'` (or `fileno`, `popen`) in a C
file of a KDE project, whose command line carries `-std=c99`. POSIX is the standard that
describes the Unix system interface, and these functions come from it and not from the C
language standard.

KDE's compiler settings in `extra-cmake-modules` set strict C99 unless `CMAKE_C_STANDARD` is
already set, and musl's headers declare no POSIX function in a strict ISO mode. Flex scanners and
bison parsers are where it shows.

Give the standard on the configure line with GNU extensions on, which the settings then leave
alone:

```sh
-D CMAKE_C_STANDARD=99 -D CMAKE_C_EXTENSIONS=ON
```

`digikam` takes GNU C99. `kdevelop` takes GNU C23, because its lexer also includes a Qt header
that uses `static_assert`.

A GNU extension (`exp10`, `pow10`) stays hidden in a GNU mode too. musl declares it only under
`_GNU_SOURCE`, which no `-std` defines. `labplot` adds `-D_GNU_SOURCE` to `CFLAGS`, which also
lifts the strict mode's hiding of POSIX.

### C flags handed to the C++ compiler

This entry covers several failures with one cause: the tree's `CFLAGS` carry `-std=gnu11`, a
flag for C, and a build passes them to the C++ compiler.

**A configure script that tests C++ switches with `CFLAGS`.** The script reports that its C++
compiler works and then that it supports no C++ standard
(`Checking for availability of switch -std=c++11 in g++ ... no`), and a feature that needs C++
stops it. The script tests C++ switches with `CFLAGS` and `-Werror`. g++ warns that the tree's
`-std=gnu11` is valid only for C, and `-Werror` makes the warning the failure. Remove the standard
from `CFLAGS` where the project sets its own C standard:

```sh
export CFLAGS="${CFLAGS/-std=gnu11/}"
```

`retroarch` is the example; it compiles its C as `-std=gnu99` either way. `handbrake` takes the
same line for a different reason: its make system adds `CFLAGS` to every C and C++ compile, its
own and each bundled library's, and each of those names its own C standard.

**A build that adds `CFLAGS` to its C++ compile line by design.** Such a build
(`CXXFLAGS += $(CFLAGS)`, or `AM_CXXFLAGS` built from `@CFLAGS@`) compiles, but `cc1plus` prints
`command-line option '-std=gnu11' is valid for C/ObjC but not for C++` for every C++ file. Move
the standard into `CC`, which only the C compiler is run as, so the C files keep GNU C11:

```sh
CC="gcc -std=gnu11" CFLAGS="${CFLAGS/-std=gnu11/}" ./configure ...
```

`ghostscript` is the example. Some builds need a variation on that line:

- **A makefile that assigns `CC` itself** takes it on the `make` line instead, with `CFLAGS`
  exported rather than given there, since a `CFLAGS` on the `make` line replaces every
  `CFLAGS +=` in the makefile. `mupen64plus` and `mupdf` are the examples.
- **A compiler run from a list rather than a shell** (calibre's `setup.py`). `CC` cannot carry a
  flag there, and the standard is removed from `CFLAGS` for that one command.
- **A project that takes one optimisation string for both languages** (`cups`' `--with-optim`)
  gets `CFLAGS` without the standard there.
- **A bundled library that a makefile builds with `CFLAGS` alone** (nmap's `liblinear`) is built
  first by the recipe, with its own `make` line, so the project's make finds it up to date.
- **A helper that a `configure` script builds through `make`** (hplip's `Dat2drv`) takes a
  `CFLAGS=` in `GNUMAKEFLAGS` on the `configure` line. `MAKEFLAGS` does not reach it, because
  every Autoconf `configure` empties `MAKEFLAGS` first.

**The same warning in every consumer of a library.** This comes from the library's config script.
FLTK's CMake writes its own `CMAKE_C_FLAGS` into `fltk-config` as both `--cflags` and
`--cxxflags`. Every FLTK program (flrig, fldigi) would then compile its C++ with the tree's C
flags, and with the prefix map and fortify include directory of FLTK's build. The `fltk` recipe
therefore runs cmake with `CFLAGS` and `CXXFLAGS` empty. It gives the tree's flags, followed by
Release's `-O3 -DNDEBUG`, as `CMAKE_C_FLAGS_RELEASE` and `CMAKE_CXX_FLAGS_RELEASE`, which
`fltk-config` does not read.

**A script that copies `CFLAGS` into `CXXFLAGS` by mistake.** It fails the same way, and
`config.log` shows `-std=gnu11` on a `g++` line. LibreOffice's `configure` saves `$CFLAGS` before
its `-Wsfinae-incomplete` probe and restores it as `$CXXFLAGS`, so its C++20 probe fails with
`checking whether g++ supports C++20... configure: error: no`. There the fix is a patch to the
generated `configure` alone (`libreoffice`'s `sfinae-probe-cxxflags.patch`). The build reruns
`autogen.sh` when `configure.ac` is newer than the configuration, so that file is left untouched.

### A source written for C23

The symptom is `error: unknown type name 'bool'`, with GCC's note that `bool` is defined in
`<stdbool.h>`.

The source is C23, where `bool`, `true` and `false` are keywords. Its build names no standard,
because GCC's own default is GNU C23. The tree's `-std=gnu11` in `CFLAGS` takes that default away.

Name C23 after it. The last `-std=` on a command line is the one GCC takes:

```sh
export CFLAGS="$CFLAGS -std=gnu23"
```

`gthumb` is the example.

### A standard header the source never includes

The symptom is `error: 'int64_t' was not declared in this scope`, or
`'int64_t' does not name a type` in a declaration, with GCC's note that it
`is defined in header '<cstdint>'`.

GCC 16's C++ library headers do not include `<cstdint>` and similar headers on the way to their
own, so a source file that uses a type without including its header fails. The same holds for:

- `'pthread_t' does not name a type` in a file that never includes `<pthread.h>`.
- `'QElapsedTimer' was not declared` in a file that never includes `<QElapsedTimer>`, which no
  other Qt header brings in.
- `'PATH_MAX' was not declared` without `<limits.h>`.

Ship a `.patch` that adds the `#include` the note names, to the header it points at. The examples
are:

- `onnxruntime`'s `gcc16-cstdint.patch`
- `audacity`'s `sqlite-helpers-cstdint.patch`
- `kodi`'s `platformdefs-limits.patch`
- `flmsg`'s `font-browser-pthread.patch`
- `labplot`'s `elapsed-timer-include.patch`

Build the rest of the port with `ninja -k 0` (or `make -k`) before writing the patch, so it names
every file at once. Both options keep the build going past a failure.

### A project macro that breaks a library header

The symptom is `expected unqualified-id before numeric constant`, pointing at a `#define` in the
project's own header but reported inside a system library's header (`volk_common.h` here).

The project defines a short name as an object-like macro, and a library header included after it
uses the same name for a variable. A newer release of the library added the name.

Ship a `.patch` that turns the macro into a `constexpr` constant, which a local variable may
shadow. `satdump`'s `satdump-calibration-constants.patch` does this for `c1`, `c2` and `e_num`,
which libvolk's inline functions name too.

### An imported library that names only its Debug build

The symptom is
`ninja: error: 'build/lib/libfmtd.a', needed by 'kodi-wayland', missing and no known rule to make
it`, in a build configured as Release, after the library's own external project has built
`libfmt.a`.

A find module that creates an imported target sets `IMPORTED_CONFIGURATIONS` once for Release and
again for Debug with `set_target_properties`, which replaces the list instead of adding to it.
Three things follow:

1. The target lists a Debug build alone.
2. CMake can resolve it to the `d`-suffixed archive.
3. The external project, built as Release, never makes that archive.

Kodi's other find modules share the code and still resolve to Release, so only the library the
error names needs the patch.

Ship a `.patch` that appends each configuration with
`set_property(... APPEND PROPERTY IMPORTED_CONFIGURATIONS ...)`. `kodi`'s
`fmt-imported-configs.patch` does this for its internal fmt.

### A stub whose QML target is off with its module

The symptom is `CMake Error ... Argument musesounds_qml is not a target!`, from
`qt_add_qml_module` in another module's `CMakeLists.txt`, after a module was switched off on the
configure line. A stub is a small placeholder built in place of a module that is left out, and
QML is Qt's language for describing a program's interface.

The project's QML option for a module defaults to the module's own option. Switching the module
off therefore switches off the stub's QML target too, while another QML module still names that
target as a dependency.

Switch the QML option back on: the stub then builds its placeholder page under the same target.
`musescore` passes `-D MUE_BUILD_MUSESOUNDS_QML=ON` beside `-D MUE_BUILD_MUSESOUNDS_MODULE=OFF`.

### A project function named like a C library extension

The symptom is `error: call of overloaded 'pow10(long unsigned int)' is ambiguous`, at a call to
a `static` function the file defines itself.

musl's `<math.h>` declares the GNU extension `double pow10(double)` under `_GNU_SOURCE`, and g++
always defines `_GNU_SOURCE`. A file-local function of the same name then overloads it, and an
argument of neither parameter type matches both equally.

Ship a `.patch` that renames the local function. `audacity`'s `beats-formatter-pow10.patch`
renames its `pow10` to `powerOf10`.

### A stub that includes the real module's header

The symptom is `fatal error: vsteffectsmodule.h: No such file or directory`, compiling a file
under `stubs/` after a module was switched off on the configure line.

A project that builds a stub in place of each module it can leave out compiles the stub only in
configurations its own CI never tries. A stub source that includes the real module's header
fails, because only the stub's directory is on its include path.

Ship a `.patch` that includes the stub's own header, which declares the same class. `audacity`'s
`vst-stub-include.patch` does this for the VST stub that `AU_MODULE_EFFECTS_VST=OFF` builds.

### A library member renamed under a consumer

The symptom is `'struct <type>' has no member named '<old_name>'; did you mean '<newName>'?`,
from a program built against a library port newer than the release it was written for.

The library renamed the member and kept its meaning. Ship a `.patch` that uses the new name.
Moving the library back would break its other consumers. sgp4 3.0 renamed
`CoordTopocentric::range_rate` to `rangeRate`, and `sdrangel`'s `sgp4-range-rate.patch` follows it.

### A library member whose type changed

The symptom is `incompatible types in assignment of 'char*' to 'char [256]'`, from a program
assigning to a structure member of a library port newer than the release it was written for.

The library made the member a fixed array the caller writes into, where it was a pointer the
caller allocated. Ship a `.patch` that copies into the array, bounded by its size. x265's
`param.rc.statFileName` is such an array, and `avidemux`'s `x265-stat-filename.patch` writes the
two-pass log name into it with `snprintf`.

### An OpenSSL structure read field by field

The symptom is `error: invalid use of incomplete type 'const ASN1_GENERALIZEDTIME'` (or
`ASN1_STRING`, `ASN1_TIME`, `ASN1_INTEGER`), with a note pointing at `struct asn1_string_st` in
OpenSSL's headers.

The `openssl` port is OpenSSL 4, whose `ASN1_STRING` is opaque: a program cannot read its fields
directly. Code reads it through `ASN1_STRING_type()`, `ASN1_STRING_length()` and
`ASN1_STRING_get0_data()`, which every OpenSSL since 1.1.0 has.

Look for the upstream commit that adapts the project to OpenSSL 4 and ship it as a `.patch`;
`dcmtk`'s `openssl4.patch` is the example. A program that must stay on OpenSSL 3 links the
`openssl3` slot instead (see [A second version beside the first](writing-ports.md#a-second-version-beside-the-first)).

### An upstream `-Werror`

The build fails on a warning you have never seen upstream report. `-Werror` is the compiler flag
that turns every warning into an error.

An upstream `-Werror` is a promise about upstream's compiler and C library, not about these. A
compiler newer than the one upstream tested, or musl's headers in place of glibc's, produces
warnings upstream has never seen.

Turn `-Werror` off. The way to do it depends on the build system:

- `-Wno-error` in `CFLAGS`.
- `--disable-werror` for a configure script that offers it.
- `-Dwerror=false` for meson.
- `CMAKE_<LANG>_FLAGS_RELEASE` for a CMake project that appends `-Werror` to `CMAKE_<LANG>_FLAGS`
  after the environment's flags. The per-configuration variable comes last on the compiler line,
  as the `stlink` and `wsjtx` ports set it.
- The variable a makefile appends after its own `-Werror`, where it replaces `CFLAGS` wholesale:
  `EXTRA_OPTFLAGS=-Wno-error` for edk2's BaseTools, as the `qemu` port sets.

Where no variable reaches the flags, a patch that appends `-Wno-error` after upstream's `-Werror`
is the smallest change. The `qemu` port's `edk2-gcc-no-werror.patch` does that for edk2's
firmware.

Turning `-Werror` off keeps every warning printed and stops upstream deciding which of them ends
the build. Chasing them one suppression at a time costs a rebuild per diagnostic.

### Compiler flags passed as make arguments

The symptom is an undeclared constant, or a size mismatch, that reads like a missing header.

A variable on the make command line overrides both the environment and the makefile's own
assignment, including its appending form. That is the wrong precedence for compiler flags, because
a makefile's own flags are its configuration: architecture width, installation paths, feature
constants.

Export the flags instead of passing them as a make argument. A makefile that appends then appends
to yours. One that assigns has already discarded the environment and needs nothing from it.

### A library dropped by `--as-needed`

The symptom is `undefined reference to` a symbol whose library is on the link line. It can also
be a program that links and then runs without a codec, driver or plugin that registers itself
from a library's constructor, the code a library runs when it is loaded.

`LDFLAGS` from `20_selfhost` on carries `-Wl,--as-needed`, so the linker records a library only
when an object before it on the command line uses one of its symbols. Two things go wrong:

- A makefile that names `-lfoo` ahead of the objects loses the library.
- A library the program needs only for what its constructor does is dropped as unused.

Where the build system lets you, move the library after the objects. Otherwise turn the option
off for the port:

```sh
export LDFLAGS="$LDFLAGS -Wl,--no-as-needed"
```

### A guessed virtual call into a class the library never compiles

The symptom is `<library>.so: undefined reference to 'vtable for <Class>'`, with a method of the
same class beside it. It appears when a program links against a shared library the port has just
built, and `<Class>` is declared in a header the library includes but defined in a source file it
does not compile. A vtable is the table a C++ compiler writes for a class with virtual methods,
so a call can find the right implementation while the program runs.

At `-O2` GCC devirtualises speculatively. A virtual call through a base pointer gets an inline
guess at the one implementation the translation unit can see, and the guess references that
class's vtable and methods. A header that declares a class for code the library leaves out still
makes it the only candidate, so the library is linked with a reference nobody defines.

`afflib`'s LZMA glue includes 7-Zip's `FileStreams.h` for its in-memory streams and compiles none
of the file streams it declares. Turn the guess off for the port:

```sh
export CXXFLAGS="$CXXFLAGS -fno-devirtualize-speculatively"
```

### A plugin that needs lazy binding

The symptom is `Error relocating <library>: <symbol>: symbol not found`, from a program opening a
plugin with `dlopen`, where the symbol is defined by another plugin or library the program opens
later. `dlopen` is the C library call that loads a shared library into a running program.

musl defers an unresolved symbol in a library opened with `RTLD_LAZY`, and binds it once a later
library supplies it. It does so only when the library was not linked with `-z now`, which
`LDFLAGS` from `20_selfhost` on passes. Link that port's plugins lazily:

```sh
export LDFLAGS="$LDFLAGS -Wl,-z,lazy"
```

### A backtick inside double quotes

The symptom is `No rule to make target`, printed from the middle of an unrelated step.

An `echo` that tells somebody to run a command, written with backticks inside a double-quoted
string, does not print that instruction: the shell runs it. Quote a command a diagnostic names with
single quotes.

Preflight checks every `echo` in the build system's own scripts under `script/`. In a port's
`build.sh`, the rule is yours to keep.

### A parallel install race

The symptom is `No rule to make target '\'`, naming an object that compiled a moment earlier,
during `make install`.

Every phase exports `MAKEFLAGS=-j$KDOS_JOBS`, from `script/env/common.env`, so the install runs in
parallel as well as the build. A project whose install targets regenerate their own dependency
files races itself. A half-written `.dep` file ends on a bare line continuation, and make reads
the backslash as a target.

Use `make -j1 … install` for that project, as the `libburn`, `libisofs`, `xfsprogs` and several
other ports do. A `-j` on the command line overrides the one in `MAKEFLAGS`. Only that invocation
is serialised, and the compile keeps its parallelism.

Because this is a race, it can pass on one run and fail on the next. A recipe that has built
before is not evidence against it.

### A compiler that was OOM-killed

The symptom is `c++: fatal error: Killed signal terminated program cc1plus`, or a compile or link
step that ends with no diagnostic at all, in a large C++ port such as WebKit, QtWebEngine, LLVM or
a browser. OOM means out of memory: when the machine runs out, the kernel's OOM killer picks a
process and ends it. `dmesg` on the host names the process the kernel's OOM killer chose.

Every phase runs `KDOS_JOBS` jobs at once, and a heavy C++ translation unit or link can need more
than 2 GiB on its own, which is the budget per job the default job count assumes. Lower the job
count for the build: `make build KDOS_JOBS=6`.

The job count reaches each build tool in its own way:

- It reaches make, `cmake --build` (WebKit and most CMake ports build through it) and cargo
  through the environment.
- It reaches every `ninja` call that names no job count through `script/bin/ninja`, which the
  chroot phases put first on `PATH`.
- It also caps the container's CPUs, which the chroot sees through its read-only cgroup mount. A
  tool that sizes itself from that cap, such as Go, follows it too.
- Under `--port-jobs` it is the size of the jobserver the ports of a level share, so a large port
  left building alone runs that many jobs.

WebKit runs at most four links at once whatever the job count. Its CMake reads
`WEBKIT_NINJA_COMPILE_MAX` and `WEBKIT_NINJA_LINK_MAX` from the environment at configure time to
size its compile and link pools apart from the job count. Since the chroot clears the
environment, only `webkitgtk`'s own `build.sh` can export them.

### A dependency the list happened to satisfy

The symptom is a header that is plainly missing, in a port that has built many times before, on a
fresh build only. `sys/queue.h` is the one to expect on musl.

The port never declared the dependency and was satisfied by whatever else had already pulled it
in. In KDOS `sys/queue.h` (with `sys/tree.h` and `sys/cdefs.h`) comes from `libbsd`, which
`41_system` installs and which ports such as `netcat`, `libtirpc` and `samba` depend on. An
incremental build already has it. On an empty target tree the solver's order decides, and a port
built before its accidental provider fails.

Name the dependency in `depends`. The key exists so that the solver orders the build, and a
dependency that holds only by accident fails the first time the order changes.

A build with `--port-jobs` finds such a port on any tree, since a level builds against the lower
levels only; see
[A port that needs `--port-jobs 1`](#a-port-that-needs---port-jobs-1).

### The time-protocol helper

This entry explains an option the `gstreamer` port passes, for anyone building GStreamer's core
in another recipe.

GStreamer's precision-time-protocol (PTP) helper, `gst-ptp-helper`, is written in Rust, and
GStreamer's `meson.build` compiles it whenever meson finds a Rust compiler. The `gstreamer` port
does not depend on the `rust` port. Without a switch, two things would depend on what else the
target tree happens to hold: whether the helper is built, and whether its Rust build can fail the
port (see
[A dependency the list happened to satisfy](#a-dependency-the-list-happened-to-satisfy)).

The port disables the helper with `-Dptp-helper=disabled` on its `meson setup` line. A recipe
building GStreamer's core elsewhere needs the same option.

### A file that is not UTF-8

This entry covers a `grep` that prints `binary file matches`, or a tool that rejects a byte in
the text it reads. Both depend on the locale, the setting that tells a program which language
and character encoding to use.

**In the chroot phases.** These phases export `LANG` and `LC_ALL` as `C.UTF-8`
(`script/env/chroot.env`), which musl provides with no locale files installed. With that
setting Qt's tools, Sphinx and GHC's Hadrian read non-ASCII text in the locale's encoding without
failing.

Under it GNU `grep` treats a file holding bytes that are not valid UTF-8, a Latin-1 header or a
binary, as binary data. A match prints `binary file matches` instead of the line. A configure
script that extracts a version with `grep` gets nothing and fails later on an empty value.

Run that one command under `LC_ALL=C`, which reads every byte as a character. Reproducibility
does not depend on the choice: musl collates every locale byte by byte and formats dates in
`C.UTF-8` exactly as in `C`.

**In the host phases.** `00_cross` and `10_bootstrap` keep `common.env`'s `LC_ALL=C`, whose
character set under musl is ASCII. A tool there that decodes text in the locale's encoding rejects
any byte over 127, with `invalid or incomplete multibyte or wide character` or
`hGetContents: invalid argument`. Run that one command under `LC_ALL=C.UTF-8`.

### An empty submodule in a release archive

The symptom is a directory the build expects that exists and is empty.

A git submodule is another repository that a project includes at a fixed path. A forge is a
code-hosting site, and its generated release archive carries a submodule's directory empty,
because the archive is made from the repository without recursing into submodules.

Add the submodule as a second `source` extracted where the build looks, or make it a port.

### Source URLs and archive layouts

This entry collects the ways a source's address or its archive can surprise you. They rarely fail
a build outright, but each can cost a fetch or an unpack round trip:

- A project's usual mirror can be stale while its real releases are elsewhere.
- Forge projects split between release assets and generated archives, at different URL shapes.
  Some forges' release download paths serve only files attached by hand; use the archive path
  instead.
- Some source hosts rate-limit archive generation, and some block automated fetching entirely, so
  a version cannot be checked from a script.
- The top-level directory in an archive varies. `kpkg` strips one path component from the first
  source, so an archive with no wrapping directory, or one whose members are written `./dir/…`,
  lands in the wrong place. Verify with `tar -tf`, which lists an archive's contents, when the
  build reports the source is not where it should be. Preflight checks both shapes.

## KDE Frameworks, Plasma and Gear

The failures in this section come from KDE's own modules: its libraries, the
[Plasma](../06-reference/glossary.md#plasma) desktop and its applications.

KDE's modules are built with CMake and KDE's Extra CMake Modules (ECM), against Qt 6. They arrive
in three release sets:

- KDE Frameworks, on the `kf6` shelf.
- The Plasma modules.
- KDE Gear.

Most of their failures here are the general CMake ones above. The entries below are the ones that
come from KDE itself, or from building it on musl without systemd.

### A KDE family at two releases

This entry covers a preflight failure that reads:

```text
  release set                                                FAIL
      plasma is more than one release: …
```

Each family is released as one set and tested as one:

- Plasma's modules require each other at their own version.
- A Gear application is tested against the Gear libraries of its release.
- The Frameworks share one ABI per release. An ABI, or application binary interface, is the
  compiled-level contract between a library and the programs built against it.

Preflight reads every recipe's source and refuses a tree in which one family has ports at two
releases, naming them. It decides which family a port belongs to in one of three ways:

- By the directory its tarball comes from on `download.kde.org` (`stable/frameworks`,
  `stable/plasma` or `stable/release-service`).
- By `group = plasma` or `group = gear` when it comes from elsewhere.
- Every port on the `kf6` shelf is a Framework.

A respin (`6.8.2.1`) is part of the release it fixes.

Bump the whole family in one change; [Developing](developing.md#rebuilding-one-thing) says which
phases a bump rebuilds.

### A Frameworks version the configure refuses

This entry covers a configure that stops with a message like this one:

```text
Could not find a configuration file for package "KF6Config" that is compatible with requested
version "6.31.0".
  The following configuration files were considered but not accepted:
    /usr/lib/cmake/KF6Config/KF6ConfigConfig.cmake, version: 6.30.0
```

A Plasma or Gear module asks for at least the Frameworks release it was made against, and the
tree holds an older one. There are two ways to get there:

- **The module was bumped ahead of its Frameworks.** Preflight's release-set check catches this
  before a build.
- **The Frameworks were bumped in the recipes and not yet rebuilt.** Build the Frameworks first,
  which the phase order does by itself when the build runs from `41_system`.

`extra-cmake-modules` is a Framework too, in `41_system`, and an older ECM fails the same way with
`ECM` as the package.

### A QML module missing at run time

The symptom is this line, printed by a KDE program as it starts:

```text
module "org.kde.kirigami" is not installed
```

The same module is named at the end of the program's configure, in the feature summary:

```text
-- The following RUNTIME packages have not been found:
 * org.kde.kirigami-QMLModule, QML module 'org.kde.kirigami' is a runtime dependency.
```

A KDE program's interface is QML, and it imports QML modules other ports install. CMake looks for
them only to report them. A missing one never stops the build, and the program then fails, or
draws an empty window, when it runs.

To fix it:

1. Read the runtime section of the feature summary in the port's log.
2. Find the port that installs each module the summary names (`ls
   build/fs/usr/lib/qt6/qml/org/kde/` shows what is installed).
3. Put it in the recipe's `depends`.

A module the session provides, such as one of Plasma's, comes from the session at run time. A
port in `40_lang` to `44_apps` never names a `50_desktop` port to get one; the port's `kfs.md` says
so instead. The same holds for a D-Bus service a program talks to.

### A generated Wayland header missing in a parallel build

The symptom is a compile that cannot find a header the build itself writes:

```text
fatal error: qwayland-plasma-shell.h: No such file or directory
```

A target uses a header another target generates, and the project records no dependency between
the two, so a parallel build can compile the user first. In `plasma-workspace` the two headers are
generated for `plasmashell_osd` and included by `plasmashell`.

Build the generating targets before the rest, with build commands rather than a source edit. The
first command builds the two headers, and the second builds everything else:

```sh
cmake --build build --target shell/qwayland-plasma-shell.h shell/wayland-plasma-shell-client-protocol.h
cmake --build build
```

The same shape fixes any module that fails this way: name the generated files as targets first.

### Systemd user units refused by the lint

This entry covers a package the lint refuses with a line like this one:

```text
ERROR: lint: usr/lib/systemd/user/plasma-kwin_wayland.service: outside the layout: KDOS runs no systemd units
```

Most Plasma modules, and many Frameworks and Gear modules, install systemd user units for
`systemd --user` to start the session with. A unit is a file that tells systemd what to start
and when. KDOS has no systemd, so the package lint refuses anything under `usr/lib/systemd` or
`lib/systemd`. Remove the directory at the end of `build.sh`:

```sh
rm -rf "$PKG/usr/lib/systemd"
```

The session starts each program through its XDG autostart entry instead. `startplasma-wayland` is
told there is no systemd through `startkderc` (`[General]
systemdBoot=false`, in `/usr/share/kdos/xdg`), which preflight checks.

The lint refuses `etc/X11` and `etc/grub.d` the same way: KDOS has no X server configuration and
boots with Limine.

### The locale generator on musl

This entry explains the two flags and two patches the `plasma-workspace` recipe carries for the
Region & Language settings page. Each one answers a difference between glibc's locales and
musl's.

**The generator.** `plasma-workspace` builds by default a polkit helper the Region & Language page
runs to add a locale to `/etc/locale.gen` and run `locale-gen`. musl has neither file nor tool;
its locales are the files `musl-locales` installs. Without `-D GLIBC_LOCALE_GEN=OFF` the page
offers an action that fails, and the configure requires polkit-qt6 for it.

**The locale definitions.** The page also looks for locale definitions in
`/usr/share/i18n/locales`, where musl-locales has none. The recipe's `locales.patch` points it at
`/usr/share/i18n/locales/musl`. Without the patch the page says it could not find the system's
locales.

**The format list.** With `GLIBC_LOCALE` on, the default, the page offers formats only for the
regions that directory has a file for, and its "ISO C Standard" row shows another locale. The
recipe passes `-D GLIBC_LOCALE=OFF`.

**The Apply button.** With no generator, an Apply shows a red "generate locales" error that
`region-no-generation.patch` removes.

### A recipe that names too many dependencies

This entry covers a recipe refused with:

```text
<port>: depends names 129 ports; the limit is 128
```

`kpkg` reads at most `KP_MAX_DEPS` names from a `depends =` line, 128. It refuses a recipe that
names more rather than build with part of its closure, the full set of ports the recipe needs
directly and through its dependencies. Preflight refuses it before a build starts.

A list that long is a [meta port](writing-ports.md#a-meta-port)'s. A meta port installs no file
and only names other ports in `depends`, so installing it installs everything it names. Split
it, the way the `kde-gear-*` sets split KDE Gear, and name the parts from one meta above them.

### A Gear application no meta names

This entry covers a preflight failure that reads:

```text
  gear metas                                                 FAIL
      <port> is a Gear application no kde-gear-* meta names
```

Every Gear application nothing else depends on is named by exactly one `kde-gear-*` meta port, so
`kpkg install kde-gear` gives a machine all of Gear. The rule has three parts:

- A new Gear application goes into the meta of its kind in the same change that adds its recipe.
- One named by two metas fails too, as named by both.
- A Gear library is not named by any: it arrives through an application's closure.

### KDOS code that links a toolkit its area does not allow

This entry covers a preflight failure that reads:

```text
  KDOS ELF links                                             FAIL
      kdos-tools: /usr/local/bin/kdos links libQt6Core.so.6; only src/desktop code that is neither
      set-id, in sbin nor started by rcS may (src/system)
```

A toolkit is a library for drawing windows and controls, such as Qt or GTK. ELF is the file
format of Linux programs and shared libraries. Preflight reads every ELF file a port under `src/`
installs, and each library it links one level down. Two rules apply:

- Code under `src/desktop` may link Qt 6, KDE Frameworks 6 and the Plasma libraries, and nothing
  else of a toolkit: no GTK, no Qt 5, no Xlib.
- Code under `src/system`, `src/daemons`, `src/art` and `src/devtools`, and any set-id program,
  anything under `sbin` and any program `rcS` starts, links no toolkit at all. A set-id program
  is one that runs with its owner's or group's rights and not the rights of the user who starts
  it.

Move the code that needs Qt into a `src/desktop` port. Then have the program under the stricter
area talk to it, over D-Bus or a command line; see
[The security model](../03-architecture/security-model.md).

### A Discover plugin built against another Discover

This entry covers a `kdos-discover` configure that stops with:

```text
kdos-discover is written against discover 6.8.4; /usr/include/discover/DiscoverConfig.h is discover '6.8.5'.
```

[Discover](../06-reference/glossary.md#discover) is KDE's software centre, and `kdos-discover`
holds its KDOS backend and the tray notifier for system updates, both built as Discover plugins.

Discover's plugin interfaces carry its full version in their identifiers, and its loader skips a
plugin built for any other release without a message. `kdos-discover` therefore configures only
against the exact Discover its `CMakeLists.txt` names.

After a Plasma bump, test the backend and the notifier against the new Discover, then change
`KDOS_DISCOVER_VERSION`.

The `discover` recipe installs `libdiscover`'s headers under `/usr/include/discover` for the same
reason; upstream installs none.

## When the failure is not here

Use this list when no entry above matches your message. Work through these in order:

1. **The failing step's log**, under `build/logs/<phase>/`, read upward from the end.
2. **The port's own `config.log`**, if a configuration script failed, in its work directory
   under `build/fs/var/cache/kpkg/work/<name>/`. The failing test program is the error.
3. **`testing/preflight.sh`**, which catches wiring failures in a few minutes. These are whole
   classes of failure that never reach a compiler. Among other things it checks:
   - that every source a recipe declares is hashed (and lists the ones not fetched yet),
   - that every source file in one of KDOS's own ports is compiled by its recipe,
   - that every meson option exists,
   - that every dependency resolves.
4. **Whether the source was fetched at all.** The build has no network, so a declared source that
   `make fetch` did not put beside its recipe can only fail at the unpack. `make fetch-check` says
   which.
5. **Whether the target tree is ahead of the phase you are running.** See
   [Re-running an early phase on a later tree](#re-running-an-early-phase-on-a-later-tree).

## See also

- [Writing ports](writing-ports.md): the recipe format, the canonical build shapes, vendoring and
  publishing sources
- [The build system](build-system.md): phases, the chroot, step logs, snapshots and narrowed plans
- [Developing](developing.md): where sources come from, the make targets and the fast loops
- [Testing](testing.md): everything preflight checks before a build starts
- [How KDOS is built](how-kdos-is-built.md): the build from `git clone` to a bootable ISO, as one
  story
- [The ports catalogue](../06-reference/ports-catalogue.md): every port by shelf, with the phase
  that builds it

<!-- book-nav -->
---

*Part V — Building and developing, chapter 34.* Previous: [33. Writing ports](writing-ports.md) · [Contents](../README.md) · Next: [35. The C libraries](c-libraries.md)
