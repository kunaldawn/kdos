## Notes
repology, a website that tracks package versions across distributions and lists the security
advisories known for each version, matches one advisory against 3.0: CVE-2018-13410. It is
disputed, and neither Alpine nor Debian patches it.

The advisory is an off-by-one error in building the command that `zip -T -TT <cmd>` runs to test
an archive. `-TT` exists to run whatever command its caller names, so whoever controls its value
already runs code. No KDOS program calls `zip` with `-TT`.
