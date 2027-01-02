## Notes

The build is upstream's autoconf one, not its CMake one. Only autoconf gives the library a
versioned soname and compiles in `RAWWAVE_PATH`, without which every instrument plays silence.
