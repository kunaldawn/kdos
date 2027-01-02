## Notes

Its udev rules give `/dev/tpmrm0` to the `tss` group, whose account is `fs/etc/passwd`'s; without
the rules every call fails as a permission error. There is no `tpm2-abrmd`: the kernel's resource
manager at `/dev/tpmrm0` serialises access.
