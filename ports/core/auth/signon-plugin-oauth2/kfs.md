## About

signon-plugin-oauth2 is the OAuth 1.0a and OAuth 2.0 authentication plugin for
[signond](#port-signond). With OAuth you sign in on a web service's own page, and the service
gives the program a token to act for you.

signond loads `liboauth2plugin.so` from `/usr/lib/signon` when a client asks for the `oauth2`
method. The plugin then runs the browser authorisation, the token exchange and the token refresh.
KDE's kaccounts-providers set up their accounts through it.

## Flags

- `CONFIG+=nomake_tests` — Upstream's switch that drops the `tests` subdirectory. Without it the
  test program in that directory would be built and installed.
