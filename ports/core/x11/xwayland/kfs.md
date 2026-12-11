## About

Xwayland lets programs written for X11, the older Linux display system, run on a Wayland desktop.
It is an X server, the program an X11 application connects to so that it can draw windows and
receive input. It runs as a client of a Wayland compositor, the program that puts every window on
the screen, and it draws each X11 window as a Wayland surface of its own.

In KDOS it is the one X server on the system. There is no Xorg server and nothing X on the login
path (the SDDM greeter runs on `kwin_wayland`). Every program that has no Wayland path runs on
Xwayland: Motif, Tk and Swing programs, [VLC](#port-vlc) 3, an X11-only application inside a box.

The compositor, [KWin](#port-kwin), starts it rootless when the first X11 client connects.
Rootless means each X11 window is a window of its own on the desktop. KWin is also the only port
that depends on this one. KWin's Xwayland support is optional at configure time, so the dependency
is what keeps it built in.

Xwayland is the one exception to the KDOS rule against X servers. What that carve-out allows and
what it keeps out is in
[Principles](../../../../docs/kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out).

The source is the X.Org server tree cut down to its Xwayland part, so the switches below are the
X server's own. The build does four things with them:

- It turns off every other server.
- It turns off every feature that needs something KDOS does not carry.
- It forces on the GPU paths an X11 client needs to get OpenGL.
- It points the keymap and font paths at the directories the KDOS ports install.

## Flags

- `-Dxvfb=false` — Does not build `Xvfb`, a virtual-framebuffer X server, one that draws into
  memory instead of onto a screen. The tree would otherwise install it beside `Xwayland`, and
  Xwayland is the only X server KDOS ships.
- `-Dsecure-rpc=false` — Leaves out the `SUN-DES-1` authorisation scheme, one of the ways an X
  server can check who is connecting. It needs Sun RPC, which comes from libtirpc or the C
  library. musl, the C library here, has no RPC, and the port does not depend on
  [libtirpc](#port-libtirpc). With the option on, configure would stop or link libtirpc, depending
  on whether libtirpc happened to be installed.
- `-Dxwayland_ei=false` — Builds no emulated-input support. XTEST is the X extension a program
  such as `xdotool` uses to send simulated key presses and pointer movement. With this support,
  Xwayland passes the XTEST requests of X clients to the compositor through libei, directly or
  through the remote-desktop portal. Without it they reach only other X clients. The default,
  `auto`, turns the support on whenever [libei](#port-libei) is installed, and libei is built in
  the same phase, so the result would depend on which of the two was built first. `false` takes
  the answer out of build order.
- `-Dlibdecor=false` — Draws no window decorations with libdecor. Xwayland uses them only when it
  runs rootful, as a single window holding a whole X desktop. The compositor runs it rootless
  only, where each X11 window is decorated by the compositor. As with libei, `auto` would follow
  whether [libdecor](#port-libdecor) happened to be built first.
- `-Dsystemd_notify=false` — Builds no `sd_notify` readiness call, the call a service makes to
  tell systemd it has started. KDOS has no systemd (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).
- `-Dxselinux=false` — Builds no SELinux extension. SELinux is a Linux security framework, and
  the extension needs its library. No libselinux port exists.
- `-Dglamor=true` — Renders the X server's drawing with OpenGL through EGL and GBM from
  [mesa](#port-mesa). This is upstream's default. It makes libxshmfence, libdrm and libepoxy
  required at configure time, but GBM is only looked for. Xwayland's GBM backend, which is also
  where its DRI3 buffer sharing lives, is compiled only when glamor is on *and* Mesa's `gbm` is
  found. Without `gbm`, configure carries on and leaves that backend out.
- `-Ddri3=true` — Builds the DRI3 extension, through which an X client's OpenGL or Vulkan driver
  shares buffers with the server instead of copying pixels. `true` makes a missing
  [libxshmfence](#port-libxshmfence), [libdrm](#port-libdrm) or `eventfd` stop configure. `auto`
  would quietly build without the extension.
- `-Dglx=true` — Builds GLX, the server side of OpenGL for X11, which is upstream's default.
  Without it the server offers no GLX extension, and an X11 client that asks for OpenGL through
  GLX gets none. This flag is half of a pair. Mesa, built with `-D glx=dri` behind libglvnd, is
  the other half. With GLX on, configure requires the `dri` and `gl` pkg-config files those two
  install; a pkg-config file tells a build where to find a library.
- `-Dsha1=libcrypto` — Takes SHA-1 from OpenSSL's libcrypto ([openssl](#port-openssl) is a
  dependency). SHA-1 is a hash function, which turns data into a short fixed-size fingerprint, and
  the server uses it to identify glyphs in the RENDER extension's glyph cache. Left on `auto`, the
  probe tries the C library, libmd, libsha1, nettle and libgcrypt before libcrypto and takes the
  first it finds. [libmd](#port-libmd) is a dependency of [libbsd](#port-libbsd), so the result
  would depend on what else was in the root.
- `-Dxkb_dir=/usr/share/X11/xkb` — Where the server reads the XKB keymap sources, the files that
  describe keyboard layouts. This is the directory [xkeyboard-config](#port-xkeyboard-config)
  installs.
- `-Dxkb_output_dir=/var/lib/xkb` — Where the server writes the keymaps [xkbcomp](#port-xkbcomp)
  compiles for it at run time. Upstream's default is `compiled/` inside `xkb_dir`, under `/usr`.
  This value keeps the server's own writes in `/var`, and the recipe's `install -dm755` creates
  the directory in the package.
- `-Dxkb_bin_dir=/usr/bin` — Where the server finds `xkbcomp`, which it runs for every keymap.
- `-Ddefault_font_path` — The core-font path compiled into the server. Core fonts are the ones
  the X server loads and draws itself when a client asks for them by name. The path is
  `/usr/share/fonts/misc/` and `/usr/share/fonts/75dpi/`, the two directories
  [font-misc-misc](#port-font-misc-misc), [font-cursor-misc](#port-font-cursor-misc) and
  [font-adobe-75dpi](#port-font-adobe-75dpi) install into. Upstream's default lists `misc`, `TTF`,
  `OTF`, `Type1`, `100dpi` and `75dpi` under the font-util root, most of which nothing in KDOS
  fills. A Motif or Xt program asks this server for `-misc-fixed` or `-adobe-helvetica`. A font
  directory inside a box is invisible to a server running outside it, so these host fonts are the
  only core fonts any X client has.
- `-Ddocs=false`, `-Ddevel-docs=false` — Builds none of the DocBook protocol and developer
  manuals. They need xorg-sgml-doctools, which is not a port. The `Xwayland(1)` and `Xserver(1)`
  manual pages are built either way.

## Notes

OpenGL through GLX needs both sides in place: this server's GLX and the GLX build of
[mesa](#port-mesa). If you turn GLX off here (`-Dglx=false`), or drop Mesa's GLX build, every X11
program that asks for OpenGL through GLX stops at start-up. Every Wayland program carries on
working.

An X11 client inside a box draws with its box's own Mesa over this server's DRI3. For boxed
programs, `-Ddri3=true` is the half that matters.

Most X11 programs under Xwayland have no input method, the helper used to type languages such as
Chinese or Japanese. Xwayland carries no text input for its X clients, and
[fcitx5](#port-fcitx5) is built without its XIM frontend. The one exception is a GTK 3 or GTK 4
program on the host, which loads the module from [fcitx5-gtk](#port-fcitx5-gtk) and reaches
fcitx5 over D-Bus; see
[Input methods](../../../../docs/kdos/03-architecture/session.md#input-methods).
