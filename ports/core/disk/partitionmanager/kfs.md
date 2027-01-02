## About
KDE Partition Manager creates, resizes, moves and formats partitions. You queue the operations, and it
applies them through [kpmcore](#port-kpmcore). The installer opens it for a layout by hand.

## Notes
- **Bump it with kpmcore.** Configure asks for kpmcore at the version of its own release branch.
- **It can change nothing** until polkit grants `org.kde.kpmcore.externalcommand.init`, which needs a
  polkit agent in the session.
