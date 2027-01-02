## About
The Qt project's IDE for C++, QML and Python. Its code model runs the [clang](#port-clang) port's
`clangd`. Help starts empty, because no port installs Qt's documentation.

## Flags
- `-DBUILD_WITH_PCH=OFF` — Use no precompiled headers.
- `-DWITH_QMLDESIGNER=OFF` — Leave out the visual Qt Quick editor.
- `-DQTC_USE_INTERNAL_TASKTREE=ON` — Use the bundled TaskTree; the Qt ports have no such module.
- `-DBUILD_EXECUTABLE_CMDBRIDGE=OFF` — A remote helper, built with Go once for each platform.
- `-DBUILD_PLUGIN_CLANGFORMAT=OFF` — Leave out the plugin that links `libclangFormat`.
- `-DBUILD_PLUGIN_COPILOT=OFF` — This and the six `BUILD_PLUGIN_` switches after it leave out the
  front ends to online services.
- `-DBUILD_HELPVIEWERBACKEND_QTWEBENGINE=OFF` — Show help with litehtml, which needs no web engine.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_Clang=ON` — This, and the same for `LibArchive`, `yaml-cpp` and
  `elfutils`, stops configure on a missing library. Otherwise a bundled copy is used, or the
  profiler loses DWARF unwinding.

## Notes
- Do not turn off Code Paster. The version-control plugin names it, and configure stops without it.
- `build.sh` writes the menu entry. `StartupWMClass` must stay `org.qt-project.qtcreator`, the
  window's app_id.
