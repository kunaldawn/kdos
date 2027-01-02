## About

Every input method of [m17n-db](#port-m17n-db) for [fcitx5](#port-fcitx5): the Indic scripts, Thai,
Khmer, Myanmar, Tibetan, Amharic and more. It is on the base image, so the live session can type
them.

## Notes

The engine needs an fcitx5 built with `ENABLE_TESTING_ADDONS=On`, even with its own tests off. It
also names the oldest fcitx5 it accepts, so update that port first.
