## About

ModemManager finds and drives cellular modems, the devices that connect a computer to a mobile
phone network. It handles built-in WWAN cards, USB modems, and phones that offer dial-up
networking over Bluetooth. [networkmanager](#port-networkmanager) makes the connection through it.
The command `mmcli` shows a modem's state, unlocks its SIM and reads its messages; see
[Mobile broadband](../../../../docs/kfs/16-wiki/mobile-broadband.md).

`ModemManager` is started at boot by `/etc/init.d/42_modemmanager.sh`, after polkit and before
NetworkManager. It is never started by D-Bus activation, the mechanism by which the message bus
starts a program when something first calls its name; see
[How polkit and ModemManager are started](../../../../docs/kdos/03-architecture/security-model.md#how-polkit-and-modemmanager-are-started).

## Notes

The recipe deletes
`/usr/share/dbus-1/system-services/org.freedesktop.ModemManager1.service`, the D-Bus activation
file that the build installs whatever its options.

NetworkManager calls the name `org.freedesktop.ModemManager1` as it starts. With the file in
place, that call would make the system bus start a second ModemManager outside the supervisor,
the program that starts a service and restarts it when it exits. Whichever of the two lost the
name would exit. If the supervised one lost, it would be restarted every five seconds without
ever getting the name.

Without the file the call is refused, and `42_modemmanager.sh` waits until ModemManager holds the
name before `42_networkmanager.sh` runs.
