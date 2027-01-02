## About
Double-entry accounting from a plain-text journal. `ledger` only reads the file and prints balances
and reports.

## Flags
- `-I$SRC/lib/utfcpp/v4/source` — Without it the unit tests, which are built, fail on
  `'utf8' has not been declared`.
- `-DBUILD_DOCS=ON` — Build the Info manual.
- `-DUSE_GPGME=ON` — Read an encrypted journal through [gpgmepp](#port-gpgmepp).
- `-DBOOST_REGEX_UNICODE_RUNS=1` — The probe does not compile with the tree's GCC and answers no.
  Names outside ASCII would then match only byte by byte.

## Notes
- configure takes libedit, or else readline. The `grep` after it stops the build without
  [libedit](#port-libedit), so the prompt is always the same.
- Run `ninja doc` before the install, which copies the `.info` file without building it.
- The menu entry is hidden, because `ledger` without a journal exits at once.
