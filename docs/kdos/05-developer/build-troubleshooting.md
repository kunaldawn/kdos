# Build troubleshooting

This chapter is for when a fetch, a build or a push of this repository has failed. Find your message in
the [symptom index](#symptom-index): each entry gives the cause and the fix. Many messages blame
something other than what is wrong.

[Developing](developing.md) says how to run a build, [Writing ports](writing-ports.md) what a recipe
looks like, and [The build system](build-system.md) what the phases and the chroot are.

## Reading a failure

Every step of a build writes its output to its own log:

```text
build/logs/<phase>/<NNNN>_<name>.log
build/logs/10_bootstrap/0000_file_system.sh.log      a script
build/logs/42_graphics/0123_mesa.install.log         a port
build/logs/42_graphics/<NNNN>_L<n>.commit.log        the install of a finished level, under --port-jobs
```

When a step fails, `O` opens its log, `C` copies the log's path, and `R` runs the phase again once you
have made the fix. Read the log upward from the end: the last line is usually not the error.

Three more files are in `build/logs/`: `snapshots.log` has the notices the build showed, `chroot.log` the
warnings about entering the chroot, and `<phase>/expansion.log` says why a phase's package list did not
resolve.

**The unpacked source stays.** After a port fails, its work directory is
`build/fs/var/cache/kpkg/work/<name>/<name>-<version>/`. A configure script's `config.log` is there, with
the real error beside the failing test program. Root owns the tree, so read it from a container or with
`sudo`. It is kept until the port is built again or `70_image` cleans up.

**Two checks need no build** and find many failures first:

```sh
testing/preflight.sh     # the wiring; two to three minutes, and best after make fetch
make fetch-check         # offline: every archived source present, with its recorded hash
```

To find where a port is, run `ls -d ports/core/*/<port>`.

## Symptom index

`<file>`, `<port>` and the like stand for the names in your message.

| What you see | Section |
|---|---|
| `Source not found: <file>` | [A source that was never fetched](#a-source-that-was-never-fetched) |
| `sha256 MISMATCH for <file>` | [A downloaded source that fails its hash](#a-downloaded-source-that-fails-its-hash) |
| `No sha256 for <file> in the recipe`; preflight: `declares <file>, which is neither in the port directory nor hashed` or `ships <file> with no sha256 line` | [A source with no hash](#a-source-with-no-hash) |
| Preflight: `first bytes are none of gzip, bzip2, xz, …`, or `as an empty file` | [An error page saved as a tarball](#an-error-page-saved-as-a-tarball) |
| Preflight: `recipe-hashed archives are tracked by git`; or `make fetch-check` counts too few sources | [Sources still in the git index](#sources-still-in-the-git-index) |
| `sha256 MISMATCH for the generated <name>-vendor-<version>.tar.xz` | [A sha256 mismatch on a vendor bundle](#a-sha256-mismatch-on-a-vendor-bundle) |
| `cannot generate <bundle> without its source`, `no container engine`, `failed to build the recipe reader` or `--tree never generates` | [A vendor bundle that cannot be generated](#a-vendor-bundle-that-cannot-be-generated) |
| `pre-push: the ports layout is broken` | [Pre-push refused: the ports layout](#pre-push-refused-the-ports-layout) |
| `a new or changed patch has no Subject: header`, or `has no Subject: line before its first diff` | [A patch with no Subject line](#a-patch-with-no-subject-line) |
| `pre-push: the books or README.md do not match the tree`, or `STAMP … is stale` | [The books do not match the tree](#the-books-do-not-match-the-tree) |
| `pre-push: these sources are named by a recipe but not in the archive` | [Pre-push refused: an unpublished source](#pre-push-refused-an-unpublished-source) |
| `shelf <shelf> has no volume` | [A shelf with no volume](#a-shelf-with-no-volume) |
| `Failed to download` for every file, `is in no cache, and the archive is off`, or `cannot reach the source archive` | [Fetch cannot reach the archive](#fetch-cannot-reach-the-archive) |
| `package resolution failed - see …/expansion.log` | [A package list that does not resolve](#a-package-list-that-does-not-resolve) |
| `port <name> is filed twice`, or `is in two places` | [A port filed twice](#a-port-filed-twice) |
| Preflight: `phase closure` fails | [A phase that installs a port it does not name](#a-phase-that-installs-a-port-it-does-not-name) |
| `kdosbuild: <phase> has both packages.txt and packages.d/`, `holds no *.txt`, or `no phase under script/phases/` | [A phase the orchestrator will not run](#a-phase-the-orchestrator-will-not-run) |
| The startup picker offers only *start fresh* on a tree with snapshots | [Snapshots the orchestrator does not see](#snapshots-the-orchestrator-does-not-see) |
| `kdos.iso is open by another process` | [The ISO is in use](#the-iso-is-in-use) |
| `builds a release, and a release build keeps its packages` | [A release build without its binhost](#a-release-build-without-its-binhost) |
| `snapshot <phase> FAILED: …`, `a restore of <phase> never finished`, `refusing to remove <path>`, or `the snapshot of <phase> is unusable` | [A snapshot the orchestrator refuses](#a-snapshot-the-orchestrator-refuses) |
| A port you changed is marked `installed`, or `Skipping <port> (already installed)` | [A recipe change that did not rebuild its port](#a-recipe-change-that-did-not-rebuild-its-port) |
| A variable given to `make build` has no effect in a chroot phase | [A variable that does not reach the chroot](#a-variable-that-does-not-reach-the-chroot) |
| You suspect a stale object in a CMake port | [A compiler cache under suspicion](#a-compiler-cache-under-suspicion) |
| `Reusing <port> from the store` | [A port that came from the package store](#a-port-that-came-from-the-package-store) |
| `Removing orphan` for a file another package lists, then `not found` on that tool | [A package manager older than its source](#a-package-manager-older-than-its-source) |
| A failure only under `--port-jobs`, `took paths from <port>`, or `its kpkg has no --build-only` | [A port that needs `--port-jobs 1`](#a-port-that-needs---port-jobs-1) |
| `internal error: invalid --jobserver-auth string` | [A make older than the jobserver](#a-make-older-than-the-jobserver) |
| `10_bootstrap` installs early builds over a later tree | [Re-running an early phase on a later tree](#re-running-an-early-phase-on-a-later-tree) |
| A `ports/` command does not start after you ran it in a container | [Helpers compiled against the other C library](#helpers-compiled-against-the-other-c-library) |
| `Dynamic loading not supported` from a Rust crate, or undefined references into a `.a` | [Rust with a binding generator](#rust-with-a-binding-generator) |
| `'cstddef' file not found` from clang or bindgen | [An LLVM that guessed its triple](#an-llvm-that-guessed-its-triple) |
| `'+amx-tf32' is not a recognized feature` from rustc | [A Rust release older than the system LLVM](#a-rust-release-older-than-the-system-llvm) |
| `rustc <version> is not supported by the following packages` | [A crate newer than the toolchain](#a-crate-newer-than-the-toolchain) |
| `no matching package named …`, or `attempting to make an HTTP request, but --offline was specified` | [A vendor bundle in the wrong place](#a-vendor-bundle-in-the-wrong-place) |
| CMake compiled from source during a download | [A Python backend resolving a system tool](#a-python-backend-resolving-a-system-tool) |
| `unknown type name 'bool'` while building libgcc | [A language standard reaching the compiler's own runtime](#a-language-standard-reaching-the-compilers-own-runtime) |
| `'fenv_t' has not been declared`, then `Cannot compile std module`, in `10_bootstrap` | [The installed C++ headers shadowing the ones being built](#the-installed-c-headers-shadowing-the-ones-being-built) |
| `undefined reference to libintl_gettext` | [Gettext on musl](#gettext-on-musl) |
| `checking if libtool supports shared libraries... no` | [A libtool 1.x package on musl](#a-libtool-1x-package-on-musl) |
| `sem_clockwait`, `canonicalize_file_name`, `strerror_r`, `stat64` or `execinfo.h` missing, or `segfault at 28 … in libc.so` | [A glibc-only call on musl](#a-glibc-only-call-on-musl) |
| `'TCGETS2' undeclared` | [A kernel ioctl request missing on musl](#a-kernel-ioctl-request-missing-on-musl) |
| `cannot convert 'std::nullptr_t' to '<integer type>'` | [`NULL` used as an integer](#null-used-as-an-integer) |
| `Error loading shared library` for a file beside the one that needs it | [A private library loaded by full path, then not found](#a-private-library-loaded-by-full-path-then-not-found) |
| A wide-character curses function as an implicit declaration | [The wide curses API](#the-wide-curses-api) |
| `ubrk_*` missing at link | [An ICU component not propagated](#an-icu-component-not-propagated) |
| `cp: not writing through dangling symlink` | [A link at a copy's destination](#a-link-at-a-copys-destination) |
| `lint: <path>: mode 0600: not readable by users`, or `a program with no x bit` | [A file installed unreadable](#a-file-installed-unreadable) |
| A test expects `FOO=a b` and gets `FOO='a b'` | [Quoted `env` output](#quoted-env-output) |
| `the staged tree failed <N> lint check(s)` | [A package the lint refuses](#a-package-the-lint-refuses) |
| `Could not resolve host`, `is the internet available?`, `cannot compute hash on failed download`, or a clone during the build | [A build that reaches the network](#a-build-that-reaches-the-network) |
| `Unknown options: …` from meson | [An unknown meson option](#an-unknown-meson-option) |
| A meson value that `is not one of the choices` | [A meson feature given a boolean](#a-meson-feature-given-a-boolean) |
| `Error loading shared library` after a meson install | [A missing meson prefix or library directory](#a-missing-meson-prefix-or-library-directory) |
| `cannot mix girepository 1.0 … and 2.0` | [Two introspection runtimes in one process](#two-introspection-runtimes-in-one-process) |
| `Compatibility with CMake < 3.5 has been removed` | [An old CMake policy floor](#an-old-cmake-policy-floor) |
| `Policy CMP0026 may not be set to OLD behavior` | [A policy set to its removed behaviour](#a-policy-set-to-its-removed-behaviour) |
| `Unsupported class file major version 69` | [A JVM tool older than the JDK](#a-jvm-tool-older-than-the-jdk) |
| `too few arguments to function 'GifFileType* DGifOpen…'` | [A version test that excludes a newer major release](#a-version-test-that-excludes-a-newer-major-release) |
| `find_package called with invalid argument "1"`, or `requested version "1"` | [A requirement a find module misreads](#a-requirement-a-find-module-misreads) |
| `Missing Qt6::GuiPrivate` | [A Qt private module not loaded](#a-qt-private-module-not-loaded) |
| Preflight: `Qt set` fails | [The Qt 6 set at two releases](#the-qt-6-set-at-two-releases) |
| `Eigen3 library NOT FOUND`, or `Eigen requires at least c++14` | [Eigen without its legacy variables](#eigen-without-its-legacy-variables) |
| `glib.h: No such file or directory` in one plugin | [A plugin built with no compiler flags](#a-plugin-built-with-no-compiler-flags) |
| `no member named 'setCodec'`, or `'QRegExp' was not declared` | [A Qt 5 program built against Qt 6](#a-qt-5-program-built-against-qt-6) |
| `qt6_wrap_cpp: TARGET parameter is empty` | [A source file in a moc list](#a-source-file-in-a-moc-list) |
| `Qt requires a C++17 compiler`, with two `-std=` flags | [An older standard after CMake's](#an-older-standard-after-cmakes) |
| `cairo.h: No such file or directory` from `FL/Fl_Cairo.H` | [FLTK's headers needing Cairo's](#fltks-headers-needing-cairos) |
| `unsupported Lua version` from sol2 | [A bundled header shadowed by the system's](#a-bundled-header-shadowed-by-the-systems) |
| An option had no effect, with a warning about unused variables | [A misspelt CMake option](#a-misspelt-cmake-option) |
| Static links fail on unwinder symbols | [A CMake file with no project declaration](#a-cmake-file-with-no-project-declaration) |
| `Installing:` a library under `/var/cache/kpkg/work/…` | [A library installed into the source tree](#a-library-installed-into-the-source-tree) |
| `cp: -r not specified; omitting directory` | [Go building into its own directory](#go-building-into-its-own-directory) |
| `C compiler cannot create executables` | [`C compiler cannot create executables`](#c-compiler-cannot-create-executables), then [A configuration script preferring another compiler](#a-configuration-script-preferring-another-compiler) |
| A failure in a tool the port does not name, such as `inkscape` | [An optional tool found in the tree](#an-optional-tool-found-in-the-tree) |
| `Missing parentheses in call to 'print'`, or `python2: command not found` | [A build calling `python`](#a-build-calling-python) |
| `g++ -std=gnu++11` on every line, then a missing C++17 feature | [Autoconf lowering the C++ standard](#autoconf-lowering-the-c-standard) |
| `invalid conversion from 'const char8_t*'` | [`u8` literals under C++20](#u8-literals-under-c20) |
| `error: incompatible pointer types` | [Newer-compiler diagnostics as errors](#newer-compiler-diagnostics-as-errors) |
| `operand type mismatch for 'shr'` from `lto-wrapper` | [A shift count out of range in inline assembly](#a-shift-count-out-of-range-in-inline-assembly) |
| `implicit declaration of function 'strdup'` with `-std=c99` | [A POSIX function hidden by a strict C standard](#a-posix-function-hidden-by-a-strict-c-standard) |
| `switch -std=c++11 in g++ ... no`, `g++ supports C++20... no`, or `'-std=gnu11' is valid for C/ObjC but not for C++` | [C flags handed to the C++ compiler](#c-flags-handed-to-the-c-compiler) |
| `unknown type name 'bool'` in a port's own source | [A source written for C23](#a-source-written-for-c23) |
| `'int64_t' was not declared`, with a note naming `<cstdint>` | [A standard header the source never includes](#a-standard-header-the-source-never-includes) |
| `expected unqualified-id before numeric constant` in a library header | [A project macro that breaks a library header](#a-project-macro-that-breaks-a-library-header) |
| `lib<name>d.a … missing and no known rule to make it` in a Release build | [An imported library that names only its Debug build](#an-imported-library-that-names-only-its-debug-build) |
| `<module>_qml is not a target!` | [A stub whose QML target is off with its module](#a-stub-whose-qml-target-is-off-with-its-module) |
| `call of overloaded 'pow10(...)' is ambiguous` | [A project function named like a C library extension](#a-project-function-named-like-a-c-library-extension) |
| `<module>.h: No such file or directory` under `stubs/` | [A stub that includes the real module's header](#a-stub-that-includes-the-real-modules-header) |
| `has no member named '<old>'; did you mean '<new>'?` | [A library member renamed under a consumer](#a-library-member-renamed-under-a-consumer) |
| `incompatible types in assignment of 'char*' to 'char [N]'` | [A library member whose type changed](#a-library-member-whose-type-changed) |
| `incomplete type 'const ASN1_GENERALIZEDTIME'` | [An OpenSSL structure read field by field](#an-openssl-structure-read-field-by-field) |
| A warning made fatal | [An upstream `-Werror`](#an-upstream--werror) |
| An undeclared constant that reads like a missing header | [Compiler flags passed as make arguments](#compiler-flags-passed-as-make-arguments) |
| `undefined reference to` a symbol of a library on the link line, or a codec missing at run time | [A library dropped by `--as-needed`](#a-library-dropped-by---as-needed) |
| `undefined reference to 'vtable for <Class>'` in a library the port built | [A guessed virtual call into a class the library never compiles](#a-guessed-virtual-call-into-a-class-the-library-never-compiles) |
| `Error relocating <library>: <symbol>: symbol not found` | [A plugin that needs lazy binding](#a-plugin-that-needs-lazy-binding) |
| `No rule to make target` in an unrelated step | [A backtick inside double quotes](#a-backtick-inside-double-quotes) |
| `No rule to make target '\'` during an install | [A parallel install race](#a-parallel-install-race) |
| `Killed signal terminated program cc1plus` | [A compiler that was OOM-killed](#a-compiler-that-was-oom-killed) |
| `sys/queue.h` or another header missing on a fresh build only | [A dependency the list happened to satisfy](#a-dependency-the-list-happened-to-satisfy) |
| GStreamer fails in `gst-ptp-helper` | [The time-protocol helper](#the-time-protocol-helper) |
| `binary file matches`, or `invalid or incomplete multibyte or wide character` | [A file that is not UTF-8](#a-file-that-is-not-utf-8) |
| A submodule directory present but empty | [An empty submodule in a release archive](#an-empty-submodule-in-a-release-archive) |
| An archive that is not there, or unpacks oddly | [Source URLs and archive layouts](#source-urls-and-archive-layouts) |
| Preflight: `release set` fails, `<family> is more than one release` | [A KDE family at two releases](#a-kde-family-at-two-releases) |
| `package "KF6<Name>" that is compatible with requested version` | [A Frameworks version the configure refuses](#a-frameworks-version-the-configure-refuses) |
| `module "org.kde.<name>" is not installed` | [A QML module missing at run time](#a-qml-module-missing-at-run-time) |
| `qwayland-<name>.h: No such file or directory` | [A generated Wayland header missing in a parallel build](#a-generated-wayland-header-missing-in-a-parallel-build) |
| `lint: usr/lib/systemd/…: outside the layout` | [Systemd user units refused by the lint](#systemd-user-units-refused-by-the-lint) |
| A Region & Language action fails, or a configure wants polkit-qt6 | [The locale generator on musl](#the-locale-generator-on-musl) |
| `depends names <N> ports; the limit is 128` | [A recipe that names too many dependencies](#a-recipe-that-names-too-many-dependencies) |
| Preflight: `gear metas` fails | [A Gear application no meta names](#a-gear-application-no-meta-names) |
| Preflight: `KDOS ELF links` fails | [KDOS code that links a toolkit its area does not allow](#kdos-code-that-links-a-toolkit-its-area-does-not-allow) |
| `kdos-discover is written against discover <version>` | [A Discover plugin built against another Discover](#a-discover-plugin-built-against-another-discover) |

## Sources, fetching and publishing

A recipe names each source by its hash. `make fetch` takes the file from the first place that has those
bytes: the port directory, the cache `ports/.srccache`, the KDOS source archive, then the recipe's own
URL. The build itself has no network, so it can only use what is there already. See
[Where sources come from](developing.md#where-sources-come-from).

### A source that was never fetched

Fetch it. This happens in a fresh clone, after you edit a recipe, and after a branch switch:

```sh
make fetch-check             # offline: lists what is missing or wrong
make fetch                   # or, for one port: ports/fetch <port>
```

If the file is there under another name, the recipe expects another: see
[what each source is saved as](writing-ports.md#sources-and-what-each-one-becomes). Preflight reports such
a stray as one `which no 'source =' line resolves to`.

### A downloaded source that fails its hash

Who prints the message decides what to do.

**`ports/fetch`** deletes the file and tries the next place by itself. The port fails only when every
place gave the wrong bytes.

**`kpkg`**, during a build, means the file beside the recipe is not the one the recipe names, usually
because the hash was edited after the fetch. Run `ports/fetch <port>` again.

**When every place disagrees**, upstream has changed the file under the same name. If it was ever
published, the KDOS archive still has the old bytes, so check that you
[can reach it](#fetch-cannot-reach-the-archive). If not, compare the new file with upstream's announcement
or signature before you trust it. Then replace the `sha256 =` line and
[publish](writing-ports.md#publishing-sources) the file.

### A source with no hash

Every source needs a `sha256 = <hash>  <file>` line. The usual cause is a version bump made by hand, with
`ports/update --no-fetch` or as a group, which leaves the old lines in place. Fetch the file and record
its hash:

```sh
ports/fetch <port>
sha256sum ports/core/*/<port>/<file>
```

`KDOS_ALLOW_UNVERIFIED=1` lets one build through while you bring a port up. See
[Checksums](writing-ports.md#checksums) for where it works.

### An error page saved as a tarball

A server answered with an error page or nothing, and somebody recorded the hash of that. Delete the file,
fetch it from a URL that works, and replace the `sha256 =` line with the hash of the real archive.

### Sources still in the git index

`ports/fetch` skips every file git tracks, so a tracked tarball is neither fetched nor checked. Take it
out of the index, which leaves the file on disk, and commit that:

```sh
git rm --cached ports/core/*/<port>/<file>
```

### A vendor bundle that cannot be generated

A [vendor bundle](writing-ports.md#vendoring) is made only when no place has a copy, and making one runs
in a container.

| Message | Fix |
|---|---|
| `cannot generate <bundle> without its source` | The port's own source also failed to download. Fix that first |
| `engine.sh: no container engine` | Install docker or podman. Or set `KDOS_FETCH_HOST=1` to use your own `cargo`, `go`, `npm`, `pip` or `cabal`, at the versions the recipes name |
| `localhost/kdos-sdk:<tag>'s toolchains are not this tree's` | Pin an SDK made from this tree, or set `KDOS_FETCH_BUILDER=debian` |
| `failed to build the recipe reader` | Install a C compiler (`$CC`, by default `cc`). `--check`, `--tree` and `KDOS_FETCH_HOST=1` need one on the host |
| `--tree never generates` | Run that other checkout's own `ports/fetch <port>` |

### A sha256 mismatch on a vendor bundle

The bundle your machine made is not the one the recipe names. The registry moved, a crate was withdrawn,
or a toolchain chose other versions. The new file is deleted.

- **If the bundle was ever published**, the archive has it and nothing should have been generated. Check
  that `KDOS_SOURCES_BASE` is not empty and the archive answers.
- **If it never was**, nobody has those bytes. Put the hash from the `got` line in the recipe, build the
  port, and run `ports/publish <port>`.

### Pre-push refused: the ports layout

Each line names one breach of the layout in the commit you push:

| Line | Fix |
|---|---|
| `not at ports/core/<shelf>/<name>/kpkgbuild` | Move the port there with `git mv`; see [Choosing a shelf](writing-ports.md#choosing-a-shelf) |
| `port <name> is in two places` | Remove or rename one. `src/` counts too |
| `shelf <shelf> is not listed in ports/shelves` | Add a line for it, or move its ports |
| `the name is reserved`, `an id is lowercase letters, digits and -`, or `shares its name with the port` | Rename the shelf |
| `ports/shelves is missing or lists no shelf` | Restore the file |

`KDOS_SKIP_LAYOUT_CHECK=1 git push` skips this check.

### A patch with no Subject line

Add a `Subject:` line that says what the patch changes, above its first `diff`, `---` or `Index:` line.
`patch` ignores it. A bare `[PATCH]` tag does not count, and neither does a line inside the diff. The
form is under [Patches](writing-ports.md#patches).

### The books do not match the tree

The lines above the refusal say which check failed. They read your working copy, so push from a checkout
of what you push.

| Report | Fix |
|---|---|
| A diff of `README.md` | Edit `site/home.md` and run `make site`. `README.md` is generated |
| `STAMP docs/kfs/data/recipes.stamp is stale` | Run `make book-stamp` and commit `docs/kfs/data/recipes.stamp`. Any change to a recipe, a `kfs.md`, a phase list or a file the book shows causes it |
| `BOOKCOUNT` | A version in the ports catalogue is old: run `python3 testing/bookcounts.py --write`. Add a missing row, or correct a count, by hand |
| `INCLUDE`, the pinned lines are elsewhere | Run `python3 testing/kfscheck.py --repin`. Fix a range whose own lines changed by hand |
| `NOTE` | The port needs a [`kfs.md`](writing-ports.md#the-ports-note-kfsmd) |
| `SIDECAR` | A `kfs.md` names a flag `build.sh` does not pass. Correct the note |

The rest are under [kfscheck.py](testing.md#kfscheckpy) and [docscheck.sh](testing.md#docschecksh).

### Pre-push refused: an unpublished source

Your commits name a source the archive does not have, or that the pushed `ports/sources.idx` does not
list. Publish it, commit the index and push again:

```sh
ports/publish <port> && git commit ports/sources.idx
```

`not in ports/sources.idx` can also mean you uploaded the file and did not commit the index.

Uploading needs a [maintainer's token](writing-ports.md#publishing-sources). Without one, push with
`KDOS_SKIP_PUBLISH_CHECK=1 git push` and name the ports in your pull request.

### A shelf with no volume

Run `make publish-plan` and commit `ports/shelves`. It gives each new shelf the number of the archive
volume that keeps its files, and changes no other line. `make publish-plan PUBLISH_ARGS=--dry-run` shows
the plan first.

### Fetch cannot reach the archive

Check that the machine reaches `https://github.com`, and then these variables:

| Variable | Default | Effect |
|---|---|---|
| `KDOS_SOURCES_REPO` | `kunaldawn/kdos` | The repository that holds the archive |
| `KDOS_SOURCES_BASE` | `https://github.com/$KDOS_SOURCES_REPO/releases/download` | The download address. It can be a mirror or a directory laid out as `<tag>/<asset>`. Empty means upstream only |
| `KDOS_SRCCACHE` | `ports/.srccache` | The local cache |
| `KDOS_SOURCES_INDEX` | `ports/sources.idx` | Which release holds each hash |

`ports/fetch` falls back to upstream for every file the archive does not give it. That is slow, and it
fails with `Failed to download <file>` where upstream has deleted the file. `ports/publish` and the
pre-push hook stop instead, and they refuse an empty or local `KDOS_SOURCES_BASE`.

`ports/sources.idx is not format 2; the archive is skipped` means the index was damaged by hand;
preflight names the lines. A large file comes in parts, and a stopped download resumes where it was. It
needs about twice the file's size free.

## The orchestrator and the build tree

Here no port is at fault. The cause is how the build was run, or the state of the tree.

### A package list that does not resolve

Read `build/logs/<phase>/expansion.log`. A list or a `depends` line usually names a port that does not
exist. Preflight finds both without a build.

### A port filed twice

Two directories have the same port name, usually because a move to another shelf left a copy or a new port
took a name that exists. Remove one. A recipe nested `below its shelf` is refused the same way.

### A phase that installs a port it does not name

Run `python3 testing/phaseclosure.py` for the whole report. The end of each line says what to do:

| Line ends with | Fix |
|---|---|
| `but not named in its list` | Add the port to that phase's list |
| `but named by <later phase>` | Move the port to the earlier phase, or remove the new dependency. A `50_desktop` port is never moved earlier: remove the dependency and let the program find the session's service when it runs |
| `so the phase table puts it in <phase>` | Move it there; see [Which phase lists a port](writing-ports.md#which-phase-lists-a-port) |
| `is installed by <phase>; a later phase may re-name it only in its order run` | Remove the second name |

It also refuses a name that is no port, a name listed twice, and a dependency that only a later phase's
repositories have.

### A phase the orchestrator will not run

Give each phase one kind of list, and a `packages.d/` at least one `.txt` file, and remove an empty phase
directory. `no phase under script/phases/` means `--script-dir` names the wrong directory. The exit status
is 2.

### The ISO is in use

Shut down the virtual machine that runs from it. Rewriting the image under it would give it I/O errors.
`make build ALLOW_ISO_IN_USE=1` builds anyway. The check needs `fuser` on the host.

### A release build without its binhost

On a `release/*` branch, or with a release tag on the commit, `make build` starts only with
`KDOS_MAKE_BINHOST=1`. Without it the packages are thrown away, and the next build finds old ones in
`build/binhost`. Add it to the command:

```sh
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS="--phases <phase>,70_image --rebuild <port>"
```

For one build whose packages you do not need, give a reason: `make build KDOS_NO_BINHOST='<reason>'`.

### A recipe change that did not rebuild its port

`kpkg` rebuilds a port when its [recipe hash](../03-architecture/packaging.md#e--the-recipe-hash) changes.
The hash covers the files in the port directory but for `kfs.md`, and all of `src/libs` for a port under
`src/`. Two edits escape it:

- **A file outside the port directory**, such as one under `fs/`. Raise `release =` in the same change.
- **An edit while the port was building.** It is not recorded as built, so the next build picks it up.

To force a rebuild, name the port and its phase:

```sh
make build BUILD_ARGS="--phases <phase>,70_image --rebuild <port>"
```

### A variable that does not reach the chroot

Every phase from `20_selfhost` on runs with a cleared environment. A new build variable needs two edits:
`-e` in the `Makefile`, and its name on the `env -i` line of `script/chroot/exec.sh`. That line is also
the list of what passes through today. See
[`env -i` means every variable must be named](build-system.md#env--i-means-every-variable-must-be-named).

### A compiler cache under suspicion

Every CMake port compiles through `ccache` into `build/ccache`. A stale object is rarely the cause. To
rule it out, rebuild without the cache:

```sh
make build KDOS_CCACHE=0 BUILD_ARGS="--phases <phase> --rebuild <port>"
```

To empty the cache, delete `build/ccache`. If a killed build left it owned by root, delete it from a
container:

```sh
docker run --rm -v $PWD/build:/b alpine rm -rf /b/ccache
```

### A port that came from the package store

With `KDOS_PKG_STORE=1`, a build takes a finished package from an earlier one when nothing it knows about
changed. It cannot see a changed file under `fs/`, a library the port uses without declaring it, or a
plugin loaded at run time. Build the port itself with one of these:

```sh
make build BUILD_ARGS="--phases <phase> --rebuild <port>"       # never reads the store
make build KDOS_PKG_STORE=check BUILD_ARGS="--phases <phase>"   # builds every hit, and logs differences
```

`check` writes to `build/logs/pkgstore-check.log`; see [Testing](testing.md#reading-pkgstore-checklog).
`store key unknown (<dep> is installed with no .pkgsha)` means the port is built but not stored until that
dependency is reinstalled. To empty the store, delete `build/pkgstore`.

### A package manager older than its source

`kpkg` is compiled into the tree by a script of `10_bootstrap`, and again in `41_system`. A run that starts
later, such as `--continue-from 41_system`, uses the old one until then, and an old one can delete a file
another package still lists. Recompile it in place:

```sh
make build BUILD_ARGS="--phases 10_bootstrap --steps 10_bootstrap:120_kpkg.sh"
```

`R` in the failure panel does the same. A file the old one removed comes back when its port is
reinstalled: rebuild that port.

### Helpers compiled against the other C library

`ports/fetch`, `ports/publish` and `ports/update` compile small programs on first use. One compiled in an
Alpine container does not run on a glibc host, or the reverse. Delete them and run the command again:

```sh
rm -rf ports/.kpkgbin ports/.portup ports/.portup-tools
```

If root owns them, delete them from a container. Keep `ports/.srccache`: it holds only sources.

### A snapshot the orchestrator refuses

The message is also in `build/logs/snapshots.log`. The phase then has no new
[snapshot](build-system.md#snapshots).

| Message | Fix |
|---|---|
| `only <size> free, need ~<size>` | Free space, or delete old snapshots with `D` in the startup picker or `--delete <phase>`. `make snapshots` shows what is held, and why. `make cleanbuild` keeps the snapshots and `make clean` deletes them, but **both delete everything else a build made, `build/release` and `build/binhost` included**. The signing keys stay |
| `build/ is mid-restore of <phase>`, or `a restore of <phase> never finished` | A restore was interrupted, and the tree is incomplete. Restore a snapshot again, or run `make cleanbuild` |
| `mounts still active under build/fs: <paths>` | Something you mounted by hand, or another tree's wrapper, holds them. Stop it and unmount the paths |
| `refusing to remove <path>: a directory above it is a symlink` | The layers do not belong together. Restore an earlier phase, and delete the failed one with `--delete <phase>` |
| `refusing removal of '<path>' listed by <file>` | The snapshot was edited, or not written by `kdosbuild`. Delete it with `--delete <phase>` |
| `the snapshot of <phase> is unusable` | One it is built on is missing. Restore another phase, or delete it |
| `deleted <phase>; kept as the base of <phases>` | Not a failure. It goes with the last snapshot that needs it |

### Snapshots the orchestrator does not see

Snapshots, logs and the plan in `build/.devplan.json` are filed by the names of the directories in
`script/phases/`. If `build/` came from a checkout with other names, rename each
`build/snapshots/<phase>/` and the `phase` and `phase_dir` fields of its `manifest.json`, and each
`build/logs/<phase>/`. The early phases' markers belong in `build/mark/cross` and `build/mark/bootstrap`.

The other cause is an old `build/.kdosbuild`, or a copy named by `KDOSBUILD_BIN`, that cannot read the
snapshot format. `make snapshots` recompiles it.

### Re-running an early phase on a later tree

Do not run `10_bootstrap` on a tree later phases have built. It can install its early programs over newer
ones, and a full run that writes snapshots replaces its snapshot with the later tree. Use
`--continue-from`, or [a plan](build-system.md#build-plans) that names one step: a narrowed plan writes no
snapshot without `--snapshot`.

### A port that needs `--port-jobs 1`

**It fails, or loses a feature, only under `--port-jobs`.** A `depends` entry is missing. Ports of one
level build side by side, without seeing each other. Compare the log with a serial run's, look for a
configure check that found a library in one and not the other, and name that port in `depends`.

After a failed level, `--continue-from <phase>` reuses the ports that did build.

**`<taker> took paths from <port>; the serial order had <port> last`.** The taker's `replaces =` needs the
other port installed first. Name both in the phase's
[order run](writing-ports.md#which-phase-lists-a-port), the replaced port first.

**`its kpkg has no --build-only; building one port at a time`.** The result is correct, only slow. The
tree's `kpkg` is old: [recompile it](#a-package-manager-older-than-its-source).

### A make older than the jobserver

The port runs a make older than GNU make 4.4, such as kBuild's `kmk`, which cannot read the jobserver. Put
`unset GNUMAKEFLAGS` in `build.sh` before the first call, as `virtualbox-guest-additions` does.

## Toolchains and language runtimes

KDOS is built with GCC on [musl](../06-reference/glossary.md#musl), not glibc, with LLVM and Clang as
ports. Most failures here come from a source that assumes glibc.

### Rust with a binding generator

The crate was linked statically, which is the default on musl. Every cargo recipe sets this, and preflight
checks it:

```sh
export RUSTFLAGS="-C target-feature=-crt-static"
export LIBCLANG_PATH=/usr/lib          # when a crate runs bindgen
```

Two kinds of build need more:

- **Cargo given `--target`**, as Firefox's is, does not pass `RUSTFLAGS` to build scripts. Also set
  `RUSTC_WRAPPER` to a script that runs rustc with the flag, as `firefox-esr` does.
- **A meson project with Rust code** ignores `RUSTFLAGS` and links a second copy of musl, which crashes the
  program. Put the flag in the command, as `mesa` does:
  `export RUSTC="rustc -C target-feature=-crt-static"`.

### An LLVM that guessed its triple

Clang looks for gcc's files under the wrong target name and finds no C++ headers. Compare the two:

```sh
clang -print-target-triple
gcc -dumpmachine
```

If they differ, the `llvm` port was built without `LLVM_HOST_TRIPLE` and `LLVM_DEFAULT_TARGET_TRIPLE`. Its
recipe sets both from `$(cc -dumpmachine)`. Rebuild `clang` as well as `llvm`, because it compiles the
name in.

If they agree, the build gives clang another target, as the `cc` crate does with Rust's. Add
`--gcc-triple=$(gcc -dumpmachine)` to `CFLAGS`, `CXXFLAGS` and `LDFLAGS`, as `firefox-esr` does.

### A Rust release older than the system LLVM

`rust` uses the system LLVM, and this Rust release does not know that version yet. Add upstream's fix from
rustc's development branch to the port as `rust-llvm<N>-<what>.patch`. Remove the patch when a release
includes it: it then fails to apply.

### A crate newer than the toolchain

Pin the port to the newest release that builds with the `rust` port. Bumping `rust` instead means making
every Rust bundle again. A release can also need a newer Rust than it declares, so compile it to be sure.
See [A Rust port's version](writing-ports.md#a-rust-ports-version-is-pinned-by-this-trees-compiler).

### A vendor bundle in the wrong place

Unpack the bundle in the directory cargo runs from, or above it. Cargo does not look beside the manifest.
Under Corrosion, also export `CARGO_NET_OFFLINE=true` before the configure.

If the crate is really missing from the bundle, the build runs a second Cargo manifest. Name it in
`vendorsync` and make the bundle again. See
[Where the bundle goes](writing-ports.md#where-the-bundle-goes).

### A Python backend resolving a system tool

pip did not find a tool such as `cmake` or `patchelf` on `PATH`, and took the package of that name from
the index, which is its whole source. Add the tool to `ports/Containerfile.fetch`. Or make the build
backend a port, and install with `--no-build-isolation`.

### A language standard reaching the compiler's own runtime

`-std=gnu11` from the tree's `CFLAGS` reached the libraries GCC builds for itself. Remove it from theirs, as
the `gcc` port does:

```sh
CFLAGS_FOR_TARGET="${CFLAGS/-std=gnu[0-9][0-9]/}"
```

A compiler for a microcontroller takes none of the tree's flags. Pass
`-Os -pipe -ffunction-sections -fdata-sections` as `CFLAGS_FOR_TARGET`, and `CXXFLAGS_FOR_TARGET` for
libstdc++. The picolibc ports `unset CFLAGS CXXFLAGS LDFLAGS` before `meson setup`.

### The installed C++ headers shadowing the ones being built

The GCC step of `10_bootstrap` succeeds all the same, but the compiler has no `import std;`. Keep
`-nostdinc++` in the `CXXFLAGS_FOR_TARGET` of `script/phases/10_bootstrap/100_gcc.sh`, which hides the
cross compiler's own headers.

### A libtool 1.x package on musl

The port's old `ltconfig` does not know musl and builds only a static library, whatever
`--disable-static` says. Programs that link it then miss the symbols it needs from others. Patch
`ltconfig` to accept `linux-musl*`, as `aalib`'s `ltconfig-musl.patch` does. A new `config.sub` does not
help.

### Gettext on musl

The program was built against GNU's `libintl.h`, whose functions need GNU's library. Try in this order:

1. Turn translation off: `--disable-nls`, or the project's own switch.
2. If there is none, add `libintl` to `depends` and `-lintl` to `LDFLAGS`. A makefile usually overwrites
   `LIBS`. Do not add `-liconv`: musl has iconv built in.

### A kernel ioctl request missing on musl

Include the kernel's header on the `configure` line, as `libmodbus` does:
`CPPFLAGS="$CPPFLAGS -include asm/ioctls.h"`.

### A glibc-only call on musl

Each needs a `.patch`, except the last:

| Missing or failing | Use |
|---|---|
| `sem_clockwait`, `pthread_cond_clockwait` | `sem_timedwait` or `pthread_cond_timedwait`, with every use of that deadline taken from `CLOCK_REALTIME` |
| `strerror_r` returns an `int` | Add `!defined(__GLIBC__)` to the test that picks the POSIX form, or use `strerror` |
| A type such as `siginfo_t` | Include its header, `<signal.h>` |
| `<execinfo.h>`, `backtrace` | Put it under `#ifdef __GLIBC__`. A crash handler must still exit without it |
| `canonicalize_file_name(path)` | `realpath(path, NULL)` |
| `strerror_l` crashes at address `0x28` when an error is printed | Pass it `newlocale(LC_ALL_MASK, "C", (locale_t) 0)`, not a null locale |
| `stat64`, `lseek64`, `off64_t` | Define `-D_LARGEFILE64_SOURCE`; no patch |

Patches to copy from: `freedv-gui` (the first three), `labplot` (`execinfo.h`), `avidemux` and
`libblockdev`.

### `NULL` used as an integer

On musl `NULL` is `nullptr` in C++, which is no integer. Patch the source to say `0`, or `{}` for the
last, empty element of a list.

### A private library loaded by full path, then not found

musl does not reuse a library already loaded by full path when another asks for it by name. Link with a run
path, `LDFLAGS="$LDFLAGS -Wl,-rpath,<directory>"`, and check that `readelf -d` shows `RUNPATH`.
`firefox-esr` does this.

### The wide curses API

KDOS has one ncurses, the wide one, with its headers directly in `/usr/include`. Pass
`-D_XOPEN_SOURCE_EXTENDED` to get the wide functions. For a source that includes
`<ncursesw/ncurses.h>`, make that path:

```sh
mkdir -p compat/ncursesw && ln -sf /usr/include/ncurses.h compat/ncursesw/ncurses.h
export CFLAGS="$CFLAGS -I$PWD/compat -D_XOPEN_SOURCE_EXTENDED"
```

### An ICU component not propagated

`pkg-config --libs icu-i18n` does not name ICU's core library. Add it:
`export LDFLAGS="$LDFLAGS -licuuc"`.

## The base userland

KDOS's basic tools are GNU's, so a script that expects GNU behaviour gets it. `getconf`, `getent` and
`iconv` are musl's.

### A link at a copy's destination

`cp` writes through a link, and an absolute link inside `$PKG` points at the build system itself. The copy
fails, or **overwrites the installed file**. Delete the link first, then copy.

### A file installed unreadable

Users must be able to read every file in the package, and run every program in `usr/bin` and `usr/sbin`.
Root can read the file, so nothing in the build shows the mistake.

- Install with `install -Dm644` or `install -Dm755`.
- After a generator, a heredoc or `cp`, set the mode yourself: `chmod -R a+rX`.
- Delete a state file that its daemon creates by itself.
- A file that must stay private goes on [the lint's](../03-architecture/packaging.md#the-package-lint)
  allowlist, in `src/system/kdos-kpkg/lint.c`, with the reason.

### Quoted `env` output

GNU `env` quotes a value that holds a space. Set `QUOTING_STYLE=literal` in the test's environment. A
harness that runs each test under `env -i` must pass it on, as `bmake`'s recipe does.

### A package the lint refuses

The build worked, and the result breaks a packaging rule. Each `ERROR: lint:` line names the path and the
rule. [What the package lint refuses](writing-ports.md#what-the-package-lint-refuses) has the fix for each.

## Upstream build systems

Four things in KDOS surprise an upstream build: it has no network, the C library is musl, the compiler is
newer than upstream tested, and `make` runs in parallel.

### A build that reaches the network

Find out what it wants to fetch. First look for the project's own "use the system copy" switch.

- **A library** becomes a port in `depends`. In meson, `--wrap-mode=nofallback` makes the system copy
  required.
- **A submodule of headers that nothing else uses** becomes a second `source`, put where the build looks.
- **A tool the build runs** becomes a port in `depends`.

For CMake's `FetchContent`, pass `-DFETCHCONTENT_FULLY_DISCONNECTED=ON` and name each directory yourself
with `-DFETCHCONTENT_SOURCE_DIR_<NAME>=<dir>`, as `libavif` does. `qemu` needs `--disable-download`, or it
ignores the packages inside its own tarball.

### An unknown meson option

Option names differ from project to project. Read `meson_options.txt` or `meson.options` in the tarball.
Preflight checks every `-D` once the source is fetched.

### A meson feature given a boolean

A *feature* option takes `enabled`, `disabled` or `auto`, and a *boolean* takes `true` or `false`. Look at
the type in the option file.

### A missing meson prefix or library directory

Pass `--prefix=/usr --libdir=lib` on every `meson setup`. meson's default directory is not one the loader
searches. After you correct it, delete the files under the old prefix, above all the `.pc` file, and
rebuild the ports that use the library.

### Two introspection runtimes in one process

A library that loads Python into a program must use glib's `girepository-2.0`, as PyGObject does from 3.52
on. Move it to a release that does, such as `libpeas` 1.38.

### An old CMake policy floor

Pass `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`. When the error is from a library the project builds itself,
export `CMAKE_POLICY_VERSION_MINIMUM=3.5` instead: a `-D` does not reach it.

### A policy set to its removed behaviour

CMake 4 has no flag for this. Patch out the `cmake_policy(SET … OLD)` line, or set it to `NEW` and rewrite
what relied on the old behaviour. `lmms`'s `fix-cmake-policy.patch` shows the second.

### A JVM tool older than the JDK

Version 69 is Java 25, the `openjdk` port, and the tool cannot read its class files. Use a newer release
of the tool, as a new source. `kodi` needs Groovy 4.0.33 or later.

### A version test that excludes a newer major release

The code tests for version 5 exactly, and the `giflib` port is 6, with the same interface. Patch the test
to `>= 5`, as `kodi`'s `texturepacker-giflib6.patch` does.

### A requirement a find module misreads

The project's own find module takes the `1` of `CMAKE_REQUIRE_FIND_PACKAGE_<Name>` for a version. Do not
require that package. After the configure, check that it was found:

```sh
grep -q -- -DHAVE_NETCDF build/build.ninja
```

### A Qt private module not loaded

Pass `-DQT_FIND_PRIVATE_MODULES=ON`. Qt does not load a module's private part with the public one.

### The Qt 6 set at two releases

Bump every `qt6-*` module in one change; they use each other's private headers. The same check also holds
Qt WebEngine to the line made for that Qt and `python3-pyside6` to its minor version. For
`no row of the table names …`, add a row to the `webline` table in `testing/preflight.sh`. See
[How Qt 6 is built](writing-ports.md#how-qt-6-is-built).

### Eigen without its legacy variables

Eigen 5 does not set the variables older projects read. Keep `CMAKE_REQUIRE_FIND_PACKAGE_Eigen3=ON` and give
them:

```sh
-D EIGEN3_FOUND=ON \
-D EIGEN3_INCLUDE_DIR="$(pkg-config --variable=prefix eigen3)/include/eigen3" \
-D EIGEN3_VERSION_STRING="$(pkg-config --modversion eigen3)" \
```

Check that the project did not build its own bundled copy without saying so. Eigen 5 needs C++14: patch a
project that sets `CMAKE_CXX_STANDARD` to 11, because its own `set()` beats your `-D`.

### A plugin built with no compiler flags

The recipe names a plugin that the configure turned down. Read the condition in the plugin's `plugin.m4`,
and take it off the list.

### A Qt 5 program built against Qt 6

The project file accepts Qt 6 but the code does not. See which Qt upstream's own packaging uses (`*.spec`,
`debian/control`). If it is Qt 5, depend on the `qt5-*` ports, and use `qmake-qt5` and the tools in
`/usr/lib/qt5/bin`, as `smplayer` does.

### A source file in a moc list

Patch the list: remove a `.cpp` that has no `Q_OBJECT` class, and give `TARGET <target>` for one that has.

### An older standard after CMake's

The project also adds `-std=c++11` itself, and the last one wins. Patch it out, as `avidemux`'s
`qt6-no-cxx11.patch` does. No `CXXFLAGS` value comes later.

### FLTK's headers needing Cairo's

Add `$(pkg-config --cflags cairo)` to the C++ flags, and `cairo` to `depends`.

### A bundled header shadowed by the system's

The project bundles its own Lua, but the compiler found `lua.hpp` of the system's Lua 5.5. Pass
`-DSOL_NO_LUA_HPP=1`, as `satdump` does.

### A misspelt CMake option

CMake only warns about variables that were not used, and goes on. Look for that warning in the log, and
take names from the project's `option()` lines.

### A CMake file with no project declaration

Without a `project()` that enables `ASM`, CMake skips assembly files and says nothing. Configure from a
directory whose `project()` has it. For LLVM's `libunwind` that is `runtimes/`, with
`-D LLVM_ENABLE_RUNTIMES="libunwind"`.

### A library installed into the source tree

The project declares `CMAKE_INSTALL_LIBDIR` as a path itself, which makes your `lib` relative to the build
directory. Leave the option out, or give it a type: `-DCMAKE_INSTALL_LIBDIR:PATH=lib`.

### Go building into its own directory

The output name is also a directory in the source, and the program went inside it. Build to another
directory and install from there.

### `C compiler cannot create executables`

The compiler is almost never at fault. Read [`config.log`](#reading-a-failure). An old configure script
tests with old C that GCC 14 and later refuse, and the port is GCC 16. Allow all of it at once:

```sh
export CFLAGS="$CFLAGS -Wno-implicit-function-declaration -Wno-implicit-int \
  -Wno-int-conversion -Wno-incompatible-pointer-types -Wno-return-mismatch \
  -Wno-declaration-missing-parameter-type"
```

### A configuration script preferring another compiler

The script found another compiler first, such as clang. The phases export `CC=gcc`; a script that ignores
it needs its own switch in the recipe.

### An optional tool found in the tree

The configure found a program that another port happened to install. Tell it there is none, as
`mkvtoolnix` does:

```sh
./configure --prefix=/usr ac_cv_path_INKSCAPE=
```

### A build calling `python`

`python` is Python 3 here, and there is no Python 2. Port a script the build runs with a patch. Delete one
that the package would only install, as `john` does. A makefile that names `python2` usually takes a
variable:

```bash
make -C roms bios PYTHON=python3
```

### Autoconf lowering the C++ standard

A script from Autoconf 2.72 decides that the compiler needs `-std=gnu++11`. The phases from
`30_foundation` on switch that test off. Anywhere else, such as on an installed system, pass it yourself:

```bash
./configure --prefix=/usr ac_cv_prog_cxx_cxx11=
```

### `u8` literals under C++20

GCC 16 compiles C++ as C++20, where a `u8""` string has its own type. Build the port as C++17, with the
project's own switch (`ardour`'s `--cxx17`) or `-std=gnu++17` in `CXXFLAGS`.

### Newer-compiler diagnostics as errors

GCC 14 made this warning an error. Turn it off for the port:
`export CFLAGS="$CFLAGS -Wno-incompatible-pointer-types"`.

### A shift count out of range in inline assembly

The port carries an old FFmpeg 4, which link-time optimisation breaks. Add FFmpeg's own fix for
`libavcodec/x86/mathops.h`, as `avidemux`'s `ffmpeg-mathops-shift.patch` does.

### A POSIX function hidden by a strict C standard

KDE's settings ask for strict C99, and musl then hides everything outside it. Allow the GNU extensions:

```sh
-D CMAKE_C_STANDARD=99 -D CMAKE_C_EXTENSIONS=ON
```

For a GNU function such as `exp10`, add `-D_GNU_SOURCE` to `CFLAGS`.

### C flags handed to the C++ compiler

The tree's `CFLAGS` hold `-std=gnu11`, which is only for C. Where the project sets its own C standard, take
it out, as `retroarch` does:

```sh
export CFLAGS="${CFLAGS/-std=gnu11/}"
```

Otherwise move it into `CC`, as `ghostscript` does, so C files keep it:

```sh
CC="gcc -std=gnu11" CFLAGS="${CFLAGS/-std=gnu11/}" ./configure ...
```

Some builds need another way:

- **A makefile that assigns `CC`** takes it on the `make` line. Export `CFLAGS`, do not pass it there.
  `mupdf` is the example.
- **A build that runs `CC` as one word**, such as calibre's `setup.py`, or that has one option for both
  languages, such as `cups`, gets `CFLAGS` without the standard.
- **A bundled library built with `CFLAGS` alone**, such as nmap's `liblinear`, is built first, with its own
  `make` line.
- **A helper that `configure` builds**, as in `hplip`, takes `CFLAGS=` from `GNUMAKEFLAGS`. `configure`
  empties `MAKEFLAGS`.
- **A `configure` that restores `CFLAGS` into `CXXFLAGS`**, as LibreOffice's does, needs a patch to the
  generated script.

When every program that uses a library prints the warning, the library's config script passes the flags on.
See how the `fltk` recipe keeps them out of `fltk-config`.

### A source written for C23

The source uses C23 and counts on the compiler's default. The last `-std=` wins, so add yours:
`export CFLAGS="$CFLAGS -std=gnu23"`.

### A standard header the source never includes

GCC 16's headers include fewer others. Patch in the `#include` the note names. The same holds for
`pthread_t` (`<pthread.h>`), `QElapsedTimer` (`<QElapsedTimer>`) and `PATH_MAX` (`<limits.h>`). Build on
with `ninja -k 0` or `make -k` first, to find every file at once.

### A project macro that breaks a library header

The project defines a short name as a macro, and a library's header uses that name for a variable. Patch
the macro into a `constexpr` constant, as `satdump` does for `c1` and `c2`.

### An imported library that names only its Debug build

The project's find module sets the list of builds twice, and the second replaces the first. Patch it to
append, with `set_property(... APPEND PROPERTY IMPORTED_CONFIGURATIONS ...)`. `kodi`'s
`fmt-imported-configs.patch` is the example.

### A stub whose QML target is off with its module

Turning the module off also turned off a target that another module needs. Turn the QML option back on:
`musescore` passes `-D MUE_BUILD_MUSESOUNDS_QML=ON` with `-D MUE_BUILD_MUSESOUNDS_MODULE=OFF`.

### A project function named like a C library extension

musl's `<math.h>` has a function of that name too. Patch the project to rename its own, as `audacity`'s
`beats-formatter-pow10.patch` does.

### A stub that includes the real module's header

Upstream never builds with that module off. Patch the stub to include its own header, as `audacity`'s
`vst-stub-include.patch` does.

### A library member renamed under a consumer

Patch the program to use the new name. Do not move the library back: that breaks its other users.

### A library member whose type changed

The member was a pointer and is now a fixed array. Patch the program to copy into it, no more than it
holds, as `avidemux`'s `x265-stat-filename.patch` does with `snprintf`.

### An OpenSSL structure read field by field

OpenSSL 4 hides these fields. Look for upstream's own commit for OpenSSL 4 and carry it as a patch; the
functions are `ASN1_STRING_type()`, `ASN1_STRING_length()` and `ASN1_STRING_get0_data()`. A program that
must stay on OpenSSL 3 uses the [`openssl3` slot](writing-ports.md#a-second-version-beside-the-first).

### An upstream `-Werror`

Upstream tested another compiler and another C library. Turn `-Werror` off, not each warning:

- `-Wno-error` in `CFLAGS`, for most projects;
- `--disable-werror`, or `-Dwerror=false` in meson, where there is one;
- `CMAKE_<LANG>_FLAGS_RELEASE`, for a CMake project that adds `-Werror` after your flags;
- the variable a makefile adds after its own, such as edk2's `EXTRA_OPTFLAGS=-Wno-error`;
- a patch, when nothing else comes after upstream's `-Werror`.

### Compiler flags passed as make arguments

A variable on the `make` line replaces what the makefile adds to it. Export the flags instead. See
[make-only](writing-ports.md#make-only).

### A library dropped by `--as-needed`

The linker keeps a library only if something before it on the line uses it. Move the library after the
objects, or turn the option off for the port. Do that too for a library needed only for what it does when it
loads, such as registering a codec:

```sh
export LDFLAGS="$LDFLAGS -Wl,--no-as-needed"
```

### A guessed virtual call into a class the library never compiles

GCC guessed which class a call reaches, and the library does not contain that class. Turn the guess off:
`export CXXFLAGS="$CXXFLAGS -fno-devirtualize-speculatively"`. `afflib` is the example.

### A plugin that needs lazy binding

The plugin uses a symbol that a later plugin brings. The tree links with `-z now`, which does not wait.
Link that port's plugins lazily: `export LDFLAGS="$LDFLAGS -Wl,-z,lazy"`.

### A backtick inside double quotes

An `echo` with a command in backticks runs that command. Put single quotes around a command's name.
Preflight checks the scripts under `script/`, not your `build.sh`.

### A parallel install race

The project's install does not work in parallel. Use `make -j1 … install`, as `libburn` and `xfsprogs` do;
the compile can stay parallel. It can pass once and fail the next time, so an earlier success proves
nothing.

### A compiler that was OOM-killed

The machine ran out of memory; `dmesg` on the host names the process. Run fewer jobs:
`make build KDOS_JOBS=6`. The default counts on 2 GiB per job, and a large C++ file or link can need more.

WebKit runs at most four links at once whatever the job count. Only `webkitgtk`'s own `build.sh` can change
that, by exporting `WEBKIT_NINJA_LINK_MAX` and `WEBKIT_NINJA_COMPILE_MAX`.

### A dependency the list happened to satisfy

The port uses something its `depends` does not name, and until now another port had brought it in. Add it.
`sys/queue.h`, `sys/tree.h` and `sys/cdefs.h` come from `libbsd`.

### The time-protocol helper

meson builds this Rust program whenever it finds a Rust compiler. Pass `-Dptp-helper=disabled`, as the
`gstreamer` port does.

### A file that is not UTF-8

The chroot phases run in `C.UTF-8`, and `grep` there treats a file with other bytes as binary. Run that one
command under `LC_ALL=C`. In `00_cross` and `10_bootstrap` it is the other way round: the locale is `C`, and
a tool that refuses a byte needs `LC_ALL=C.UTF-8`.

### An empty submodule in a release archive

A forge's generated archive leaves submodules out. Add the submodule as a second `source`, or make it a
port.

### Source URLs and archive layouts

- Look for the project's real releases: a mirror can be stale.
- Some release pages serve only files attached by hand. Use the archive address of the tag.
- Some hosts limit or block automated downloads, so nothing can check them for new versions.
- List the archive with `tar -tf`. `kpkg` strips one directory, so an archive without one, or with `./`
  paths, [needs care](writing-ports.md#sources-and-what-each-one-becomes). Preflight checks both.

## KDE Frameworks, Plasma and Gear

Most failures of a KDE module are the CMake ones above. These come from KDE itself, or from building it
without glibc and systemd.

### A KDE family at two releases

Bump the whole set in one change. Plasma, the Frameworks and Gear are each released and tested as one. See
[which ports belong to a set](writing-ports.md#kde-frameworks-plasma-and-gear), and
[Developing](developing.md#rebuilding-one-thing) for the phases to rebuild.

### A Frameworks version the configure refuses

The module wants newer Frameworks than the tree has. Either it was bumped ahead of them, or they were bumped
and not rebuilt: build from `41_system`. The same message with `ECM` is about `extra-cmake-modules`, which is
a Framework too.

### A QML module missing at run time

CMake only reports a missing QML module, and the program then fails or draws an empty window. Read
`The following RUNTIME packages have not been found` in the port's log, find the port that has each module,
and add it to `depends`:

```sh
ls build/fs/usr/lib/qt6/qml/org/kde/        # what is installed
```

A module that Plasma itself provides is there when the session runs. Do not name a `50_desktop` port for
it from an earlier phase; say so in the port's `kfs.md`.

### A generated Wayland header missing in a parallel build

The project does not say that one target needs another's header. Build the headers first, as
`plasma-workspace` does:

```sh
cmake --build build --target shell/qwayland-plasma-shell.h shell/wayland-plasma-shell-client-protocol.h
cmake --build build
```

### Systemd user units refused by the lint

Delete them at the end of `build.sh`. The session starts these programs through their autostart entries:

```sh
rm -rf "$PKG/usr/lib/systemd"
```

### The locale generator on musl

`plasma-workspace` offers to generate glibc locales, which musl does not have. Keep these in its recipe:

| Part | Without it |
|---|---|
| `-D GLIBC_LOCALE_GEN=OFF` | The page offers an action that fails, and the build wants polkit-qt6 |
| `-D GLIBC_LOCALE=OFF` | The page offers formats for too few regions |
| `locales.patch` | The page cannot find the system's locales |
| `region-no-generation.patch` | Apply shows an error about generating locales |

### A recipe that names too many dependencies

One `depends` line holds at most 128 names. Split the group into several
[meta ports](writing-ports.md#a-meta-port), and name those from one above them.

### A Gear application no meta names

Name the application in the one `kde-gear-*` meta of its kind. A Gear library goes in none.

### KDOS code that links a toolkit its area does not allow

Only code under `src/desktop` may link Qt 6, KDE Frameworks or Plasma, and it may link no other toolkit.
Code in the other areas, and any program that is set-id, in `sbin` or started by `rcS`, links none. Move the
part that needs Qt into a `src/desktop` port, and let the two talk over D-Bus or a command line.

### A Discover plugin built against another Discover

Discover loads only plugins made for its exact version. After a Plasma bump, test the backend and the update
notifier against the new one, then change `KDOS_DISCOVER_VERSION` in
`src/desktop/kdos-discover/CMakeLists.txt`.

## When the failure is not here

1. Read the step's log upward from the end, and the port's `config.log` if a configure script failed.
2. Run `testing/preflight.sh`.
3. Run `make fetch-check`. The build cannot fetch a source that is missing.
4. Ask whether the tree is ahead of the phase you run; see
   [Re-running an early phase](#re-running-an-early-phase-on-a-later-tree).

## See also

- [Writing ports](writing-ports.md): the recipe format, the build shapes, vendoring and publishing
- [The build system](build-system.md): phases, logs, snapshots and plans
- [Developing](developing.md): the make targets and the fast loops
- [Testing](testing.md): what preflight checks
- [How KDOS is built](how-kdos-is-built.md): the whole build as one story

<!-- book-nav -->
---

*Part V — Building and developing, chapter 34.* Previous: [33. Writing ports](writing-ports.md) · [Contents](../README.md) · Next: [35. The C libraries](c-libraries.md)
