## About

KDecoration3 is the library that window decorations are written against. A window decoration is
the title bar, its buttons and the frame that KWin, Plasma's window manager, draws around every
window that does not draw its own.

A decoration is a plugin, and this library is the interface between the plugin and KWin. KWin
loads the decoration plugins through it. [breeze](#port-breeze), [oxygen](#port-oxygen) and
[aurorae](#port-aurorae) are such plugins. The library has no window of its own and links
nothing but Qt and [ki18n](#port-ki18n).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the translations of the decoration button
  tooltips, which the package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Patches

`sandbox-badge.patch` lets a decoration find out whether its window belongs to a sandboxed
application. It adds `DecoratedWindowPrivateV5`, whose three accessors give a decoration the
sandbox engine, app id and instance id of its window's client. It exposes them, with
`isSandboxed()`, as constant properties of `DecoratedWindow`.

The patch is one of three that work together. [kwin](#port-kwin) implements the new interface
with its own `sandbox-badge.patch`, and [breeze](#port-breeze) draws a box glyph from it. Both
are built against this patched port and do not compile against an unpatched one.

The change is additive: it adds to the interface and takes nothing away. A decoration built
before it still loads, and a compositor that implements only the earlier interface answers empty
strings. It is to be proposed upstream with the KWin and Breeze halves.

## Notes

The port installs two libraries:

- `libkdecorations3`, which a decoration plugin links.
- `libkdecorations3private`, the compositor's side of the interface, which KWin links.

The private one makes no compatibility promise from one Plasma release to the next. KWin and
the decoration plugins are therefore built against the same version of this port.
