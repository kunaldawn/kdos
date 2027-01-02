## Notes

The tools' worker threads overflow musl's 128 KiB thread stack, so `-z stack-size=0x200000` raises
it to 2 MiB.
