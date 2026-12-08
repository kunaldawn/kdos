## About

[HomeBank]{.idx} is a program for keeping track of your personal finances. It handles accounts,
scheduled transactions, budgets and reports, and keeps everything in a single `.xhb` file. It is
built on the GTK 3 toolkit. It imports bank statements as QIF, CSV and, through
[libofx](#port-libofx), OFX and QFX.

## Flags

- `--disable-nls` — Build and install no translations. The packager removes every non-English
  catalogue whatever configure is told (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so the switch saves build time and changes nothing else.
- `--with-ofx` — Import OFX and QFX statements through [libofx](#port-libofx). It is upstream's
  default. The flag does not make libofx required: when `libofx/libofx.h` is missing, configure
  turns the import off with only a message. The recipe's dependency on the port rules that case
  out.

## Patches

- `homebank-theme-files.patch` — adds two files the release tarball leaves out although its makefiles install them: `themes/Default/index.theme`, the description of HomeBank's private icon theme, and the symbolic icon `hicolor_status_scalable_prf-transaction-transfer-symbolic.svg`, which `themes/hicolor-symbolic/Makefile.am` lists. It also makes the `install-icons` rule of `themes/Default/Makefile.in` create the theme's directory before it copies `index.theme` into it.

## Notes

After the install, `build.sh` tests that `index.theme` and the transfer icon are in the package.
The build fails if either of the patched files was not installed.

configure requires libsoup 3, a library for making HTTP requests. HomeBank uses it only for the
currency-rate update, which fails offline and leaves the rates as entered.

`build.sh` writes the desktop entry, the file that puts a program in the application menu, with
`StartupWMClass=fr.free.mdoyen.HomeBank`. The window's Wayland app id, the name it reports to the
desktop, is its GApplication id, which is neither the entry's file name nor its last component.
Without the key the taskbar cannot match the window to its Start menu row.
