## About

fcitx5-m17n is the m17n engine for [fcitx5](#port-fcitx5), the program that turns keystrokes into
text a keyboard cannot type directly. It offers every input method of [m17n-db](#port-m17n-db),
run by [m17n-lib](#port-m17n-lib), as an fcitx5 input method named `m17n_<language>_<method>`.

It is how KDOS types the Indic scripts (Devanagari Inscript and phonetic layouts for Hindi,
Marathi and Nepali, Tamil 99, Bengali, Telugu, Kannada, Malayalam, Gujarati, Gurmukhi, Odia),
Sinhala, Thai, Lao, Khmer, Myanmar, Tibetan, Amharic and many more.

It is on the base image with both its libraries, so the live session can type them; see
[Input methods](../../../../docs/kdos/03-architecture/session.md#input-methods) for how fcitx5
reaches applications and which m17n methods a new account's profile names.

## Notes

The engine's configure step asks three things of other ports:

- Like [fcitx5-anthy](#port-fcitx5-anthy) and [fcitx5-hangul](#port-fcitx5-hangul), it asks for
  fcitx5's `TestFrontend` module with a `REQUIRED` `find_package` whether or not its tests are
  built. `REQUIRED` means the configure step stops when the module is missing. So it configures
  only against an fcitx5 built with `ENABLE_TESTING_ADDONS=On`.
- It names the lowest fcitx5 it builds against (5.1.13 for 5.1.9).
- Its configure requires m17n-lib's `m17n-gui` pkg-config module and m17n-db's `m17n-db` module,
  both `REQUIRED`.

The tests are off (`ENABLE_TEST=Off`).

kpkg does not unpack a `.tar.zst`, so `build.sh` unpacks the source archive itself.
