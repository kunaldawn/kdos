## About
The client library of the Secret Service, through which programs store and look up passwords, and
`secret-tool`. In a Plasma session [kwallet](#port-kwallet) is the provider; without one, every lookup
fails.

## Flags
- `export CFLAGS="$CFLAGS -include fcntl.h"` — One file takes `O_CREAT` from `<sys/file.h>`, which on
  musl does not include `<fcntl.h>`.
- `-Dbash_completion=enabled` — The default drops the completion when
  [bash-completion](#port-bash-completion) is missing.
