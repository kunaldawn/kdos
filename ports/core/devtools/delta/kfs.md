## About
delta is a pager for `git diff`, `git show` and `grep`. It colours the code's syntax and marks the
changed words in a line. Git uses it once `core.pager` names it.

## Notes
- **Bump it with [bat](#port-bat).** The syntax and theme sets come from the installed bat, not the
  vendor bundle, and a set from another version may not load. `build.sh` stops unless the vendored
  `bat` crate has the installed version.
- **The crate's checksums are rewritten** for the three files copied in, because cargo checks each
  vendored file. Why the sets are built by bat is in
  [A bundle no tool writes](../../../../docs/kdos/05-developer/writing-ports.md#a-bundle-no-tool-writes).
- **The `readelf` lines** name the exact sonames of [libgit2](#port-libgit2) and
  [oniguruma](#port-oniguruma). When one changes, the build stops until the line has the new name.
