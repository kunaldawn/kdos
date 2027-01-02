## Notes

- Naming `ASCIIDOCTOR_EXECUTABLE` renders the manual pages. Otherwise the package depends on whether
  asciidoctor is installed.
- That way installs only what it renders, so `build.sh` installs the `timew-day`, `timew-week` and
  `timew-month` pages from the tarball.
