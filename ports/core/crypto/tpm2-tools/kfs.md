## About
The command line for a TPM 2.0 chip: the `tpm2_*` programs, which make and use keys held in it, seal
data to it and read the event log. It is built on [tpm2-tss](#port-tpm2-tss).

## Flags
- `--disable-unit` — Leave out the unit tests, which need cmocka.
- `--enable-fapi` — Build the `tss2_*` programs, on tpm2-tss's Feature API.
- `--with-efivar=yes` — Decode UEFI device paths in `tpm2_eventlog` with [efivar](#port-efivar).
