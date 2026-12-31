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

This page shows you what KDOS looks like before you download it. The screenshots follow the order
in which you meet the system:

- the boot menu and the login
- the desktop and its applications
- the colour schemes it can wear, and its winter look
- the installer
- the text console

Every picture is KDOS {{VERSION}}, taken in a virtual machine. A virtual machine is a program that
acts as a separate computer inside a window on another one.

::: js
Select a picture to see it full size with its caption; the arrow keys step through them.
:::

## The pictures

What you are looking at:

- The desktop is KDE Plasma {{PLASMA}}, the KDE desktop, with the KDE applications. All of it is
  compiled for KDOS and dressed in its look. Plasma runs on Wayland, the system that programs use
  to put their windows on the screen.
- The *accents* are KDOS's {{ACCENTS}} colour schemes.
- The *holiday look* is a winter night for December, off until you turn it on.
- *Phosphor mode* draws the whole screen like an old CRT monitor, the glass-tube kind of screen
  that came before flat panels.

The user guide in the KDOS book has more on each:

- [The desktop](book:02-user-guide/desktop.md) describes what each part does.
- [Theming](book:02-user-guide/theming.md) covers the accents and Phosphor mode.
- [Installation](book:02-user-guide/installation.md) goes through the installer page by page.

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
group: The holiday look
season-desktop season-snowfall season-welcome season-splash season-greeter
group: The installer
installer-welcome installer-disk installer-look
group: Terminal and console
kdos-command console kdos-bb kdos-bb-face
:::

[Features](page:features) says what each of these is for. [Get KDOS](page:download) shows how to
boot the same ISO yourself. The ISO is the disc image you download: one file that you write to a
USB stick or start in a virtual machine.
