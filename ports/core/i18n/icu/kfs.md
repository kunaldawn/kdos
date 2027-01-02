## About
ICU gives programs Unicode and locale services: character properties, sorting, text boundaries, dates and
time zones. [harfbuzz](#port-harfbuzz), [libxml2](#port-libxml2), boost, Qt, the web engines and
[nodejs](#port-nodejs) use it.

## Notes
`series = 78` holds the port, because nodejs does not build against ICU 79. V8's generator
`gen-regexp-special-case` aborts with `Check failed: ch <= 0xffff`. Move the series when nodejs has V8's
fix, `RemoveSupplementary`. The hold is in `ports/holds-v0.3` too.

Keep the last line of `build.sh` and the version in its path. nodejs copies `zoneinfo64.res` from
there, so that its two time-zone databases agree.

Use the tag archive's sources. They hold the locale data as text, which needs [python3](#port-python3) to
compile.
