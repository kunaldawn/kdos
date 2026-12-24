## About
Bash is the GNU shell: the program that reads the commands you type in a terminal, and that runs
shell scripts. On KDOS it is also `/bin/sh`, the name scripts use to ask for the system's standard
shell.

A great deal of KDOS runs through it:

- [kpkg](../../../../docs/kdos/06-reference/glossary.md#kpkg), the KDOS package manager, sources
  every recipe's `build.sh` with it.
- Every configure script runs under it.
- It runs the boot and service scripts in `/etc/init.d`.
- It is the login shell of `root` and of the desktop account, `kdos`. Its interactive setup lives
  in `/etc/bash.bashrc`.

Bash is built twice. `10_bootstrap` cross-compiles it before kpkg exists
([Bash](#03-bootstrap-080-bash)). This port then rebuilds it natively in the first run of
`30_foundation` and takes over the files the bootstrap left.

Upstream publishes its fixes to a release as a numbered patch series, `bash<ver>-NNN`. The recipe
lists the release tarball first and then each patch as a separate source, and `build.sh` applies
them in order before configuring.

## Flags
- `-DSYS_BASHRC` — Compile in `/etc/bash.bashrc` as the system-wide startup file of an interactive
  shell. Bash reads it before `~/.bashrc` only when this is defined, and upstream leaves the
  definition commented out in `config-top.h`. KDOS needs it because it ships that file. The file
  holds the history settings, the aliases and the OSC 133 prompt marks, which are invisible codes
  printed around the prompt that Konsole reads to jump between commands.
- `--with-curses` — Take the terminal-capability functions from ncurses rather than a separate
  termcap library.
- `--enable-readline` — Build the interactive line editor in, the part that lets you edit a
  command before you press Enter. It is upstream's default; the recipe states it anyway.
- `--with-installed-readline` — Link the system [readline](#port-readline) instead of compiling the
  copy bash carries in `lib/readline`. The shell and every other readline program then share one
  library.
- `--without-bash-malloc` — Use the `malloc` of
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS uses, instead of
  the allocator bash ships in `lib/malloc`. `malloc` is the function a program calls to ask for
  memory. Configure builds bash's own in on x86-64 unless told not to.

## Notes
`make install` puts `bash` in `/usr/bin`. `build.sh` moves it to `/bin` in the package and makes
`/bin/sh` a link to it.

On the installed system `/bin` is a link to `usr/bin`, so both files land in `/usr/bin`, over the
two files the bootstrap left there. When kpkg compares which package owns a file, it folds
`./bin/bash` to `./usr/bin/bash`, so no other package can claim either name under the other
spelling ([Who owns a file](../../../../docs/kdos/03-architecture/packaging.md#who-owns-a-file)).

Every `#!/bin/sh` script on the image runs in bash. A script that works here may therefore still
use something a strict POSIX shell refuses. POSIX is the standard that says what every Unix shell
has to support.
