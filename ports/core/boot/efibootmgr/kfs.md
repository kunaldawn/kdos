## About

efibootmgr lists and changes the boot entries of a machine's UEFI firmware, the software built
into the mainboard that starts the machine and chooses what to boot. The entries are the
`Boot####` variables and `BootOrder`. They are kept in NVRAM, the mainboard's memory that keeps
its contents when the power is off. efibootmgr reaches them through the kernel's `efivarfs`, a
file system that shows each firmware variable as a file.

`kinstall`, the KDOS installer, runs it once, as
`efibootmgr --create --disk … --part … --loader … --label KDOS`. That writes the `KDOS` entry for
the loader the firmware can run; see
[The NVRAM boot entry](../../../../docs/kdos/04-programs/kinstall.md#the-nvram-boot-entry).

It is installed on every system, not only on the installer's medium. A firmware that later
reorders or drops the entry leaves a KDOS install that does not boot, and without a tool on the
running system the only repair is the firmware's own menu.

It reads and writes the variables with the libefivar and libefiboot libraries of
[efivar](#port-efivar).

## Flags

- `EFIDIR=kdos` — Names the directory under `\EFI\` on the EFI system partition that this
  distribution reserves. The EFI system partition is the small partition the firmware reads boot
  loaders from. The name is compiled into `efibootmgr` and written into its manual page as the
  default loader, `\EFI\kdos\grub.efi`, which is used when `--create` is given no `--loader`. The
  Makefile refuses to build until the value is set, either here or as `efibootmgr.efidir` in the
  builder's `git config`. `kinstall` always passes `--loader`, so KDOS itself never uses the
  default.
- `libdir=/usr/lib` — Sets the directory for libraries. Upstream's `Make.defaults` defaults
  `libdir` to `$(prefix)/lib64`, which on KDOS is only a link to `/usr/lib`. efibootmgr installs
  nothing under it, and none of its templates contains the `@@LIBDIR@@` that the value is
  substituted for, so the setting changes no output.
- `bindir=/usr/sbin`, `mandir=/usr/share/man` — Name the directories for programs and manual
  pages. The install target puts both programs, `efibootmgr` and `efibootdump`, in `$(sbindir)`,
  which defaults to `/usr/sbin`. It puts the manual pages in `$(mandir)`, which defaults to
  `/usr/share/man`. Neither setting moves a file.
- `-Wno-error`, `-Wno-address`, `-Wno-stringop-overflow` — Added to `CFLAGS`, the options passed
  to the C compiler. Upstream's compile line puts its own `-Werror`, which makes GCC treat every
  warning as an error, after `$(CFLAGS)`. GCC takes whichever of `-Werror` and `-Wno-error` comes
  last, so `-Wno-error` is overridden there. The two named warnings are the ones turned off
  outright, so `-Werror` cannot turn them into errors.
