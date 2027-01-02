## Notes

`--with-libpcap`, `--with-libssh2`, `--with-libz` and `--with-libpcre` fall back to the bundled
copies when the system library is missing, so `depends` holds them to the system ones; the
directory spelling puts `-I/usr/include` ahead of libstdc++'s headers and breaks their
`#include_next`. `script.db` is regenerated after `jdwp-exec` and `jdwp-info` are removed, or
`--script default` names a script that is not there.
