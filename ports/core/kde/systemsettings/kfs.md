## About

System Settings is the window where you change how the desktop behaves. It hosts KDE's settings
modules (KCMs), each of which is one settings page supplied as a plugin.

System Settings lists the modules that every installed package registers under
`/usr/lib/qt6/plugins/plasma/kcms/systemsettings*`. It groups them into categories, searches
them, and opens one by name (`systemsettings kcm_kscreen`).

The modules themselves come from the packages that own each subject:
[plasma-workspace](#port-plasma-workspace), [plasma-desktop](#port-plasma-desktop),
[kwin](#port-kwin), [powerdevil](#port-powerdevil) and the rest, and KDOS's own.

The package also installs a KRunner plugin that finds a settings page by name.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the interface translation catalogues in `po/`.
  kpkg removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes the configure step stop if
  [kdoctools](#port-kdoctools) is not found. The handbook is built with it. Upstream looks for it
  as an optional component and, when it is missing, skips the handbook quietly.
- `-Wno-dev` — Silences the CMake warnings that are meant for the project's own developers.

## Patches

Both patches help people who use a screen reader, a program that speaks what is on the screen, or
who move around the window with the keyboard.

`page-stack-accessible.patch` reports System Settings' two unnamed page stacks as plain
containers instead of layered panes, so a screen reader passes over them. A page stack is a
widget that holds several pages and shows one at a time. The first is the window's page stack,
the `QStackedWidget` that SettingsBase sets as its central widget. Without the patch, the Orca
screen reader speaks it as "layered pane 0 items" after the window title whenever a window opens.
The second is KPageView's page stack, which Orca speaks the same way before the first control on
every Tab or Shift+Tab into a settings page.

The patch does this with an accessibility factory, the code that tells a screen reader what kind
of thing a widget is. The factory matches a `QStackedWidget` only when SettingsBase is its
parent, so every other stacked widget in a module keeps its role. The patch is to be offered
upstream as a merge request against plasma/systemsettings.

The KPageView stack's role could be set in [kwidgetsaddons](#port-kwidgetsaddons)' KPageView
instead, for every KPageView in every application. That change is not taken here. `kcmshell6`
carries the same factory for its own dialog in [kcmutils](#port-kcmutils)'
`kcmshell-page-stack-accessible.patch`.

`sidebar-list-focus.patch` names the sidebar's two lists for a screen reader. The category list
is named "Settings categories", or "Search results" while a search is typed. A category's page
list is named by the category's title ("Colors & Themes"). The patch also names each section
heading of the category list by its full text, '&' included ("Security & Privacy"). Without it,
the heading's button type would strip the '&' as a mnemonic marker. Entering a list gives its
current item the focus, so the list's name and then that item are read. The item takes the focus
with no Tab reason, which keeps the style's own focus ring off.

The patch draws a frame in the theme's focus colour around the current item while its list holds
the active focus that the keyboard brought there. A Tab entering the window gives the active
focus to the list, and the list, not the item, records how the focus came. Every focus entry into
a list turns the frame on, whether by Tab, Backtab, an arrow key or the Right or Enter that opens
a category's pages, unless a pointer press on a sidebar item caused it. A press marks the sidebar
in `SideBarItem.qml` until the event loop has run the click it ends in, and turns off the frame
of the list it lands in. The list losing the active focus turns the frame off too. A mouse click
on an item therefore draws no frame, and Space keeps it. A click on the empty space below the
items that brings the focus back from a page shows the frame, since no item sees that press.

Tab keeps the order upstream gives it. Tab from a page's Help button returns to the sidebar, or
to the list when the sidebar is on a category's page list, and Tab from a list returns to the
page. The patch changes Shift+Tab. Shift+Tab from a page reaches the Show menu button, then
Search on the first column (Back on the second), then leaves the sidebar for the page's Help
button. To do that, the search field hands its Backtab to `systemsettings.focusPrevious()`, as
the Back button does. Upstream instead binds it to a `KeyNavigation.left` that the field does not
have, which lets the focus wrap inside the sidebar to the list.

The announcement itself on entering the list comes from
[qt6-qtdeclarative](#port-qt6-qtdeclarative)'s `quickwidget-focus-accessible.patch`. This patch
too is to be offered upstream as a merge request against plasma/systemsettings.
