## About

System Versions is a page of System Settings, under System. An installed KDOS keeps two copies of
the system, slot A and slot B (see
[root slot](../../../docs/kdos/06-reference/glossary.md#root-slot)), and this page is where you see
what each one holds and choose which one starts next.

The page does three things:

- **It lists the two slots.** For slot A and slot B it shows the version, build date, tree commit
  and kernel each holds, and the state each is in (running, confirmed, on trial, failed).
- **It starts the other version once.** Its one button, "Start This Version Next Time", arms a
  one-boot trial of the other slot (see
  [trial boot](../../../docs/kdos/06-reference/glossary.md#trial-boot)). That is the previous
  version after an update, or the new one again after a rollback.
- **It holds the update settings.** The first is where `kdos update` takes a newer tree from: the
  KDOS releases, a folder or removable medium, or another address. The others are under
  "Installing software": the route `kdos update install` takes with no flag, and the route of what
  a build lacks. These are the `install =` and `build-deps =` lines of `/etc/kdos/update.conf`.
  Each is either prebuilt or built on this computer, and both are prebuilt by default.

Beside the settings the page shows what the update service reports: an update that is available,
one prepared in the other slot that Discover, KDE's software centre, has not yet installed, and
why the last one stopped. It opens Discover to act on it.

The page holds no privilege and touches no file of the boot state. Every change is a call to
`io.kdos.Slots1` on the system bus, the D-Bus message bus that programs use to reach system
services. [kdos-sysupdated](#port-kdos-sysupdated) serves that interface. Before it acts, it
authorises the call through polkit, the service that decides whether a user may carry out a
privileged action. The actions are `io.kdos.slots.try`, `io.kdos.slots.channel` and
`io.kdos.slots.install-route`, and each needs an administrator's password. A trial is
`kdos-bootctl try <slot> 1`, and a refusal from kdos-bootctl is shown in its own words.

The interface is described in `io.kdos.Slots1.xml` beside the recipe. That file is the contract
both sides are held to: the page's test fixture generates its adaptor from it, and kdos-sysupdated
serves the same members and keys.

## Flags

- `-D BUILD_TESTING=OFF` — Leaves the QtTest suites, the page's automated tests, out of the
  package. The tests start a fixture `io.kdos.Slots1` server on a private session bus and load the
  page offscreen. `testing/plasmatest.sh` does that in the development container; the package
  build has no session bus.

## Notes

The QML and the C++ share one translation domain, `kcm_kdos_system`, which is also the plugin id.
A translation domain is the name under which a program's translated text is looked up.
`KQuickConfigModule::mainUi()` sets the QML engine's domain to the plugin id, so a second name
would split the catalogue, the file that holds the translations, in two.

`X-DocPath` in `kcm_kdos_system.json` is `kdos/04-programs/kdos-settings.html#system-versions`.
That is the page's section of the KDOS book under `help:/`, and `testing/anchorcheck.py` checks it
against the book's headings. System Settings' Help button opens `help:/` followed by the key's
text. KIO's `help:` worker then finds the page through `/usr/share/doc/HTML/en/kdos`, the link
[kdos-doc](#port-kdos-doc) installs (see
[Help](../../../docs/kdos/04-programs/kdos-settings.md#help)).

**The Start This Version Next Time prompt is a window of its own.** System Settings shows a KCM,
a settings page such as this one, in a scene of its own beside its sidebar and footer. A dialog
drawn in the page's scene therefore blocks only the page, and a click on the sidebar goes through
and discards it. So the prompt is `popupType: QQC2.Popup.Window` with `modal: true`. That makes it
a window of its own and application-modal, so the rest of System Settings waits until it is
answered.

**Its parent.** A transient parent is the window a dialog belongs to; the window manager keeps the
dialog with it. Qt makes the prompt's window transient for the window of the item it is declared
in. For a KCM in System Settings that is QQuickWidget's offscreen window, which is never mapped
(shown on screen) and has no `xdg_toplevel`, the Wayland object that stands for an ordinary
window. The prompt would map with no parent, and a click on System Settings would raise System
Settings over its own modal prompt.

`SystemVersionsModule::holdOver()` prevents this. It sets the offscreen window's transient parent
to System Settings' top level before the prompt's first open. Qt's Wayland plugin resolves a
parent by walking transient parents to the nearest window with a shell surface, so the prompt is
mapped as a child of System Settings.

The prompt's own transient parent stays the offscreen `QQuickWindow`, for two reasons.
`QQuickPopupPrivate::adjustPopupItemParentAndWindow()` casts it to a `QQuickWindow` on every open
and close. And hiding and reshowing a mapped prompt to send a new parent rejects the dialog,
because `QQuickPopupWindow::hideEvent` closes a visible dialog.

**Its size, which keeps it from being maximised.** KWin, Plasma's window manager, offers maximise
to any `xdg_toplevel` whose minimum size is below its maximum. So
`SystemVersionsModule::holdSize()` sets both to the prompt's size and lifts them as it closes.

The timing matters. KWin offers or withdraws maximise every time the bounds change
(`handleMinimumSizeChanged()` and `handleMaximumSizeChanged()` each recompute the capabilities),
and a mapped window that loses its maximise button keeps a dead close glyph in its title bar. The
bounds that withdraw maximise therefore have to be on the `QWindow` before it is mapped. Qt's
Wayland plugin sends them with the shell surface's first commit, from
`QWaylandWindow::initWindow()` in `setVisible(true)`.

There is one place to set them in time. `QQuickPopupPrivate::adjustPopupItemParentAndWindow()`
creates the `QQuickPopupWindow` and shows it in one call, before `aboutToShow` is emitted, so no
popup signal comes between the two. The one hook is the background's `Window.window`. It changes
as the popup item is moved into the window's content item, just before `setVisible`, on every open
(`finalizeExitTransition()` takes the item out again on close).

The size at that moment is not the settled one. The popup's implicit size is no better, since the
content is laid out only in the new window. In the offscreen test the prompt is 432x16 there on
the first open and 432x76 on a reopen, and settles at 432x117. So the prompt is held again in
`onOpened`.

That re-hold grows the window, which keeps it unmaximisable. Qt sends both bounds in one commit,
and KWin's `XdgToplevelInterfacePrivate::apply()` applies the minimum before the maximum, so a new
minimum above the old maximum leaves no moment with room to resize. A re-hold that shrinks a
dimension has that moment, and reaches KWin as maximise offered and withdrawn on a mapped window.
The prompt's width is fixed at 24 grid units. Its height, when the window is mapped, is that of
its frame alone or less than its content needs, and it only grows from there. So the re-hold does
not shrink it.

The bounds are hints: neither Qt's Wayland plugin nor KWin's first configure clamps a size to
them. `QWindow` does, though. Every change of a bound fits the window into the bounds unless the
minimum exceeds the maximum in both dimensions. A hold moves the maximum first, which leaves the
window at the size it is held at. The release raises the minimum above every maximum before it
lifts both. Neither one resizes the window, and the plugin sends no bounds whose minimum exceeds
the maximum.

**Its dim and its minimise button.** As its own window the prompt's modal dim is transparent. The
page's scene is all a popup can dim, and a dimmed page beside a bright sidebar reads as a sidebar
still in use. Where effects run, KWin's Dialog Parent effect dims the whole window. Under software
rendering KWin reports the effect unsupported (`isEffectSupported("dialogparent")` is false on
llvmpipe) and nothing is dimmed. Minimise stays: KWin offers it to every transient, and minimising
a modal dialog minimises its main window too, so the prompt cannot be hidden on its own.

Applying a different update location or install route raises an administrator prompt. That prompt
needs the polkit agent of the Plasma session, the program that asks for the password, so a page
opened outside a session gets a refusal and says so. A location is written whole into one `tree =`
line of `/etc/kdos/update.conf`, so a path or an address containing a space or a control character
is refused before it is sent.
