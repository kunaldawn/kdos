## About

kdev-php is the plugin that teaches KDevelop, KDE's development environment, the PHP language. It
adds a parser and a semantic model of PHP. The model lives in KDevelop's DUChain, its store of
every declaration and where it is used. On top of that the plugin gives highlighting by meaning,
code completion, navigation, refactoring, the PHP manual as documentation, and a PHPUnit test
provider. It also installs KDevelop project templates for PHP.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. kpkg's
  English-only rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Silences CMake's warnings meant for the project's own developers.

## Notes

The plugin asks for KDevPlatform, from [kdevelop](#port-kdevelop), at its own major and minor
version, 6.0. KDevelop promises binary compatibility only between patch releases: its library
version changes with every minor release, and plugins are installed under a directory named for
it. So kdev-php is built from the same KDE Gear release as kdevelop, and the two move together.
Because a port depends on it, kdevelop is built in `43_toolkits`, ahead of `44_apps`, which holds
this plugin.

The parser is generated at build time from `php.g` by `kdev-pg-qt`, the parser generator from
[kdevelop-pg-qt](#port-kdevelop-pg-qt). The configure step looks for it as `KDevelopPGQt` 2.4 or
later, and otherwise requires the older `KDevelop-PG-Qt` 2.3 package. The port is 2.4.

The plugin installs headers and a `KDevPHP` CMake package. Only a KDevelop 5 build of Umbrello's
PHP importer would read them.
