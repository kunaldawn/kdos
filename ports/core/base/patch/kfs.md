## About
GNU patch applies the patches beside the recipes.
[kpkg](../../../../docs/kdos/06-reference/glossary.md#kpkg) applies none by itself: each needs its
`patch` line in `build.sh`.

## Flags
- `--enable-xattr` — Keep extended attributes on a patched file. It is the default, and configure
  only warns when [attr](#port-attr) is missing.

## Notes
A hunk that applies with an offset or fuzz leaves a `.orig` file. Where the install copies a whole
source directory, use `patch -p1 --no-backup-if-mismatch`, or the package lint refuses the `.orig`.
