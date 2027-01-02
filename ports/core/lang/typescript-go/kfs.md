## About
[typescript-go]{.idx} is the TypeScript compiler written in Go. [chromium](#port-chromium)'s build copies it
into its own source and runs it there. `/usr/bin/tsgo` runs it from the terminal.

## Flags
- `-tags=noembed` — Reads the `lib.*.d.ts` files from beside the program and does not compile them in. Chromium
  gives it its own set that way.
- `-X github.com/microsoft/typescript-go/internal/core.version=$version` — The version it reports.

## Notes
Keep the program and its `.d.ts` files together in `/usr/lib/typescript-go`. A copy elsewhere without them
stops with "this executable may be misplaced".
