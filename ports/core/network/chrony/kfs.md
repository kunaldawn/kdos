## Notes
`configure` is hand-written and ignores an option it does not know, so a new flag is checked against
`./configure --help`. Its probes fall back silently, so `depends` is what keeps NTS (gnutls, nettle)
and chronyc's line editing (libedit).
