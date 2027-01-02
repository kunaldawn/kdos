## About
GNU make. The bootstrap builds it first, and this port takes over those files. Recipes use it without naming
it in `depends`, so it is installed at the start of `30_foundation`.

## Flags
- `--without-guile` — [guile](#port-guile) comes in `41_system`. A later rebuild of make would link it.
- `-std=gnu99` — The standard the bootstrap builds it with; it comes after the tree's `-std=gnu11` and wins.
