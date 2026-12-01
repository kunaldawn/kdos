## Notes
The one advisory repology matches against 3.0, CVE-2018-13410, is disputed and is not patched by
Alpine or Debian: it is an off-by-one in building the command that `zip -T -TT <cmd>` runs to
test an archive, and `-TT` exists to run whatever command its caller names, so whoever controls
its value already runs code. No KDOS program calls `zip` with `-TT`.
