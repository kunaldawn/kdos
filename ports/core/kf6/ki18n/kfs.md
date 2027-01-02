## About

KI18n is KDE's translation library, over gettext. It also names countries and finds their time
zones. Nearly every KDE port depends on it, also for its CMake macro `ki18n_install()`.

## Notes

[iso-codes](#port-iso-codes) is needed at run time only. Without it nothing fails, and programs have
no country names.

The configure writes the path of `python3` into the installed `KF6I18nMacros.cmake`, which a later
build uses when it finds none itself.
