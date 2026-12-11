## About

tessdata-eng is the trained data tesseract needs to read anything. tesseract is the program that
recognises text in images, and it can only read a language or script it has a trained model for.
This port installs two models from the `tessdata_fast` set under `/usr/share/tessdata`:

- `eng`, the English model;
- `osd`, the orientation and script-detection model.

## Notes

The two sources are the raw `.traineddata` files, which carry no licence text. They are published
under the Apache-2.0 licence, and that licence asks for its text to travel with the data. So the
last line of `build.sh` installs the Apache-2.0 text from
`/usr/share/licenses/openssl/LICENSE.txt`, which OpenSSL ships verbatim.

OpenSSL is in `30_foundation`, an earlier build phase, so every tree that builds this port has
that file.
