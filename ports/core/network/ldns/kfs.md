## Notes
GOST stays off: it needs an OpenSSL engine, which OpenSSL 4 cannot load. No port installs the
compiled-in trust anchor `/etc/unbound/root.key`, so `drill -S` needs `-k`.
