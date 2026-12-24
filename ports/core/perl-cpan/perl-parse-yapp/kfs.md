## About

Parse::Yapp is an LALR parser generator written in Perl. A parser generator reads a grammar, a
formal description of a language, and writes the code that reads text in that language. Parse::Yapp
is the Perl counterpart of yacc, the classic Unix parser generator: its `yapp` program compiles a
grammar into a Perl parser module.

In KDOS it is a build dependency of samba, whose IDL (interface definition language) compiler
`pidl` is built with it.

## Notes

The source keeps its licence in the `COPYRIGHT` section of `lib/Parse/Yapp.pm`. That section grants
use under the terms of Perl itself (the GPL or the Artistic License), and the source ships the text
of neither.

The last lines of `build.sh` therefore install three files under
`/usr/share/licenses/perl-parse-yapp`: that module, the `README`, and perl's own
`/usr/share/licenses/perl/Copying`, which is the GPL text and is there because `perl` is in
`depends`.
