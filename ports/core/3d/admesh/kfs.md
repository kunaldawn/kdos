## Notes
CVE-2026-2653 is open upstream and in this build: a crafted STL file overflows a heap buffer. Only the
`admesh` command reaches it, because no port links `libadmesh`. Look for a fix at the next release.
