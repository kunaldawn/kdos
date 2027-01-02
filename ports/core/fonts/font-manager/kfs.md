## About

Font Manager shows, compares, enables and disables the installed fonts. Its second program, Font
Viewer, previews one font file and installs it for you.

## Flags

- `-Dsearch-provider=false` — only GNOME Shell reads it.
- `-Dwebkit=false` — leaves out the Google Fonts browser, the one part that uses the network and WebKitGTK.
- `-Dyelp-doc=false` — the help needs yelp-tools, which is not a port.
- `-Dreproducible=true` — otherwise the library holds the path of the build directory.

## Notes

`build.sh` writes both desktop entries itself, for two reasons:

- The window's app id is the long `com.github.FontManager` name. Upstream's `StartupWMClass` is
  another, so the window would not match its entry.
- Only the viewer claims font files. The MIME types must be the canonical names, such as `font/ttf`;
  an alias never matches.
