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

tar xf "$PORT_SRC/$name-$version.tar.gz"

install -Dm644 DroidSansFallback.ttf $PKG/usr/share/fonts/droid/DroidSansFallback.ttf
install -Dm644 NOTICE $PKG/usr/share/licenses/$name/NOTICE

install -dm755 $PKG/etc/fonts/conf.d
cat > $PKG/etc/fonts/conf.d/67-droid-fallback.conf <<'XML'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE fontconfig SYSTEM "urn:fontconfig:fonts.dtd">
<fontconfig>
  <match target="scan">
    <test name="family"><string>Droid Sans Fallback</string></test>
    <edit name="lang" mode="assign"><langset><string>und</string></langset></edit>
  </match>
  <alias>
    <family>sans-serif</family>
    <accept>
      <family>Noto Sans CJK KR</family>
      <family>Droid Sans Fallback</family>
    </accept>
  </alias>
  <match target="pattern">
    <test name="family"><string>serif</string></test>
    <edit name="family" mode="append">
      <string>Noto Sans CJK JP</string>
      <string>Droid Sans Fallback</string>
    </edit>
  </match>
  <match target="pattern">
    <test name="family"><string>monospace</string></test>
    <edit name="family" mode="append">
      <string>Noto Sans Mono CJK KR</string>
      <string>Droid Sans Fallback</string>
    </edit>
  </match>
</fontconfig>
XML
