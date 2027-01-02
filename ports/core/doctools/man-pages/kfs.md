## Notes

A page another port installs is removed with `rm` without `-f`, so a page upstream drops or renames
fails the build. The subsection directories (`man3type`, …) fold into their base section, because
mandoc's `man FILE` never looks in them.
