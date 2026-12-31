#!/bin/bash
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   KD's Homebrew Linux Distro
# ---------------------------------

export CGO_ENABLED=0
cd dnscrypt-proxy
go build -mod=vendor -ldflags "-s -w" -o dnscrypt-proxy
install -Dm755 dnscrypt-proxy "$PKG/usr/bin/dnscrypt-proxy"
install -Dm644 example-dnscrypt-proxy.toml \
	"$PKG/usr/share/doc/dnscrypt-proxy/example-dnscrypt-proxy.toml"
