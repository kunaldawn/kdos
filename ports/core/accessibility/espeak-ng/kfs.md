## About

eSpeak NG is the speech synthesiser of KDOS: Speech Dispatcher's one voice, and the one BRLTTY speaks
with at the text console.

## Flags

- `--with-pcaudiolib=yes` — plays the sound for `espeak-ng "text"` and for BRLTTY.
- `--with-mbrola=no`, `--with-sonic=no` — neither library is a port.
- `ac_cv_header_valgrind_memcheck_h=no` — keeps the result the same whether Valgrind is installed or not.

## Notes

- Both `make` lines set `src_speak_ng_LDFLAGS` to upstream's value without `-static`.
  `--disable-static` leaves no static `libespeak-ng` to link.
- Without `close-audio-when-idle.patch` BRLTTY holds the sound card from its first word on, and
  PipeWire cannot use it.
- `RONN=no` and `KRAMDOWN=no` keep a Markdown converter in the build root from changing the package.
