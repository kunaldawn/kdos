## About
GNU Autoconf writes `configure` scripts from `configure.ac`. A recipe needs it when the source is a
tag archive without a `configure`, or when a patch touches `configure.ac`. It then runs
`autoreconf`.

## Notes
Recipes do not name it in `depends`: it is in
[the pinned run](../../../../docs/kfs/06-foundation/intro.md#the-pinned-run) of `30_foundation`.
