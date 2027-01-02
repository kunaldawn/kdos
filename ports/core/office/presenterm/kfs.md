## About
Presents a Markdown file as slides in the terminal. The menu entry is hidden, because `presenterm`
without a file exits at once.

## Notes
- The program compiles in the syntax and theme sets of [bat](#port-bat), which `build.sh` copies over
  upstream's prebuilt ones. The sets have no version tag: if bat uses another major version of the
  crate syntect, presenterm aborts at the first code block. When you bump either port, compare syntect
  in both `Cargo.lock` files.
- The `readelf` line fails the build unless the program links [oniguruma](#port-oniguruma)'s
  `libonig.so.5` and not the crate's own copy.
