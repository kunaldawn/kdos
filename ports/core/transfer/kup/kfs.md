## About

Kup is Plasma's backup scheduler, on the Backups page of System Settings. A plan copies with
[rsync](#port-rsync) or [restic](#port-restic); `bup`, upstream's other engine, is not a port.

## Notes

- **`restic-backend.patch` is KDOS's restic support.** It works in the same repositories as
  `kdos backup`, so these rules must survive a rebase:
- Only snapshots tagged `kup` are ever removed.
- The password reaches restic through file descriptor 3, never an argument or a variable.
- A password file must be readable by its owner alone.
- The restic KIO worker reads with `--no-lock`, so it browses read-only media and works during a
  backup.
- KWallet, when it is off, says that it holds every key. Ask whether it is on before saying a
  password is stored.
- Upstream's stored default destination stays `~/.bup`, so saved plans read back unchanged.
- `never-run-plan.patch` hides "Last saved: Invalid date" for a plan that has never run.
- [libgit2](#port-libgit2) is linked even without bup.
- Rebuild the port with each Plasma release: its applet links [libplasma](#port-libplasma).
