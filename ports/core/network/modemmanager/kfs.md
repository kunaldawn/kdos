## About
ModemManager drives mobile broadband modems: built-in cards, USB sticks and phones over Bluetooth.
[networkmanager](#port-networkmanager) makes the connection through it. To use `mmcli`, see
[Mobile broadband](../../../../docs/kfs/16-wiki/mobile-broadband.md).

## Notes
Keep the `rm` of the D-Bus activation file, which every build installs. `42_modemmanager.sh` starts
the daemon under the supervisor. With the file there, a call from NetworkManager would start a
second one, and the supervised one could lose the name and restart every five seconds.
