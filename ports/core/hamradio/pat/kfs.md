## About

Pat is an email client for Winlink, a system that carries email over amateur radio. It is written
in Go. Pat sends and receives Winlink messages in two ways:

- over a radio link: ARDOP through [ardopcf](#port-ardopcf), AX.25 packet, or VARA;
- over telnet to a Winlink server.

To read and write messages you use a web interface that Pat serves itself. The recipe's desktop
entry, the file that puts Pat in the application menu, runs `pat http --addr localhost:8083` in a
terminal. The interface is then at that address in a browser.

## Flags

- `-trimpath` — Strip the build machine's file-system paths from the binary, so the program does
  not record where it was compiled. The exported `GOFLAGS`, an environment variable of options
  that every `go` command reads, already carries it (see
  [go](../../../../docs/kdos/05-developer/writing-ports.md#go)), so on the command line it repeats
  that setting.
- `--addr localhost:8083` — This flag is in the desktop entry, not the build. It serves the web
  interface on port 8083 of the local machine only. Pat's default port is 8080, and 8080 to 8082
  are taken by the init scripts of kiwix-serve, kolibri and llama-server (`fs/etc/init.d`). On a
  machine running them the default port is in use, and `pat http` exits at once.

## Notes

The build sets no `libax25` tag. A tag is a word given to the Go compiler that switches an
optional part of a program on, and this one adds a transport that speaks the kernel's AX.25
sockets. The [linux](#port-linux) source KDOS builds carries no AX.25 protocol, so that transport
has nothing to talk to. Packet radio goes through the `ax25+agwpe` transport instead, which
connects to the AGW port of a soundcard modem such as [direwolf](#port-direwolf).

The web interface is compiled in from `web/dist` as upstream publishes it, which is built
JavaScript (see
[What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source)).

The Go modules, the libraries Pat depends on, are not downloaded at build time, because a build
has no network. They are prepared in advance:

1. `ports/fetch` runs `go mod vendor` against the release, which copies every module the program
   needs into a `vendor/` tree.
2. It packs the module `vendor/` tree into `pat-vendor-<version>.tar.xz`. The recipe holds this
   archive by a `sha256 =` line, like any other source.
3. `build.sh` unpacks the archive and builds with `-mod=vendor`, which tells Go to read the
   modules from `vendor/` (see
   [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).
