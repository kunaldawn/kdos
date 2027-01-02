## Notes
`-include time.h` goes in `CFLAGS`, not `CPPFLAGS`, which cmake ignores; `libj1939.h` uses
`struct timespec` without including `<time.h>`.
