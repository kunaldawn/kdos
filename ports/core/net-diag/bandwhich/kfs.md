## About
bandwhich is a terminal program that shows, live, which processes and which connections are using
the network, and how much bandwidth each one takes. It sniffs (reads a copy of) the packets on a
network interface and matches them to processes through `/proc`, the kernel's directory of
information about running processes.

It is written in Rust and built from its
[Rust vendor bundle](../../../../docs/kdos/05-developer/writing-ports.md#vendoring),
an archive of the libraries it depends on, with no network.

## Flags
- `BANDWHICH_GEN_DIR` — names the directory where bandwhich's `build.rs`, a script cargo runs as
  part of the build, writes a manual page and a completion file for every shell clap knows. When
  the variable is unset, the files go to cargo's hashed `OUT_DIR` under `target/`. `build.sh`
  points it at `gen/` in the source tree so that it has a fixed path to install `bandwhich.1`
  from. The completion files land there too and are not installed.

## Notes
bandwhich needs capabilities, the separate powers Linux divides root's privilege into:

- Capturing packets needs `CAP_NET_RAW` and `CAP_NET_ADMIN`.
- Matching a connection to its process needs `CAP_SYS_PTRACE` and `CAP_DAC_READ_SEARCH`, to read
  other processes' `/proc/<pid>/fd/`.

The package grants none of them. `bandwhich` is not setuid and carries no file capability, which
is a capability attached to the program file. You run it as root, or after setting the four
capabilities on the file yourself, as upstream's README shows with `setcap`. See
[setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries).
