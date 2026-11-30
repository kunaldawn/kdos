---
title: Tour · KDOS
description: Screenshots of KDOS {{VERSION}}, in the order you meet it: the boot and the login, the Plasma desktop, its applications, the {{ACCENTS}} accents and Phosphor mode, the installer and the console.
icon: window
---

<!--
  The tour, /tour/: every screenshot, in groups, in the order a new user
  meets them. The format is described at the top of script/site/mksite.py.
-->

# Tour

Screenshots of KDOS in the order you meet it: the boot menu and the login, the desktop and its
applications, the colour schemes it can wear, the installer and the text console. Every picture is
KDOS {{VERSION}}, taken in a virtual machine.

::: js
Select a picture to see it full size with its caption; the arrow keys step through them.
:::

## The pictures

The desktop is KDE Plasma {{PLASMA}}, the KDE desktop, running on Wayland, with the KDE
applications, all compiled for KDOS and dressed in its look. The *accents* are KDOS's {{ACCENTS}}
colour schemes, and *Phosphor mode* draws the whole screen like an old CRT monitor.

To read more: [The desktop](book:02-user-guide/desktop.md) describes what each part does,
[Theming](book:02-user-guide/theming.md) the accents and Phosphor mode, and
[Installation](book:02-user-guide/installation.md) the installer page by page.

::: gallery
colour: phosphor-mode greeter
focus: start-menu 0 100 2
focus: krunner 50 0 2
focus: terminal 93 58 1.3
focus: dolphin 50 45 1.25
focus: kate 50 45 1.25
focus: okular 50 45 1.25
focus: discover 50 45 1.25
focus: discover-app 50 45 1.25
focus: installer-welcome 50 52 1.4
focus: installer-disk 50 52 1.4
focus: installer-look 50 52 1.4
focus: kdos-command 50 52 1.4
group: Boot and login
limine splash welcome greeter lock-screen
group: The desktop
desktop start-menu overview krunner desk-dock desk-tiling
group: Applications
terminal dolphin kate okular discover discover-app
group: Accents and Phosphor mode
settings-look accent-bone accent-amber accent-phosphor accent-ice accent-norton accent-borland accent-perfect accent-paper phosphor-mode
group: The installer
installer-welcome installer-disk installer-look
group: Terminal and console
kdos-command console kdos-bb kdos-bb-face
:::

[Features](page:features) says what each of these is for, and [Get KDOS](page:download) how to
boot the same ISO yourself.
