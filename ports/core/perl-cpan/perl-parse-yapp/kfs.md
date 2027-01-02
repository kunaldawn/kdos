## About

Parse::Yapp writes a Perl parser from a grammar, as yacc does for C. samba's IDL compiler is built
with it.

## Notes

The source has its licence only inside `lib/Parse/Yapp.pm`. So `build.sh` installs that file and the
GPL text from perl's own package, and `perl` must stay in `depends`.
