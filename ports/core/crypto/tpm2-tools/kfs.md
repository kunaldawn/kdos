## About
tpm2-tools is the command line for a TPM 2.0 chip: the `tpm2_*` programs that create, load and
use keys held in the TPM, read and extend its PCRs, seal data to them and read the event log. It
talks to the TPM through [tpm2-tss](#port-tpm2-tss), and through its FAPI for the `tss2_*` programs.

## Flags
- `--disable-unit` — Leave out the unit tests, which need cmocka.
- `--enable-fapi` — Build the `tss2_*` programs on tpm2-tss's Feature API.
- `--with-efivar=yes` — Decode the UEFI device paths in `tpm2_eventlog` with
  [efivar](#port-efivar).

