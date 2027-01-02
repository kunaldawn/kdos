## About

KQuickCharts is a QML module of line, bar and pie charts drawn on the graphics card. Plasma's System
Monitor and [libksysguard](#port-libksysguard)'s sensor faces use it.

## Notes

The configure stops without [qt6-qtshadertools](#port-qt6-qtshadertools), whose `qsb` compiles the
shaders.
