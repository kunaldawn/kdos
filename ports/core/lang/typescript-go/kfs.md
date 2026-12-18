## About
TypeScript is a language that adds type annotations to JavaScript. [typescript-go]{.idx} is the
TypeScript compiler written in Go, the code base of TypeScript 7. Its command, `tsgo`, checks the
types in a TypeScript program and compiles it, like the `tsc` of the npm package.
[chromium](#port-chromium) is the reason for the port: its build copies the binary into its own
`third_party/typescript` tree and runs it there.

The program is installed as `/usr/lib/typescript-go/tsc`, beside the `lib.*.d.ts` declaration
files it reads. `/usr/bin/tsgo` is a symbolic link to it, so you can run the compiler by the name
`tsgo`.

## Flags
- `-trimpath` — Leaves the build directory's paths out of the binary. The exported `GOFLAGS`
  carries this flag already.
- `-tags=noembed` — Builds without the declaration files compiled into the binary.
  `internal/bundled/noembed.go` then reads them at run time from the directory of the executable's
  resolved path. It panics (stops with an error) with "does not exist; this executable may be
  misplaced" when `lib.d.ts` is not there. A caller with its own edited set of declaration files
  can place a copy of the binary beside them, which is what Chromium's build does.
- `-X github.com/microsoft/typescript-go/internal/core.version=$version` — Sets the version the
  compiler reports. `internal/core/version.go` declares it as a variable so that a build can set
  it this way.

## Notes
Before the program looks for the declaration files, it resolves its own path through symbolic
links. That is why the link in `/usr/bin` finds the files in `/usr/lib/typescript-go`. A copy of
the binary elsewhere, without the files beside it, panics with the message above.

`build.sh` unpacks the vendor bundle (the archive of the Go modules the build depends on) twice.
The second extraction writes the same files again and changes nothing.
