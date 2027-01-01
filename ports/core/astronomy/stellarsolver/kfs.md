## About
StellarSolver is a library that works out where a photograph of the sky points, by matching the
stars in it against an index of the sky; that is called *plate solving*. It finds the stars with
SExtractor's code and matches them with astrometry.net's, both inside the library, so neither
program has to be installed. [KStars](#port-kstars) uses it to centre a telescope and to focus a
camera.

## Flags
- `-D USE_QT5=OFF` — Builds the library against Qt 6, under the name `libstellarsolver6.so`.
- `-D BUILD_TESTER=OFF` — Installs no test program. The four switches after it leave out the batch
  solver, the demonstrations, the tests and the command-line programs.

## Notes
The index files are not in the package. A program that solves a photograph names the directories
that hold them; KStars downloads them from its Ekos options, into its own data directory.
