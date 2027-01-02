## About

KDecoration3 is the library between KWin and the plugins that draw window frames, such as
[breeze](#port-breeze) and [aurorae](#port-aurorae).

## Notes

`sandbox-badge.patch` is one of three. The patches of the same name in [kwin](#port-kwin) and
[breeze](#port-breeze) use the interface it adds and do not compile without it.

`libkdecorations3private` keeps no compatibility between releases, so KWin and every decoration
plugin are rebuilt when this port moves.
