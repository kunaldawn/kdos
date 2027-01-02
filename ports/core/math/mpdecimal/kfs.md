## About
mpdecimal does decimal arithmetic at any precision. [python3](#port-python3)'s `decimal` module is built on
it.

## Notes
python3 does not stop when it cannot find this library. It warns and builds a copy from its own source.
To see which one it used, look for `libmpdec` in `readelf -d` of `_decimal`'s `.so` file.
