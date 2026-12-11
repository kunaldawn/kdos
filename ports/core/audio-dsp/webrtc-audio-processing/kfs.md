## About

webrtc-audio-processing cleans up microphone audio for calls. It is the audio processing module
of the WebRTC project, and it does three things: acoustic [echo cancellation]{.idx} (removing
the sound of your own speakers from your microphone), noise suppression and automatic gain
control (keeping the volume level steady). The code is copied out of the WebRTC source and given
a meson build for distributions to package.

In KDOS, the echo-cancel module of [pipewire](#port-pipewire), the WebRTC DSP element of
[gst-plugins-bad](#port-gst-plugins-bad), the chat client [dino](#port-dino) and
[easyeffects](#port-easyeffects) link it.

## Flags

- `--wrap-mode=nofallback` — Refuse every subproject fallback. A subproject is a copy of a
  dependency that meson builds itself when the system does not provide one. When `pkg-config`
  does not find Abseil, `meson.build` falls back to the `abseil-cpp` subproject its
  `subprojects/abseil-cpp.wrap` describes, builds it into the library and installs its headers
  beside the library's own. With fallbacks refused, a missing `abseil-cpp` port is a configure
  error naming the dependency, and the library always links the system Abseil that every other
  consumer of it compiles against. The
  [meson wrapper](../../../../docs/kdos/05-developer/writing-ports.md#meson)'s own default,
  `nodownload`, would still try the fallback and stop on the subproject's missing source.
- `-Dgnustl=disabled` — State that no GNU STL dependency is looked for. The option chooses
  Android's GNU STL as the C++ library and is read only when the host system is Android.
- `-Dinline-sse=true` — Compile the SSE and SSE2 code paths inline, assuming the processor has
  them, rather than adding `-DWAP_DISABLE_INLINE_SSE`. SSE and SSE2 are processor instructions
  that work on several numbers at once. The setting is upstream's default, and SSE2 is part of
  the x86_64 baseline.

## Patches

- `cstdint.patch` — Includes `<cstdint>` in `multi_channel_content_detector.h` and `trace_event.h`, which use `int64_t` and `uint64_t` without it. libstdc++ from GCC 15 on does not reach `<cstdint>` through `<memory>` or `<string>`, so the first file that includes either header fails to compile.
- `abseil-nullability.patch` — Spells every nullability annotation as the qualifiers `absl_nonnull` and `absl_nullable`, and keeps the `absl::Nonnull<T>` and `absl::Nullable<T>` templates only when `ABSL_LTS_RELEASE_VERSION` is defined and below 20250512: in the public `audio_processing.h`, in `make_ref_counted.h` and `scoped_refptr.h`, and in the AEC dump factory and `AudioProcessingImpl` declarations and definitions. Abseil has no such templates from its 20250814 release on, and the `abseil-cpp` port is newer, so without the patch neither the library nor a program including its public header compiles against it.

## Notes

- `-Dneon` is left at `auto`. NEON is the vector instruction set of ARM processors, and the
  option is decided by the processor, never by a library being present. It is on for aarch64,
  decided by a compile test of `arm_neon.h` on 32-bit ARM, and unavailable on x86_64.
- **An Abseil bump can break this port and its consumers.** The library's public header includes
  Abseil, so `pipewire`, `gst-plugins-bad` and `dino` compile against the same `abseil-cpp`
  headers. A change in how Abseil spells an annotation that the header uses reaches all of them.
