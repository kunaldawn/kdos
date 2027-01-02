## Notes

Keep `--enable-https`. mosquitto's `http_api` listener asks for TLS whenever it has a certificate,
and does not start with a library that has none.
