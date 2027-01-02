## About
The formula engine of [liborcus](#port-liborcus), the spreadsheet import library.
[labplot](#port-labplot) uses it too.

## Flags
- `boost_cv_rpath_link_ldflag=-L` — Otherwise boost.m4 writes `/usr/lib` into the library's `RPATH`,
  and the package lint warns.

## Patches
- `boost-1.89.patch` — Looks for a Boost.System header and not a library, because Boost 1.89 installs none.

## Notes
- The patch changes `m4/boost.m4`, so `autoreconf -fi` must follow it.
- Keep `series = 0.20`. labplot 2.12 finds no newer ixion. [liborcus](#port-liborcus) and
  [mdds](#port-mdds) are held with it, because ixion 0.21 requires `mdds-4.0`. Move the three
  together.
