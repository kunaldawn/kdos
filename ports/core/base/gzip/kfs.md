## About
GNU gzip compresses and decompresses the `.gz` format. Besides `gzip` itself, the package installs
`gunzip`, `zcat` and the `z` tools (`zgrep`, `zdiff`, `zless` and the rest), most of them shell
scripts that run `gzip`.

`tar` runs `gzip` to read a `.tar.gz`, and many upstream sources ship as one, so the bootstrap
builds gzip before the first port (see [Gzip](#03-bootstrap-060-gzip)). This port replaces that
copy in `30_foundation` and adopts its files. Apart from the switches of the cross build, the two
builds run the same commands and install the same files.

## Notes
The build writes the path of the `grep` that configure found into `zgrep`. The installed script
runs `/usr/bin/grep` unless the `GREP` environment variable names another, and tests that grep for
GNU behaviour before passing it GNU options such as `--label`.

`configure` builds and installs `zless` and `zless.1` only when it finds `less` on the `PATH`.
`zmore` is installed whether or not `less` is there. Both builds of gzip find one:

- The bootstrap runs in the build container, whose busybox provides `less`.
- The port names [less](#port-less) in `depends`, so `less` is installed in the chroot before
  gzip's configure runs, whatever order the rest of the phase builds in. Without that line a
  `--port-jobs` run, which builds several ports of a phase at once, could build gzip before
  `less`, and the package would then have no `zless`.

So the package always carries `zless`, and adopts the copy the bootstrap installed.

`zless` runs `less` itself, with `LESSOPEN` set to decompress through `gzip`, so it is useless
without it. The same `depends` line means a machine that installs gzip also has the `less` that
`zless` runs.
