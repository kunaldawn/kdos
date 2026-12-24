## About
Taskwarrior is a to-do list manager for the terminal. It keeps a list of tasks, with due dates,
priorities, projects, tags and dependencies, and you query that list from the command line with
`task`. [taskwarrior-tui](#port-taskwarrior-tui) is its interactive view.

Taskwarrior is written in C++, but its storage layer is the Rust crate `taskchampion`, bridged
with `cxx`. A crate is a Rust package. So the port carries a
[Rust vendor bundle](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)
and CMake builds the Rust half through [corrosion](#port-corrosion).

## Flags
- `-DSYSTEM_CORROSION=ON` — Use the corrosion CMake package that is already installed, and fail if
  it is missing. Without this flag, `src/taskchampion-cpp/CMakeLists.txt` hands corrosion to
  `FetchContent`, a CMake module that downloads a dependency while the build is being configured.
  `FetchContent` clones corrosion from GitHub whenever `find_package` does not find it, and an
  offline build cannot make that fetch.
- `-DINSTALLED_CXXBRIDGE` — The path of the `cxxbridge` program, which corrosion runs to generate
  the C++ side of the bridge. Corrosion uses an installed `cxxbridge` only when its version equals
  the `cxx` crate's. Otherwise it runs `cargo install cxxbridge-cmd` from crates.io, the public
  registry of Rust crates. So `build.sh` builds `cxxbridge-cmd` first, from the copy in the vendor
  bundle, with `cargo install --offline` and the workspace's `Cargo.lock`, the file that records
  the exact version of every crate. That makes it the same version, and its path is passed here.
- `--config` — The two `--config` options of that `cargo install` tell cargo to take crates from
  the vendor directory in place of crates.io. The copy of `cxxbridge-cmd` is built outside the
  source tree, and cargo looks for its configuration by searching upwards from the directory it
  builds in, so it does not find the bundle's `.cargo/config.toml`.
- `LIBSQLITE3_SYS_USE_PKG_CONFIG=1` — Link `taskchampion`'s SQLite to the [sqlite](#port-sqlite)
  port, found through pkg-config, rather than to the copy that `libsqlite3-sys` compiles.
  pkg-config is the tool that tells a build where an installed library is and how to link it. The
  chroot exports the same variable from `40_lang` on, and the recipe states it as well. CMake
  reads the variable too: with it set, `src/taskchampion-cpp/CMakeLists.txt` finds SQLite and
  adds it to the link of `task`. The Rust half needs that, because it is a static library that
  calls SQLite.
- `-DENABLE_WASM=OFF` — Do not build for WebAssembly, the binary format that web browsers run.
  This is the default.
- `-Wl,--strip-debug` — Have the linker leave debug sections out of every object it writes,
  whatever the objects it links carry. No port ships DWARF, the debugging information a compiler
  adds to its output; see
  [What kpkg does around build.sh](../../../../docs/kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh).

## Notes
A completion file teaches a shell how to complete a command's arguments when you press Tab.
Upstream's install puts the fish, zsh and bash completions where those shells look, so `build.sh`
installs none itself. The bash one is `scripts/bash/task.sh`, which upstream installs as
`/usr/share/bash-completion/completions/task`.
