## About

picocom is a small serial terminal, for the consoles of boards, modems and USB serial adapters.

## Flags

- `-DUUCP_LOCK_DIR` — locks the port in `/run/lock`, where [minicom](#port-minicom) looks too.
- `-DNO_CUSTOM_BAUD` — leaves out speeds that are not standard; musl names the termios fields they need differently, and the file does not compile.

## Patches

- `pinfo-prototype.patch` — declares `pinfo()` before its first use, which only a build with `UUCP_LOCK_DIR` compiles.
