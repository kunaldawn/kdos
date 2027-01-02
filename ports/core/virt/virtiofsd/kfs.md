## About

virtiofsd gives a QEMU guest a directory of the host, over virtio-fs. One daemon serves one
directory. [libvirt](#port-libvirt) starts it with the guest.

## Notes

`build.sh` writes `50-virtiofsd.json`, because upstream's names `/usr/libexec/virtiofsd` and the
program is `/usr/bin/virtiofsd`. libvirt finds the daemon through that file. Without it a guest with
a shared directory does not start: `Unable to find a satisfying virtiofsd`. On a bump, compare its
`features` with upstream's file.
