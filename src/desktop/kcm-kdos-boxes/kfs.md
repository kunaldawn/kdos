## About

Two programs over one library. `kdos-boxes`, the Boxes application, makes a
[box](../../../docs/kdos/06-reference/glossary.md#box) and looks after it. The Boxes page of System
Settings shows what each box may do, and changes it: see
[Boxes](../../../docs/kdos/04-programs/kdos-settings.md#boxes).

## Notes

- Neither program writes anything about a box or calls podman. Every change is a run of `kdos-box` or
  `kdos-appbox`, as the user.
- The page reads `kdos-box list --json`. The application also reads `bases`, `apps` and `snapshots`.
- A box is made by `kdos-box create`, `clone` or `import` with `--wait --progress=json`. Cancel sends
  it SIGTERM and waits for its exit: only that exit says the half-made box is gone. Never SIGKILL it.
- podman gives no total for a download, so the progress bar is indeterminate and counts parts.
- A box's limits are edited on the page alone. The application links to it.
- The application keeps running without a window while a box is made or packages are installed, says
  how it ended in a notification, and then quits.
- Most settings take effect only when the box is made again, so the page shows a Recreate banner. It
  remembers its own changes, and finds the others in the `!` lines of `kdos-box profile`. That report
  wins where the two differ.
- Recreating a box that is not a [pack](../../../docs/kdos/06-reference/glossary.md#pack) deletes what
  was written in it. The confirmation must say so.
- Never offer to delete the settings of an installed store application whose box is not made:
  `kdos-box remove --purge` releases the image the application runs from.
- Attach each confirmation dialog to the window's overlay. Declared in a `SimpleKCM` it finds no
  application window, and opens out of view behind its own dim.
- The page's translation domain must equal the plugin id, `kcm_kdos_boxes` (the application's is
  `kdos-boxes`): the QML engine takes its domain from
  the id.
- The tests build the real `kdos-box` with that port's own `build.sh`, so a change there can break them.
