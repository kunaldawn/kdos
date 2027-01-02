## About

[Requests]{.idx} is the HTTP client library of Python. It trusts the system's CA bundle, through
[python3-certifi](#port-python3-certifi).

## Notes

A SOCKS proxy needs [python3-pysocks](#port-python3-pysocks), which is not in `depends`. Without it
a request through such a proxy raises `InvalidSchema`.
