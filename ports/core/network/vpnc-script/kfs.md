## About

vpnc-script is a shell script that finishes the network setup of a VPN, a private network reached
through an encrypted tunnel. openconnect runs it when a tunnel comes up or goes down. The script
sets the tunnel's addresses and routes with `ip`, and writes the tunnel's DNS servers, the
machines that turn host names into addresses.

The port installs it as `/usr/share/vpnc-scripts/vpnc-script`, the path openconnect is built to
call.

## Notes

The source is that one script, fetched from a pinned commit, so there is nothing to compile.

The script's header puts it under the GPL-2.0 or any later version and does not include the
licence text, so kpkg finds none. The last line of `build.sh` installs iproute2's
`/usr/share/licenses/iproute2/COPYING`, the GPL-2.0 text, which is there because `iproute2` is in
`depends`.
