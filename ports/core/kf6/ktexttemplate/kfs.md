## About

KTextTemplate is a string template engine: it takes a text with placeholders in it and fills them
in to produce the finished text. Its template language is in the style of Django's. A template has
variables, filters, `{% if %}` and `{% for %}` tags and inheritance, and it is rendered against a
context of Qt values, which supplies the value for each variable.

[kdevelop](#port-kdevelop) fills its file and project templates with it, [rocs](#port-rocs) links
it, and KDE PIM's message themes are rendered through it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Qml=ON` — Make Qt Qml, from
  [qt6-qtdeclarative](#port-qt6-qtdeclarative), a requirement, so the configure step stops when it
  is absent. Upstream looks for it as optional and, when it finds it, builds the scriptable tags
  and filters, which are written in JavaScript. Without it they are left out, with only a line in
  the configure summary to say so.

## Notes

The source carries no translations, so the recipe has no `KF_SKIP_PO_PROCESSING`.
