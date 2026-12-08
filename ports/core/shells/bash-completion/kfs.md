## About

bash-completion is the programmable completion collection for bash. Completion is what happens
when you press Tab and the shell finishes a command's options or arguments for you. The package
holds the `bash_completion` loader and the completion scripts for common commands, kept under
`/usr/share/bash-completion`.

On KDOS the system `bash.bashrc` sources the loader, which means the shell reads the file and
runs it in place, in every interactive shell that is not in POSIX mode (see
[Shell environment](../../../../docs/kdos/06-reference/configuration.md#shell-environment)).

The loader reads a command's file the first time that command is completed. It looks in these
places, in this order:

1. `~/.local/share/bash-completion/completions`, for a file named `<command>.bash` or `<command>`.
2. `/usr/share/bash-completion/completions`, where other packages put theirs, for the same two
   names.
3. `completions-core` beside that directory, which holds bash-completion's own scripts. They are
   read only when no package supplies one.
4. `completions-fallback`, for commands that usually ship their own. These come last.

## Notes

A port can depend on bash-completion for its build rather than for run time. Build systems ask
pkg-config, the tool that reports how an installed library or package is set up, for
`bash-completion`. They read its `completionsdir` variable to decide where, and whether, to
install their own completion files. libnbd's configure, for one, installs none when the module is
missing, and fails when `--with-bash-completions` asks for them. A package that lacks its
completion files, with no error in the build log, may be missing this dependency.

A completion file belongs in `/usr/share/bash-completion/completions`, named after the command it
completes. The package lint is a set of checks on the files a build installed, run before they
are rolled into a package. It refuses `/etc/bash_completion.d`, which upstream keeps only as a
compatibility directory; see
[What the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses).
