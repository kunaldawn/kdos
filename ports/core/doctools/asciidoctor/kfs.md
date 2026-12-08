## About

Asciidoctor converts AsciiDoc, a plain-text way of writing documents, into HTML, DocBook and
manual pages. It is a Ruby program, installed as a gem, which is Ruby's package format.

KDOS uses it at build time. Ports whose manual pages are written in AsciiDoc generate them with
it. The ports that name it in `depends` include `perf`, `bpftrace`, `wireshark`, `weechat`,
`newsboat`, `git-lfs`, `keepassxc` and `ccache-manual`.

A build that looks for `asciidoctor` on `PATH` uses it whenever it is there. For that reason
[Manual pages](../../../../docs/kdos/05-developer/writing-ports.md#manual-pages) has every port
whose pages come from it name it in `depends`.

## Flags

- `GIT_DIR` — Set to a directory that does not exist while `gem build` runs. The gemspec, the
  file that describes the gem, lists the gem's files with `git ls-files`. It falls back to every
  file in the tree only when that prints nothing. Run from inside a Git checkout, `git ls-files`
  answers for that checkout and not for the unpacked source. With `GIT_DIR` pointing nowhere it
  prints nothing wherever the build directory sits, and the gem's file list comes from the
  unpacked tree.
- `--local` — Install the `.gem` file the build has made, and never contact a gem server.
- `--ignore-dependencies` — Install without resolving any other gem. asciidoctor declares no
  runtime dependencies, so this skips a lookup that would find none.
- `--no-user-install` — Install into the given directory, not a per-user gem directory under
  `$HOME`.
- `--no-document` — Generate no rdoc or ri documentation for the gem.
- `--install-dir` — The gem repository to install into. It is `$PKG` followed by Ruby's default
  gem directory, which `ruby -e 'print Gem.default_dir'` prints, so the installed gem lands where
  the system's `ruby` looks for gems.
- `--bindir` — Where the `asciidoctor` command goes: `$PKG/usr/bin`. rubygems writes a small Ruby
  stub there that loads the gem.

## Notes

The recipe builds a gem from the source tree and installs from that file. It does not copy `lib/`
into place. The result is a real installed gem: `gem list` shows it, and the `asciidoctor` command
is rubygems' own stub.

`build.sh` then does two more things:

- It deletes the gem repository's `cache/` directory, which would hold a second copy of the gem as
  a `.gem` archive.
- It installs the manual page from `man/`, which `gem install` leaves inside the gem.
