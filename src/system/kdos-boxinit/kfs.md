## About
`kdos-boxinit` is process 1 inside a [box](../../../docs/kdos/03-architecture/packs-and-boxes.md#the-box).
It makes your user in the box, says when the box is ready, and collects finished processes. With
`--launch` it starts one application with
[its own process number](../../../docs/kdos/04-programs/kdos-appbox.md#the-tray-pids).
[kdos-appbox](#port-kdos-appbox) puts it into the box; you never run it yourself.

## Flags
- `-static-pie` — The program runs over a Debian `/usr`, which has no musl loader. Linked any other way it does
  not start.

## Notes
- **It must not exit or stop collecting processes.** If it exits, the box ends. Uncollected zombies fill
  the process table.
- **Print `container_setup_done` last**, unbuffered, after the account is written. The launcher waits for
  that line, and would otherwise run a program in a box without your user.
- **Use libkbase's `KB_BOX_PATH` for the search path.** kdos-appbox gives `podman exec` the same one.
- **The launched program must never run as root.** The child drops `CAP_CHECKPOINT_RESTORE`, takes your ids,
  and exits 126 if it cannot.
- **Between `clone3()` and the exec, make only system calls.** The C library still holds the parent's record
  of the thread there.
- **`EEXIST` moves the launch to the next pid.** Any other refusal, such as Docker's seccomp filter, falls
  back to `fork()` with a warning.
- **No shell.** The `KDOS_BOX_*` values must not reach a command line.
