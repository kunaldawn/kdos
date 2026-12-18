## About

GrantleeTheme is a library that loads and renders the HTML themes the KDE PIM programs draw with.
PIM stands for personal information management: mail, contacts and calendars.

KMail's message header styles, KAddressBook's contact view and Akregator's article view are
[ktexttemplate](#port-ktexttemplate) templates packaged as themes. This library finds them, fills
them in and offers the theme menu. The menu's "Get New Themes" entry is a KNewStuff download;
KNewStuff is the KDE framework that downloads and installs add-on content.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations. kpkg, the KDOS
  package tool, has an English-only rule that would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The configure step, where CMake checks what the build needs, requires
[knewstuff](#port-knewstuff) for the theme download dialog. KDOS sets the restriction `ghns=false`
system-wide, and that greys the dialog out. The themes a program offers are therefore the ones
installed with it (see
[Offline by construction](../../../../docs/kdos/01-philosophy/principles.md#offline-by-construction)).
