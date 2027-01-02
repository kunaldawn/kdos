## About
[Vala]{.idx} is a language that reads like C#, and its compiler, `valac`, translates it to C. dino, deja-dup and
font-manager are written in it. libadwaita, vte and other libraries describe themselves to it with
`vapigen`.

## Flags
- `--disable-valadoc` — It needs [graphviz](#port-graphviz), which is built in a later phase, and configure
  stops without it.
