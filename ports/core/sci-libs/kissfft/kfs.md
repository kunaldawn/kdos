## About
KISS FFT is a small Fourier transform library. [dragon-media-backend](#port-dragon-media-backend)
draws its sound spectrum with it.

## Flags
- `-D KISSFFT_TEST=OFF`, `-D KISSFFT_TOOLS=OFF` — Both are on by default and need more ports.

## Notes
Keep `float` and no OpenMP: both change the library's name, and dragon-media-backend looks for
`kissfft-float.pc`.

The source is a commit, not a release, because only later commits fix CVE-2026-41445. The version
checker cannot offer the next release. When upstream tags one after 131.2.0, move to it by hand.
