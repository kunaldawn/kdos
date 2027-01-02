## About
FreeDV is digital voice for short-wave amateur radio, through the sound card. It keys the transmitter
through [hamlib](#port-hamlib). The port also builds freedv-backend, its codec, with the copies of RADE,
Opus and RNNoise that it needs.

## Flags
- `-DFETCHCONTENT_FULLY_DISCONNECTED=ON` — Downloads nothing; the backend comes from
  `-DFETCHCONTENT_SOURCE_DIR_FREEDV_BACKEND`.
- `-DRADE_C_URL="$_rade_src"`, `-DOPUS_URL`, `-DRNNOISE_URL` — Variables of `backend-local-sources.patch` that name
  the unpacked sources.
- `-DUSE_STATIC_DEPS=FALSE`, `-DBOOTSTRAP_WXWIDGETS=FALSE`, `-DUSE_STATIC_LIBRESSL=FALSE` — The ports, and not static
  copies that CMake downloads.
- `X86_AVX2_CFLAGS="-mavx -mfma -mavx2 -Wno-error=incompatible-pointer-types"` — Opus's own value, with that error
  made a warning.
- `CXXFLAGS="$CXXFLAGS -Wno-error=array-bounds"` — GCC 16 gives a false warning on wxWidgets' drawing code, and
  upstream uses `-Werror`.

## Patches
- `rade-opus-no-model-download.patch` — Runs `autoreconf` for RADE's Opus, because its `autogen.sh` downloads the
  model.

## Notes
- **Use Make, never Ninja.** The Opus and RNNoise builds contain a literal `$(MAKE)`.
- **The model weights are separate sources.** `build.sh` copies them into the Opus and RNNoise trees
  before configure. Each commit and hash is a helper in the recipe, and they move together.
- **`librade.so` is copied by hand.** Upstream installs it only on macOS, and `freedv` does not start
  without it.
