## About
StellarSolver finds where a photograph of the sky points, by matching its stars against an index. It
holds the code of SExtractor and astrometry.net. [KStars](#port-kstars) centres a telescope and
focuses a camera with it.

## Flags
- `-D USE_QT5=OFF` — Builds `libstellarsolver6.so`, against Qt 6.
- `-D BUILD_TESTER=OFF` — No test program; the four switches after it leave out the other programs.

## Notes
The index files are not in the package. KStars downloads them from its Ekos options.
