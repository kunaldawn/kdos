## About

kbd is the Linux text console's keyboard and font toolkit: `loadkeys` and the key-table files it
reads, `setfont`, `kbd_mode`, and `vlock`, which locks a console. KDOS loads a key table with it
on the text consoles from `/etc/keymap`, and in the initramfs before the disk passphrase is asked
for, from `EFI/kdos/keymap` on the ESP (see
[The boot path](../../../../docs/kdos/03-architecture/boot-and-init.md)).

## Notes

`usr/share/consolefonts` is removed: kbd's console fonts are not shipped, and the fonts in that
directory are `terminus-font`'s.

`usr/share/keymaps/i386/olpc` stays. It holds the key tables of the OLPC XO laptop, whose
keyboard sends other keycodes, under the names `es` and `pt`. `loadkeys` finds a table by name in
an alphabetical walk of the keymaps tree, and `olpc` sorts before `qwerty`, so `loadkeys es` loads
the laptop's table and not the Spanish PC keyboard's `qwerty/es`: ten ASCII characters
(`* + < > [ \ ] { } ~`) and `ç`, `Ç` and `·` come out on other keys or on none, at the LUKS prompt
as everywhere else. `pt` is only the laptop's table. A machine whose `/etc/keymap` names either
had its disk passphrase typed on that table, so removing it, or changing which file the name
loads, would leave the passphrase typed differently at the boot prompt after an update.

libkbase's console keymap table, `kb_keymaps.c`, is measured from these tables by name (see
[The libk\* libraries](../../../../docs/kdos/05-developer/c-libraries.md)), so a change to which
table a name loads is followed by `genkeymaps.py`. It measures `es` as the laptop's table and
gives the Spanish layout `es-cp850`, which types every ASCII character but `^` and `` ` `` on the
PC keyboard's keys; the installer warns about a passphrase holding any other character it types
differently, `ñ` among them.
