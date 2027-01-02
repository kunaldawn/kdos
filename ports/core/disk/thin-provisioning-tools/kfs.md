## About
These tools check and repair the metadata of thin pools and disk caches. [lvm2](#port-lvm2) runs
`thin_check` and `cache_check` before it starts such a volume, and refuses the volume without them. The
initramfs carries both.

## Flags
- `--features io_uring` — The engine behind the hidden `--io-engine async`. The default engine does not use it.

## Notes
- **One program, many names.** `pdata_tools` picks the tool from the name it is run by. A bump that adds
  a tool needs its name in the loop.
- **Upstream's `make install` is not used**, because it builds again without `--offline`.
- **The manual pages need [gawk](#port-gawk)**, which the script calls by that name.
