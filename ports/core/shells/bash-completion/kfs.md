## About
Completes the arguments of common commands when you press Tab. `bash.bashrc` loads it in every
interactive shell; see
[Shell environment](../../../../docs/kdos/06-reference/configuration.md#shell-environment).

## Notes
Build systems ask pkg-config for `bash-completion` to decide whether to install completion files. A
package that lacks its files, with no error in the log, may not have this port in `depends`.
