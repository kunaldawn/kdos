## About

Plasma Browser Integration joins a web browser to Plasma: media keys, downloads in notifications, and
tabs in KRunner.

## Notes

Firefox installs no unsigned extension, so the package carries Mozilla's signed build as a second
source, and its version may be behind the one in the archive. `build.sh` puts it in
[firefox-esr](#port-firefox-esr) and [librewolf](#port-librewolf).

Keep `INSTALL_CHROME_MANIFEST` off: it makes Chromium download the extension.

`build.sh` deletes the Flatpak module, which makes eight empty directories in every home at login.
