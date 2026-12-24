## About

virtiofsd is the daemon behind virtio-fs, the way a QEMU guest mounts a directory of the host. The
guest is the system running inside a virtual machine, the host is the machine that runs it, and a
daemon is a program that runs in the background.

QEMU exposes a `vhost-user-fs` device but has no server of its own for it. This daemon is started
beside the guest and connected to it through a Unix socket, and serves the shared directory into
it. One daemon serves one directory.

The daemon confines itself with seccomp, the kernel feature that restricts which system calls a
process may make. It drops capabilities, the separate privileges that root's power is divided
into, with libcap-ng. That is why [libseccomp](#port-libseccomp) and [libcap-ng](#port-libcap-ng)
are in `depends`.

## Notes

virtiofsd is written in Rust, and its crates (Rust's libraries) come from the vendor bundle,
`virtiofsd-vendor-<version>.tar.xz`. `ports/fetch` makes the bundle with `cargo vendor`, and
`build.sh` unpacks it into the top of the source tree. The build runs `--frozen --offline`, so
Cargo does not reach the network (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

`build.sh` also writes `/usr/share/qemu/vhost-user/50-virtiofsd.json`. This is the vhost-user
descriptor of type `fs` that names the daemon. When a guest's virtio-fs `<filesystem>` share names
no `<binary path=…>` of its own, libvirt looks the daemon up through such descriptors. When none
qualifies, the guest fails to start with `Unable to find a satisfying virtiofsd`.

Upstream's own `50-virtiofsd.json` names `/usr/libexec/virtiofsd`. The one written here is the same
file with the path where this package installs it, `/usr/bin/virtiofsd`.
