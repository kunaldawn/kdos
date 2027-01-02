## Notes

Its libexecdir stays meson's default, `/usr/libexec`, the directory fwupd looks for `fwupdx64.efi`
under; moving one without the other leaves the capsule plugin reporting the loader missing.
