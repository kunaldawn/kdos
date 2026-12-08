## Notes
The one advisory repology matches against 0.98.5, CVE-2026-2653, is open upstream and in this
build. The function `stl_check_normal_vector()` overflows a heap buffer on a crafted STL file
(upstream issue 65): a file made for the purpose takes it past the end of the memory it was given.

admesh has had no release since 0.98.5, upstream has committed no fix, and Debian leaves it
unfixed as a minor issue. The flaw is reached only by running `admesh` on such a file, because no
port links `libadmesh`.
