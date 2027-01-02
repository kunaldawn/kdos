## About

Kirigami Addons is KDE's set of ready-made [Kirigami](#port-kirigami) parts: form cards, date
pickers, dialogs, tables and settings pages. Many applications of KDE Gear and Plasma use it. It has
its own release schedule, outside the KDE Frameworks and Gear sets.

## Notes

An application imports it at run time. One whose `depends` does not name it still builds, and then
fails when it opens its window.
