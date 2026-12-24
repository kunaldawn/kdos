## About
[Requests]{.idx} is an HTTP client library for Python. A program uses it to fetch pages and talk
to web services. It handles sessions, cookies, redirects, authentication, and verification of TLS
certificates.

It is pure Python, so it has no compiled code. The modules it imports when it runs are ports of
their own in `depends`, the recipe's list of ports that must be installed before this one builds:

- [python3-charset-normalizer](#port-python3-charset-normalizer)
- [python3-idna](#port-python3-idna)
- [python3-urllib3](#port-python3-urllib3)
- [python3-certifi](#port-python3-certifi)

Through certifi it trusts the system's CA bundle, the file of root certificates that TLS
certificates are checked against.

## Notes
A SOCKS proxy (`socks4://`, `socks4a://`, `socks5://` or `socks5h://`) goes through urllib3's
`contrib.socks`, which needs PySocks. requests tries that import when it is itself imported.
When the import fails, requests raises `InvalidSchema: Missing dependencies for SOCKS support`
only once a request is sent through such a proxy.

[python3-pysocks](#port-python3-pysocks) is a port, but it is not in requests' `depends`, so it
is present only where something else has installed it.
