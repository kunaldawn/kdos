## About

Kirigami App Components gives a Kirigami program its actions, their shortcuts, an editor to change
them and a searchable list. KeepSecret and Koko are built on it.

## Notes

Keep [kcoreaddons](#port-kcoreaddons), [kitemmodels](#port-kitemmodels) and
[kirigami](#port-kirigami) in `depends`. The QML imports them at run time, so the build does not
notice when one is missing.
