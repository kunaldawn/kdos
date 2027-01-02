## About
Reads Apple's Keynote, Pages and Numbers files. [calligra](#port-calligra)'s Keynote import uses it.

## Flags
- `--with-mdds=3.0` — configure looks for `mdds-2.1` by default. Change the value together with
  [mdds](#port-mdds).
- `--disable-tests` — The tests need CppUnit.

## Notes
[gperf](#port-gperf) is in `depends` although the release carries its output: a timestamp can make
`make` generate the files again.
