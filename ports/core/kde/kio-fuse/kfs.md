## About

kio-fuse mounts KIO locations as an ordinary filesystem, so a program that knows nothing of KIO
can open a file on an `sftp:`, `smb:`, `webdav:` or other KIO URL by path. KIO is the KDE library
that reaches files by URL, with a worker process for each kind of location. FUSE is the kernel
interface that lets an ordinary program provide a filesystem.

When a KDE application hands a remote file to such a program, this happens:

1. KIO asks kio-fuse for a local path over D-Bus (`org.kde.KIOFuse`), the message bus that
   programs use to call one another.
2. kio-fuse mounts the location under `$XDG_RUNTIME_DIR/kio-fuse-<random>/`.
3. kio-fuse serves reads and writes through the matching KIO worker.

xdg-desktop-portal-kde and plasma-workspace rely on it to pass remote files to applications that
are not KDE's. The daemon, the background program that does the work, is
`/usr/lib/libexec/kio-fuse`. It mounts through `fusermount3` from [fuse](#port-fuse), a helper
that is setuid: it runs with root's rights whoever starts it.

## Flags

- `-D BUILD_WITH_QT6=ON` — Build against Qt 6 and KDE Frameworks 6. ECM is KDE's set of CMake
  helpers, and its `QtVersionOption` picks the Qt version from the ECM version a project asks
  for. This project asks for a version older than Frameworks 6, so without the flag ECM would
  pick Qt 5 and KF5, which KDOS does not have.

## Notes

The daemon is started by D-Bus activation: the bus starts it the first time KIO asks for a mount.
The service file that upstream generates names both an `Exec=` line and a `SystemdService=` line.
The session bus on KDOS runs without systemd activation, so it uses the `Exec=` line.

The install also puts a systemd user unit under `/usr/lib/systemd/user`, and a `tmpfiles.d` rule
that keeps systemd's cleaner away from the mount points under `/run/user`. KDOS has neither
systemd nor that cleaner (see
[No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)), and the package lint
refuses `usr/lib/systemd`, so `build.sh` removes both directories.

The kernel's FUSE driver is built into the KDOS kernel, so no module needs loading before the
first mount.
