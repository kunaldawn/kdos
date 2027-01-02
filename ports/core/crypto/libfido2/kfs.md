## Notes

Upstream's `udev/70-u2f.rules` is not installed. It grants a `plugdev` group KDOS does not have and
sorts after `fs/etc/udev/rules.d/70-kdos-fido.rules`, so it would take back that file's grant.
`MANDOC_PATH` is pinned `OFF`, not to a `-NOTFOUND` value, which `find_program` searches again;
with mandoc found, the package gains HTML pages and follows build order.
