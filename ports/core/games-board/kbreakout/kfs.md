## Notes
The game loads `org.kde.games.core`, from [libkdegames](#port-libkdegames), and `QtQuick`, from
[qt6-qtdeclarative](#port-qt6-qtdeclarative), at run time. The build does not check for them. Without
one the window is empty.
