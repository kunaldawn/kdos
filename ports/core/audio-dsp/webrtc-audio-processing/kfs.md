## About

webrtc-audio-processing is WebRTC's audio module as a library: [echo cancellation]{.idx}, noise
suppression and automatic gain for microphones. [pipewire](#port-pipewire)'s echo-cancel module,
[gst-plugins-bad](#port-gst-plugins-bad), [dino](#port-dino) and [easyeffects](#port-easyeffects)
link it.

## Flags

- `--wrap-mode=nofallback` — stop when `abseil-cpp` is missing, instead of trying to build a private
  copy.

## Patches

- `cstdint.patch` — Includes `<cstdint>` in two headers that use its types; GCC 15 and later no longer include it by another way.
- `abseil-nullability.patch` — Spells the nullability annotations `absl_nonnull` and `absl_nullable`, because Abseil has no `absl::Nonnull<T>` templates from 20250814 on.

## Notes

The public header includes Abseil. An `abseil-cpp` bump that changes an annotation can therefore
break this port and everything that links it; rebuild them together.
