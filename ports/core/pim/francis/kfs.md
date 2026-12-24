## About

Francis is a Pomodoro timer, a tool for working in timed stretches with breaks between them. It
alternates focus periods with short and long breaks, draws the time left as a ring, and announces
each change through a desktop notification.

It is a Kirigami application from KDE's convergent set. Kirigami is KDE's toolkit for
applications that work at any screen size. On the desktop Francis is drawn through
[qqc2-desktop-style](#port-qqc2-desktop-style).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The English-only
  rule that applies to every package would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

[knotifications](#port-knotifications), [kirigami](#port-kirigami) and qqc2-desktop-style are
in `depends`, the recipe's list of the ports this one needs, for run time:

- Francis sends its notifications from QML, the language its interface is written in, through
  the `org.kde.notification` module. The configure step, where CMake checks what the build needs,
  does not look for that module.
- The program selects the `org.kde.desktop` Qt Quick style unless the environment variable
  `QT_QUICK_CONTROLS_STYLE` names another.
- The interface imports `org.kde.kirigami` when it runs. Of the three, Kirigami alone is also
  required by the configure step.
