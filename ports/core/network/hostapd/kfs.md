## About
hostapd makes a wireless card the access point of a network that stays up across reboots. It also
carries an EAP and RADIUS server. For a quick hotspot use Plasma's network applet instead. To set
one up, see
[An access point with hostapd](../../../../docs/kdos/02-user-guide/administration.md#an-access-point-with-hostapd).

## Flags
- `CONFIG_ACS=y` — Let `channel=acs_survey` pick the least busy channel.
- `CONFIG_IEEE80211AC=y`, `CONFIG_IEEE80211AX=y`, `CONFIG_IEEE80211BE=y` — Wi-Fi 5, 6 and 7.
- `CONFIG_SAE=y`, `CONFIG_OWE=y` — WPA3, and encryption on open networks.
- `CONFIG_RADIUS_SERVER=y` — Let other access points ask this one.
- `CONFIG_DEBUG_SYSLOG=y` — Build the `-s` option, which the init script passes.
- `CONFIG_INTERNAL_LIBTOMMATH=y` — Has no effect with `CONFIG_TLS=openssl`.

## Notes
`build.sh` writes the whole `.config`. What is not in the list is not built, whatever upstream's
`defconfig` says.

Never install the sample as `hostapd.conf`. `46_hostapd.sh`, which comes from `fs/`, starts the
access point as soon as that file exists.

NetworkManager must leave the card alone, or both drive it. The page above has the line.
