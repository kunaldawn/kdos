## About

firmware-mediatek is MediaTek's and Ralink's share of [linux-firmware](#port-linux-firmware), and the
Wi-Fi, Bluetooth and network-card firmware of the makers that have no port: Marvell, Texas Instruments,
Redpine, Atmel and the makers of small Ethernet cards. It is on the installation medium.

## Notes

The other makers' files are here because every installed machine already has this port. Give them a port
of their own only as the [linux-firmware](#port-linux-firmware) note allows. `replaces` names
firmware-misc so that this package can take the files from a machine whose firmware-misc still owns
them.
