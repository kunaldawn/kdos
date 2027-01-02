## About
WeeChat is an IRC client for the terminal, extended by plugins and scripts. The port also builds
`weechat-headless`, a session without an interface for a relay client to attach to.

## Flags
- `-DENABLE_MAN=ON`, `-DENABLE_DOC=OFF` — Build the manual pages with
  [asciidoctor](#port-asciidoctor), and none of the HTML guides.
- `-DENABLE_NLS=OFF` — Build no message catalogues.
- `-DENABLE_CJSON=ON` — Build the relay's `api` protocol.
- `-DTCL_LIBRARY=/usr/lib/libtcl9.1.so` — Name the Tcl library, with `-DTCL_INCLUDE_PATH`, so that
  CMake does not search for it.
- `-DENABLE_PHP=OFF` — PHP is not a port.
- `-DENABLE_ENCHANT=ON` — Check spelling through [enchant](#port-enchant). The default links aspell.

## Notes
To drop a scripting language, switch off its plugin and take it out of `depends`. With the plugin
on, a missing language stops the build.

When [tcl](#port-tcl) moves to a new minor version, change `-DTCL_LIBRARY` with it.
