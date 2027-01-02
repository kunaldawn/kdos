## About

sddm-kcm is the Login Screen page of System Settings, for the theme, the automatic login and copying
your Plasma settings to the greeter.

## Notes

"Apply Plasma Settings" writes to the home of the account named `sddm`, and fails without one.

The build does not check for the page's QML modules, and a missing one leaves the page blank. Keep
[kirigami](#port-kirigami), [qt6-qtmultimedia](#port-qt6-qtmultimedia) and
[kitemmodels](#port-kitemmodels) in `depends`.
