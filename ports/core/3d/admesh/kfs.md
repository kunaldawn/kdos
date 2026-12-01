## Notes
The one advisory repology matches against 0.98.5, CVE-2026-2653, is open upstream and in this
build: `stl_check_normal_vector()` overflows a heap buffer on a crafted STL file (upstream issue
65). admesh has had no release since 0.98.5, upstream has committed no fix, and Debian leaves it
unfixed as a minor issue. It is reached only by running `admesh` on such a file; no port links
`libadmesh`.
