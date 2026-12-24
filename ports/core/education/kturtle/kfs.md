## About

KTurtle is KDE's educational programming environment, a program for learning to write code. You
write programs in TurtleScript, a Logo-like language whose commands can be typed in the learner's
language. The programs steer a turtle that draws on a canvas, and the code is highlighted as it
runs.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`, because the
  image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Requires [kdoctools](#port-kdoctools) for the
  handbook (the program's manual), which upstream builds only when it finds kdoctools.

## Notes

The desktop entry, the `.desktop` file that describes the program to the menu, is KDOS's own,
written over upstream's. Its `StartupWMClass` is `org.kde.kturtle`. That is the desktop file name
KAboutData sets and the window's Wayland app_id, the name by which a window identifies its
program, so the task manager can match the window to its entry.
