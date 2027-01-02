## About

The [Linux kernel]{.idx}, with two modules from outside its tree: [v4l2loopback]{.idx} for virtual
cameras, and `wl`, [Broadcom's Wi-Fi driver]{.idx} for the BCM4360, BCM4352 and BCM43142. `kdos.config`
configures it. The steps are in
[Building the kernel](../../../../docs/kfs/14-kernel/building.md).

## Flags

- `M=` — Builds an outside module. They install under `updates/`, which `depmod` searches first.

## Notes

- **The module directory is the kernel's release, not the port's version.** Linux 7.4 is `7.4.0`.
  With the wrong one `postinstall.sh` removes its own modules.
- **No check sees an option that `kdos.config` does not name.** Run
  `python3 testing/kconfigdiff.py <old tree> <new tree>` at every bump.
- **`CONFIG_NTFS_FS_WOF_COMPRESSION` stays on.** The desktop mounts NTFS with the `ntfs` driver, which
  without it cannot open files that Windows compressed with Compact OS.
- **Regenerate `kdos.config` inside the chroot.** Without `rustc` or `pahole`, options vanish.
- **Bump [perf](#port-perf) with it.** When the series changes, run
  `src/system/kdos-tools/secdb/vendor.py`, or `kdos cve` does not know the kernel.
- **When `wl` stops compiling after a bump**, add the next of Arch Linux's `broadcom-wl-dkms`
  patches.
- **Drop `v4l2loopback-zero-buffers.patch` after 0.15.4**, when the release has the change.
- **Only `70-kdos-broadcom-wl.rules` may load `wl`.** It sets `driver_override`, because [bcma]{.idx}
  would claim the card and not run its radio.
- **Remove the `build` and `source` links.** They dangle, and `70_image` stops on that.
- **Two builds are not identical.** A module signature holds a random number.
