## About

`kcm-kdos-look` is System Settings' KDOS Look page: one accent for the whole machine, and Phosphor mode.
Each control runs a `kdos` command; see
[KDOS settings pages](../../../docs/kdos/04-programs/kdos-settings.md#kdos-look).

## Notes

- **The page writes no configuration itself.** `kdos theme` and `kdos phosphor` own those files, and
  the welcome tour and KRunner run the same commands.
- **Take the accents from `kdos theme list`.** A second list would offer one the command refuses.
- **Run one command at a time, and none while [kded-kdos](#port-kded-kdos) runs its own.** Two would
  write the same files in no fixed order.
- **Call kded-kdos with D-Bus activation off.** A settings page that started `kded6` would load a
  second set of modules.
- **Keep asking while the module works.** It sends a signal when a run ends and none when one starts.
- **The test runs only in the development container**, through `testing/plasmatest.sh`.
