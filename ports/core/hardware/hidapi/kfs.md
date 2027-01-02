## Notes

Build the hidraw backend only. The libusb one detaches the kernel driver and bypasses the `dialout`
access that `70-kdos-debug.rules` grants.
