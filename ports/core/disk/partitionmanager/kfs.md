## About

KDE Partition Manager edits the partition tables of the machine's disks. A partition table is the
list kept on a disk that says where each partition begins and ends. With this program you can
create, delete, resize, move and copy partitions, create and check file systems, and set labels and
flags. You queue the operations you want and it applies the whole queue in one go.

The work is done by [kpmcore](#port-kpmcore), the library this window drives, which also serves
the graphical installer's manual layouts. The operations run as root in kpmcore's helper,
after polkit, the service that decides who may do an administrative task, has asked through
[polkit-qt6](#port-polkit-qt6).

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Stops the configure when
  [kdoctools](#port-kdoctools) is not found. kdoctools builds the handbook, and upstream asks for
  it as an optional component.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Patches

`size-dialog-ranges.patch` is to be offered upstream.

## Notes

- **This port and kpmcore move together.** The configure asks for kpmcore at the version of its own
  release branch (26.11 for a 26.12 release).
- **Nothing can be changed until polkit agrees.** polkit has to grant kpmcore's
  `org.kde.kpmcore.externalcommand.init` action. That needs a polkit agent in the session, and a
  rule or an `allow_active` default that lets the person through.
- **Each file system needs its own tools at run time** (e2fsprogs, dosfstools, btrfs-progs and the
  rest). kpmcore looks for them when the operation is chosen.
- **`open_in_partitionmanager.desktop` is a Solid action.** Because of it, the device notifier
  offers "Reformat or Edit with Partition Manager" for a plugged-in disk.
