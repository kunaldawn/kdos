## About

libsecret lets a program hand a password to the desktop's password store and ask for it back
later. It is the client library of the freedesktop Secret Service, the standard interface to such
a store. A program stores and looks up passwords with it, and libsecret sends those requests over
the session bus to whichever program owns `org.freedesktop.secrets`. The session bus is the D-Bus
message bus that the programs of one login session use to talk to each other. The package also
carries `secret-tool`, the same operations from a shell.

libsecret holds no Secret Service itself. In a Plasma session the provider is `ksecretd`, from
[kwallet](#port-kwallet). Where nothing provides one, as in a live session, every lookup fails
(see
[A login that typed no password leaves the wallet locked](../../../../docs/kdos/06-reference/known-gaps.md#a-login-that-typed-no-password-leaves-the-wallet-locked)).

[chromium](#port-chromium), [webkitgtk](#port-webkitgtk), [qtkeychain](#port-qtkeychain),
[kwallet](#port-kwallet), [gvfs](#port-gvfs), [remmina](#port-remmina) and many other programs
link it.

## Flags

- `export CFLAGS="$CFLAGS -include fcntl.h"` — include `<fcntl.h>` at the top of every C file.
  `secret-file-collection.c` uses `O_CREAT` and `O_RDWR` and includes only `<sys/file.h>` for
  them. glibc's `<sys/file.h>` pulls in `<fcntl.h>`, but musl's does not, and the build stops at
  the undeclared names. glibc and musl are two C libraries, and KDOS is built on
  [musl](#port-musl).
- `-Dcrypto=libgcrypt` — choose the library behind the transport encryption between libsecret
  and the Secret Service, here [libgcrypt](#port-libgcrypt). This is upstream's default. The
  other choices are GnuTLS or none.
- `-Dintrospection=true`, `-Dvapi=true` — generate the GObject introspection data and the Vala
  bindings, so Python, GJS and Vala programs can use the library. Both are upstream's defaults.
- `-Dmanpage=true` — build `secret-tool`'s manual page from DocBook with `xsltproc`. This is
  upstream's default, and it is why
  [libxslt](#port-libxslt), [docbook-xsl](#port-docbook-xsl) and [docbook-xml](#port-docbook-xml)
  are in `depends`.
- `-Dgtk_doc=false` — build no API reference. It is built with gi-docgen, which is not a port.
- `-Dbash_completion=enabled` — install `secret-tool`'s bash completion, and fail configure if
  [bash-completion](#port-bash-completion) is not found. Upstream's value is `auto`, which
  installs it only when bash-completion is found.
- `-Dtpm2=false` — build without the TPM2 Software Stack, which upstream leaves off.
- `-Dpam=false` — build no PAM module. PAM is the framework a system uses to check who is logging
  in. This is upstream's default. libsecret's module is a client of gnome-keyring-daemon's control
  socket, and there is no gnome-keyring port.
- `-Dtest_setup=disabled` — do not look for `dbus-run-session` to set up a test environment. The
  port runs no tests.
- `-Ddebugging=false` — build without upstream's debug code. This is the default.
