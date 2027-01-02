## About

`kded6` is the session daemon that runs KDE's background modules, such as [kio](#port-kio)'s trash
notifier and Plasma's keyboard layout module. [plasma-workspace](#port-plasma-workspace) starts it
with the session.

## Notes

`build.sh` removes the systemd unit. The D-Bus service file starts `kded6` without it.

[kdoctools](#port-kdoctools) is optional upstream. Without it the manual page is missing.
