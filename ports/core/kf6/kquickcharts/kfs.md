## About

KQuickCharts is a QML module, `org.kde.quickcharts`, of charts drawn on the GPU, the graphics
processor. It offers line, bar and pie charts, and its `controls` part adds axis labels, legends
and grid lines. A chart takes its data from Qt item models or from plain value sources.

Each chart is a scene graph node, one entry in the tree of things Qt Quick draws, with its own
shaders, the small programs that run on the GPU. A chart that updates every second therefore
costs little. The graphs of Plasma's System Monitor and of [libksysguard](#port-libksysguard)'s
sensor faces are drawn with it.

## Notes

The configure step requires Qt Qml, Qt Quick, Qt Quick Controls 2 and Qt Shader Tools. The last
is needed because the module's shaders are compiled at build time with `qsb` from
[qt6-qtshadertools](#port-qt6-qtshadertools).

The example programs (`BUILD_EXAMPLES`) are off by default upstream and stay off. The source
carries no translations, so the recipe has no `KF_SKIP_PO_PROCESSING`.
