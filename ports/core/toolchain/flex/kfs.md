## About
flex is a fast lexical analyser generator. A lexical analyser, or scanner, is the part of a
program that splits input text into tokens such as words, numbers and symbols. You give flex a set
of regular expressions and actions, and it writes a C scanner from them. It is the free
implementation of `lex`. It installs:

- `flex` and `flex++`;
- the `FlexLexer.h` header for C++ scanners;
- `libfl`, which supplies a default `main` and `yywrap` for scanners that do not define their own.

In KDOS it is a build-time tool for many ports. Most of them are the same ones that need
[bison](#port-bison): [linux](#port-linux), [mesa](#port-mesa), [nftables](#port-nftables),
[pam](#port-pam), [doxygen](#port-doxygen), [wireshark](#port-wireshark) and others.

## Notes
`build.sh` adds `lex` as a link to `flex`, and `lex.1` as a link to `flex.1`. flex's own install
makes neither. GNU make's built-in rules and many makefiles call the scanner generator `lex`
(make's default is `LEX = lex`). Without the link, such a build finds no command.

Like Bison, flex runs m4 while it generates a scanner. It calls m4 by the absolute path that
configure found, `/usr/bin/m4`, so [m4](#port-m4) is a run-time dependency.
