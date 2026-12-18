## About

Plasma Vaults are encrypted folders that you open and close from the system tray. The port's
working parts are:

- A module of the KDE daemon (`kded_plasmavault`), which creates, mounts and unmounts the vaults.
- The tray applet, which lists them.
- A Dolphin context-menu plugin, which opens a vault from its encrypted directory.

A vault can be tied to activities, and an offline vault turns networking off while it is open.
The encryption is [gocryptfs](#port-gocryptfs) over FUSE, the kernel interface that lets an
ordinary program provide a filesystem.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6NetworkManagerQt=ON` — Makes the build stop if the
  NetworkManagerQt framework, from [networkmanager-qt](#port-networkmanager-qt), is not found.
  Offline vaults use it to switch NetworkManager's networking off while they are open. Upstream
  links the framework only when it is found. Without it the wizard still offers an offline vault
  whose switch does nothing, so the network stays up while the vault is open.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The creation wizard makes gocryptfs vaults only. The import wizard also lists CryFS and EncFS,
whose tools are not ports, so importing a vault of either kind reports its backend program
missing.

Several entries in `depends` are there for run time, when a vault is used:

- `gocryptfs` is the program that mounts a vault.
- `fusermount3`, from [fuse](#port-fuse), unmounts it.
- [kded](#port-kded) provides `kded6`, which loads the module at login.
- [kirigami](#port-kirigami) is for the applet.

The configure's search for `gocryptfs` is a run-time note and changes nothing in the build.

Closing a vault that a program still uses offers to force it closed. The module asks
[lsof](#port-lsof) which processes hold files under the mount point, and ends each one with
`SIGKILL`, the signal a process cannot refuse, through [libksysguard](#port-libksysguard). lsof
is in `depends` for that run-time call. Without it the forced close reports that it cannot list
the applications.
