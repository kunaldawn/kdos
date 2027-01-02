## About

KHolidays knows the public holidays of most countries, and computes sunrise, moon phases and
seasons. The Plasma clock's calendar, [korganizer](#port-korganizer) and [merkuro](#port-merkuro)
use it.

## Notes

Keep `system-flexlexer.patch` while the source carries its own `FlexLexer.h`. That copy is older
than flex 2.7, and a scanner from a newer flex stops with "FlexLexer.h version mismatch".
