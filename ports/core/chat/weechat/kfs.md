## About
WeeChat is a chat client that runs in a terminal. It is built around IRC (Internet Relay Chat, a
text chat protocol), and plugins and scripts extend it. The relay plugin lets a remote interface
or another WeeChat attach to a running session, and scripts in Python, Perl, Ruby, Lua, Tcl and
Scheme add the rest.

The port builds:

- `weechat`, the client itself, which draws its interface with curses, a library for text
  interfaces in a terminal;
- `weechat-headless`, which runs with no interface, in the style of a daemon (a program that
  works in the background);
- every plugin upstream ships except the PHP and JavaScript ones;
- the manual pages;
- a desktop entry that opens the client in a terminal as *IRC*.

Two libraries supply the cryptography. SASL is a standard framework for authentication, the step
in which a client proves who it is to a server, and it offers several mechanisms.

- [gnutls](#port-gnutls) provides TLS, which encrypts a network connection, and the ECDSA
  mechanism of IRC SASL.
- [libgcrypt](#port-libgcrypt) provides the encryption of secured data and the hashing behind
  the SCRAM mechanisms of IRC SASL.

## Flags
- `-DLIBDIR=/usr/lib` — Sets WeeChat's own name for the library directory. The plugins go in
  `$LIBDIR/weechat/plugins`. The recipe gives the value although it matches upstream's default
  under the `/usr` prefix.
- `-DENABLE_MAN=ON`, `-DENABLE_DOC=OFF` — Builds the manual pages, which are generated with
  [asciidoctor](#port-asciidoctor), and leaves out the HTML guides (the user's guide, the plugin
  API reference, the scripting guide and the rest). Upstream's default for both is off.
- `-DENABLE_NLS=OFF` — Builds no message catalogues, the files that hold an interface's
  translations. The interface is in English, and the build needs no gettext, the tool set that
  compiles those catalogues. Upstream's default is on; the tree's
  [language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)
  would remove the catalogues in any case.
- `-DENABLE_HEADLESS=ON` — Also builds `weechat-headless`, which runs a session with no interface
  so that a relay client can attach to it.
- `-DENABLE_ZSTD=ON` — Turns on Zstandard compression, which WeeChat uses for rotated log files
  and for relay messages.
- `-DENABLE_CJSON=ON` — Turns on the relay's `api` protocol, an HTTP REST API. Its JSON is read
  and written with [cjson](#port-cjson).
- `-DENABLE_SCRIPT=ON`, `-DENABLE_SCRIPTS=ON` — The first builds the script manager (`/script`).
  The second allows the scripting plugins as a group; each language below is switched on its own.
- `-DENABLE_PYTHON=ON`, `-DENABLE_PERL=ON`, `-DENABLE_LUA=ON`, `-DENABLE_RUBY=ON`,
  `-DENABLE_GUILE=ON` — Build the Python, Perl, Lua, Ruby and Scheme plugins, against
  [python3](#port-python3), [perl](#port-perl), [lua](#port-lua), [ruby](#port-ruby) and
  [guile](#port-guile).
- `-DENABLE_TCL=ON`, `-DTCL_LIBRARY=/usr/lib/libtcl9.1.so`, `-DTCL_INCLUDE_PATH=/usr/include` —
  Builds the Tcl plugin. The other two flags name the library and the header directory of
  [tcl](#port-tcl), so that CMake's `FindTCL` module is not left to search for them.
- `-DENABLE_PHP=OFF` — Builds no PHP plugin. It is on by default upstream, and PHP is not in the
  tree.
- `-DENABLE_JAVASCRIPT=OFF` — Builds no JavaScript plugin, which needs the V8 engine. Upstream's
  default is off as well.
- `-DENABLE_SPELL=ON`, `-DENABLE_ENCHANT=ON` — Build the spell checker and have it work through
  [enchant](#port-enchant). Upstream's default, with `ENABLE_ENCHANT` off, links aspell directly.

## Notes
Removing a scripting language from `depends`, the recipe's list of the packages it needs, makes
the build fail. It does not leave that language's plugin out. Each scripting plugin that is
switched on finds its language with a `REQUIRED` CMake lookup, which stops the build when the
language is missing, and the Tcl one stops on a missing library with an error. To drop a
language, switch its plugin off as well.
