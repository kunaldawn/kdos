## About

Plasma Browser Integration connects a web browser to the Plasma desktop. It is the
native-messaging host behind the Plasma Integration browser extension: a program outside the
browser that the extension exchanges messages with.

With the extension installed:

- a browser's media playback appears in the media controls and answers the media keys;
- its downloads appear in the notifications;
- its open tabs and history are searchable in KRunner;
- its tabs are listed in the task manager's context menu;
- a page can be shared through [purpose](#port-purpose).

The host is `plasma-browser-integration-host`. The browser starts it from the manifest this
package installs, a small file that names the host program.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Tells the build not to compile the interface translations.
  Every KDOS package is English-only, so the packaging rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D INSTALL_CHROME_MANIFEST=OFF` — Installs no Chromium extension policy. Turned on, the option
  adds a policy file under `/usr/share/chromium/extensions` and another under
  `/usr/share/google-chrome/extensions`. Those files make the browser download the extension from
  the Chrome Web Store at its next start. Off is upstream's default. The recipe names it because
  it is the one switch in the build that would reach the network.

## Notes

The manifest is installed once per browser family, each a copy of the same file naming the host:

- `/usr/lib/mozilla/native-messaging-hosts/` for [firefox-esr](#port-firefox-esr), beside
  [keepassxc](#port-keepassxc)'s;
- `/usr/lib/librewolf/native-messaging-hosts/` for [librewolf](#port-librewolf);
- `/etc/chromium/native-messaging-hosts/` for [chromium](#port-chromium);
- the Chrome, Edge and Waterfox locations, which upstream always writes.

None of these manifests does anything until the browser has the extension, so the package carries
the extension too. It is AMO's signed build of the Plasma Integration extension (AMO is
addons.mozilla.org, Mozilla's add-on site), a second source of the recipe. `build.sh` installs it
as `distribution/extensions/plasma-browser-integration@kde.org.xpi` for
[firefox-esr](#port-firefox-esr) and [librewolf](#port-librewolf). Each of those browsers installs
it into every new profile at the profile's first start, as an ordinary add-on that the person can
disable or remove.

It is the signed 2.1, not the 2.2 in the tarball's `extension/` directory, because Firefox
installs no unsigned extension and `xpinstall.signatures.required` stays on. Nothing reaches the
store at run time.

The task manager's tab list goes through LibTaskManager from
[plasma-workspace](#port-plasma-workspace). The KRunner tab and history search go through the two
D-Bus runners installed under `/usr/share/krunner/dbusplugins`, search plugins that KRunner
reaches over D-Bus, the message bus desktop programs talk over.

Upstream builds two kded modules, small plugins that the KDE daemon loads in every session. The
one the package keeps is a reminder, which offers the extension once a supported browser is used.
`build.sh` deletes the second, `browserintegrationflatpakintegrator.so`. At every login that
module writes a host wrapper under `~/.var/app/<id>` for eight Flatpak browsers, whether or not
any of them is installed. KDOS has no Flatpak, so the module would only leave eight empty
application trees in every home. The build has no switch for it.
