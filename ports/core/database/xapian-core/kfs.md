## Notes

`sed` in `depends` is GNU sed. configure filters `include/xapian/version.h` with a `0,/re/`
address, a GNU extension; a sed without it writes the header empty and fails the compile on
`XAPIAN_DOCID_BASE_TYPE`.
