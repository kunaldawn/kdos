## About
This port is the system's trust store for TLS, the encryption behind `https`. When a program
connects to a server, the server proves who it is with a certificate, and a certificate authority
is an organisation that signs such certificates. The port holds the root certificates of the
certificate authorities Mozilla trusts to issue server certificates, as one PEM bundle. PEM is the
text format for certificates, with each one between a `BEGIN CERTIFICATE` and an `END CERTIFICATE`
line.

The bundle is generated at build time rather than downloaded ready-made:

- The port pins `certdata.txt`, the list of roots, from a release tag of NSS, Mozilla's
  cryptography library. The port's version is that NSS release.
- It converts that file with curl's `mk-ca-bundle.pl`, taken from a pinned curl release. The
  converter heads each certificate with its name and a `# Fingerprint (SHA-256):` line, text
  outside the `BEGIN`/`END` lines that every TLS library skips.
- The two helpers `_tag` and `_curl` in `kpkgbuild` hold the tag and the curl version.

The package installs:

- the Mozilla bundle as `/usr/share/ca-certificates/mozilla.pem`;
- an empty `/etc/ca-certificates/trust-source/anchors/` for local roots, the ones you add yourself;
- the `update-ca-certificates` command;
- the links `/etc/ssl/certs/ca-certificates.crt` and `/etc/ssl/ca-bundle.crt`.

The file every OpenSSL program actually reads, `/etc/ssl/cert.pem`, is not in the package:
`postinstall.sh` writes it on the installed system. How OpenSSL, GnuTLS, NSS and Python each find
these anchors, and how to add a root of your own, is in
[TLS trust anchors](../../../../docs/kdos/03-architecture/security-model.md#tls-trust-anchors).

## Flags
- `-n` — `mk-ca-bundle.pl`: do not download `certdata.txt`, use the one in the current directory.
  The build has no network, and the file is a verified source of the recipe. `build.sh` first
  renames it from `certdata-<version>.txt` to `certdata.txt`, the name the script expects.
- `-f` — Rebuild the bundle even if `certdata.txt` matches the previous run's.
- `-q` — Print no progress.
- `-d` — The URL `certdata.txt` would be fetched from. With `-n` nothing is fetched. The recipe
  passes the pinned NSS tag's URL because the script still writes it into the bundle's header, so
  the header names the exact source.

## Notes
`mk-ca-bundle.pl` heads its output with a line `## Certificate data from Mozilla as of: <date>`.
With `-n` that date is `certdata.txt`'s modification time on the build machine, not anything
recorded in the source. Left in, it would make two builds of the same sources differ, so
`build.sh` deletes the line. `grep -q 'BEGIN CERTIFICATE'` then stops the build if the conversion
produced no certificate at all.

The converter drops every root that has already expired when it runs. A rebuild after a root
expires therefore ships one fewer, even though the sources have not changed.

`certdata.txt` is under MPL-2.0, and the source carries no copy of the licence. It has only the
notice in its first four lines, which says where the text is. `build.sh` installs those lines as
`/usr/share/licenses/ca-certificates/NOTICE`.

`/etc/ssl/cert.pem` is written by `postinstall.sh` rather than shipped. A file the package owned
would be replaced on every upgrade and lose the local roots appended to it.

`update-ca-certificates` is the command that writes it. Run it again after adding or removing a
local root. Two details of how it works:

- It builds the bundle in a temporary file and renames it into place, so no reader sees half a
  bundle.
- It skips, with a warning, any file in the anchors directory that holds no PEM certificate. A DER
  file, which is a certificate in binary form, is one of those.
