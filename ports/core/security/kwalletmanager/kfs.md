## About

KWalletManager is the front end to KDE's wallet, the store where the desktop keeps passwords. You
use it to look at what the wallet holds and to change it. It lists the wallets, opens one to
browse, add, edit and delete its folders and entries, imports and exports wallets, and shows a
tray icon while a wallet is open. It also installs the wallet page of System Settings
(`kcm_kwallet5`).

Everything it shows comes over D-Bus from the wallet daemon in [kwallet](#port-kwallet). D-Bus is
the message bus that programs on one machine use to talk to each other, and a daemon is a program
that runs in the background. The program is installed as `kwalletmanager5`, the name upstream
keeps.

## Flags

- `-D BUILD_DOC=ON` — build the handbook through [kdoctools](#port-kdoctools), which is then a
  required package. The option is on by default upstream. The recipe names it so that the
  handbook cannot drop out.
- `-D ENABLE_KAUTH=ON` — build the settings page's KAuth helper and install its polkit action,
  `org.kde.kcontrol.kcmkwallet5.save`, through [kauth](#port-kauth). polkit is the service that
  decides whether a program may carry out a protected action. The option is on by default upstream
  and off only for Flatpak. The recipe names it so that it stays on.
- `-D KF_SKIP_PO_PROCESSING=ON` — skip building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The KAuth helper does no work of its own. The settings page runs it so that polkit asks for the
person's own password (`auth_self`) before the wallet settings are saved. The question is asked by
a polkit authentication agent, which the Plasma session runs. With no agent running, saving is
refused.

`kwalletmanager5-kwalletd.desktop` is the hidden entry the wallet daemon uses to open the manager
on a wallet. It is `NoDisplay=true` upstream.
