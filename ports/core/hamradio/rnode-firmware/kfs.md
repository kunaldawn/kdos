## About
These are the firmware images of RNode, a small LoRa radio. They let `rnodeconf`, from
[python3-rns](#port-python3-rns), flash one with no network. They are code for another processor, so they
[may be prebuilt](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source).

## Notes
- **Run `rnodeconf-local`, not `rnodeconf`.** It puts the package's images where `rnodeconf` looks, and
  turns off the check for a newer release. `rnodeconf` alone downloads them.
- **`console_image.bin` is copied, and the rest are links.** `rnodeconf` unpacks a board's archive over
  that file. Through a link it would write to the package's own file and fail.
- **`<file>.version` must hold `<version> <sha256>`** from `release.json`. `rnodeconf` checks each image
  against it.
