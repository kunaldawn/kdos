## About

The System Versions page shows the two [root slots](../../../docs/kdos/06-reference/glossary.md#root-slot),
starts the other one for a trial, and holds the update settings. See
[System Versions](../../../docs/kdos/04-programs/kdos-settings.md#system-versions).

## Notes

- The page has no privilege. Each change is a call to `io.kdos.Slots1`, which
  [kdos-sysupdated](#port-kdos-sysupdated) serves. `io.kdos.Slots1.xml` is the contract: the tests build
  their server from it, so change both sides with it.
- The translation domain must equal the plugin id, `kcm_kdos_system`: the QML engine takes its domain
  from the id.
- The password prompt needs the session's polkit agent. Opened outside a session, the page says it was
  refused.
- An update location goes into one line of `/etc/kdos/update.conf`, so the page refuses a space or a
  control character.

**The prompt of "Start This Version Next Time" is a window of its own.** Drawn in the page it would block
only the page, and a click on the sidebar would throw it away. Three things keep that window right:

- **Its parent.** Qt would tie it to a hidden window, and a click on System Settings would cover it.
  `holdOver()` ties that hidden window to System Settings before the first opening. Do not change the
  prompt's own parent: hiding it to do so rejects the dialog.
- **Its size.** KWin offers to maximise a window whose smallest and largest sizes differ. `holdSize()`
  makes them equal. They must be set before the window appears, or a dead button stays in the title
  bar. No popup signal comes early enough, so the hook is the background's `Window.window`.
- **The second hold**, in `onOpened`. The size before that is not the settled one. This hold may only
  grow the window; one that shrinks it makes KWin offer maximise for a moment.

The prompt draws no dim of its own, because it could dim only the page. KWin dims the whole window, except
under software rendering.
