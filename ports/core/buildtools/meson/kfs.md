## About
Meson reads a project's `meson.build` and writes the files that [ninja](#port-ninja) runs. Much of
the tree is configured with it. Every setup goes through the wrapper `script/bin/meson`, which adds
`--wrap-mode=nodownload`; see
[The phase environment](../../../../docs/kdos/05-developer/build-system.md#the-phase-environment).

## Notes
It is in the first, ordered run of `30_foundation`, so recipes do not name it in `depends`. Until it
is installed, the wrapper answers as a missing command.
