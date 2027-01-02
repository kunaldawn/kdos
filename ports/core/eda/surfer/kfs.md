## About

[Surfer]{.idx} shows the waveforms of a digital simulation, from VCD, FST and GHW files. `surver`
serves a trace from a remote machine to it.

## Notes

- **Two submodules are sources of their own.** The release archive holds `f128` and
  `instruction-decoder` empty, and cargo cannot resolve the workspace without them. Update `_f128`
  and `_idecoder` at each bump.
- **Make the vendor bundle by hand.** `ports/fetch` vendors from the first source alone, where those
  two are missing. Unpack both into the tree first, then follow
  [A bundle no tool writes](../../../../docs/kdos/05-developer/writing-ports.md#a-bundle-no-tool-writes).
- The `readelf` line stops a build that compiled its own zstd in place of linking
  [zstd](#port-zstd).
- The desktop entry is named after the app id in `main.rs`, and claims no MIME type: upstream's are
  GTKWave's own.
