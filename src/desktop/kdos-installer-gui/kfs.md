## About
Install KDOS, the graphical installer, is a window over `kinstall`, which does all the work. What its
pages show is in
[The graphical installer](../../../docs/kdos/04-programs/kinstall.md#the-graphical-installer).

## Flags
- `-D KDOS_KINSTALL=/usr/bin/kinstall` — pkexec matches this path exactly, so it must be the `exec.path` of `io.kdos.installer.policy`.

## Notes
**Decide nothing here.** The disks, the plan and the packages come from `kinstall --dump`, which the
bootstrap builds, so it is not in `depends`.

**The menu entry and the polkit rule go to `/usr/share/kdos/installer`**, where nothing reads them.
The live medium's boot script puts them in place. An installed machine must have neither.

**Use the sizes the root probe found.** A probe as the user finds less. Every later plan gets root's
two sizes, and a probe asked for while the root one runs waits.

**Detach a root process that is no longer wanted.** Destroying its `QProcess` holds the window until
it ends.

**The keyboard layout needs KConfig's change notice** as well as `~/.config/kxkbrc`. KConfig sends none
for a file opened by its full path, and KWin then keeps US keys for the passwords.

**When `kdos hardware --json` fails, leave its list out.** It must never hold **Next**.
