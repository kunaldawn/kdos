## About
kbd is the text console's keyboard and font tools: `loadkeys`, `setfont`, `kbd_mode` and `vlock`.

## Notes
`usr/share/consolefonts` is removed: the console fonts are [terminus-font](#port-terminus-font)'s.

Keep `usr/share/keymaps/i386/olpc`. `loadkeys es` and `pt` load its tables, because `olpc` sorts
before `qwerty`. A passphrase typed on one of them would come out differently at the boot prompt
without it.

After a change to which table a name loads, run `genkeymaps.py`: `kb_keymaps.c` is measured from
these tables; see [The libk\* libraries](../../../../docs/kdos/05-developer/c-libraries.md).
