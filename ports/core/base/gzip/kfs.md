## About
GNU gzip compresses and decompresses the `.gz` format. Besides `gzip` itself, the package installs
`gunzip`, `zcat` and the `z` tools (`zgrep`, `zdiff`, `zless` and the rest), most of them shell
scripts that run `gzip`. `tar` runs `gzip` to read a `.tar.gz`, and many upstream sources ship as
one, so the bootstrap builds gzip before the first port (see [Gzip](#03-bootstrap-060-gzip)). This
port replaces that copy in `30_foundation` and adopts its files. Apart from the switches of the
cross build, the two builds run the same commands, but they do not install the same files: see
the note on `zless`.

## Notes
The build writes the path of the `grep` configure found into `zgrep`. The installed script runs
`/usr/bin/grep` unless the `GREP` environment variable names another, and tests that grep for GNU
behaviour before passing it GNU options such as `--label`.

`configure` builds and installs `zless` and `zless.1` only when it finds `less` on the `PATH`;
`zmore` is installed whatever the build host holds. The bootstrap runs on the build host, which has
both, so it installs `zless`. The port does not name [less](#port-less) in `depends`, so whether
its package carries `zless` depends on whether `less` is installed when it builds. In
`30_foundation` the two are on the same shelf: a serial run installs `less` first and gzip's
configure finds it, while a `--port-jobs` run builds gzip at a lower level than `less`
(which waits on `pcre2`), against a tree without `less`, and the package has no `zless`. The bootstrap deletes the `zless` and `zless.1`
it installed, so a tree built either way holds no copy of gzip's that no package owns.
