## About

jfsutils makes, checks and tunes IBM's JFS filesystem. [gparted](#port-gparted) runs its tools.

## Patches

- `format-security.patch` — Prints messages as text, not as a format string.
- `musl-fix-includes.patch` — Always includes `<paths.h>`, which musl's `<mntent.h>` does not.
- `jfsutils-include-sysmacros.patch` — Includes `<sys/sysmacros.h>`, for `major()` and `minor()`.
- `missing-stdinth.patch` — Includes `<stdint.h>`.
- `gcc-10.patch` — Makes globals defined in several files `static`, which GCC 10 and later refuse to link.
- `fflush-stdout.patch` — Shows the "Continue?" prompt before waiting for the answer.
- `gnu-basename.patch` — Defines the GNU `basename()`, which musl lacks.

## Notes

configure stops without `<uuid/uuid.h>`, from [util-linux](#port-util-linux).
