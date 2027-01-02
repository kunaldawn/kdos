## Notes

Its zip reader includes `<unzip.h>`, which minizip installs under `/usr/include/minizip` while
`minizip.pc` names only `/usr/include`, so the build adds that directory to `CXXFLAGS`.
