## About

help2man writes a manual page for a program from the text that program prints for `--help` and
`--version`. It is a Perl script.

In KDOS it is a build tool and nothing else. libgpiod, libqmi, libmbim, speech-dispatcher,
verilator, z3 and the other ports that depend on it run it on the programs they have just built,
to make the manual pages they install (see
[Manual pages](../../../../docs/kdos/05-developer/writing-ports.md#manual-pages)).

A port does not lose a feature when help2man is missing; its build fails. A Makefile rule that
pipes a program's `--help` into `help2man` exits 127 when the script is missing. That is the
shell's exit code for a command it cannot find, and it fails the build.

## Flags

- `--disable-nls` — Builds help2man without its support for manual pages in other languages. That
  support has two parts. One is the message catalogues, the files of translated messages, for
  help2man's own text. The other is `bindtextdomain.so`, a library loaded into a program before it
  starts so that the program reads its message catalogues from the build tree, which lets help2man
  capture its translated `--help`. Without this flag, configure turns the support on by itself
  whenever it finds the Perl module `Locale::gettext`, `msgfmt`, `dlsym` and `bindtextdomain`
  together. KDOS wants only English pages: the package step removes every translated manual page
  directory (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
