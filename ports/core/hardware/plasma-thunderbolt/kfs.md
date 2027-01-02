## About

plasma-thunderbolt is the Thunderbolt page of System Settings, and a `kded` module that reports a
new device and offers to authorise it. Both work through [bolt](#port-bolt).

## Notes

The configure reports bolt as missing even when it is installed, because it does not look in
`/usr/libexec`. Nothing in the build changes.

[bolt](#port-bolt) and [kded](#port-kded) are needed at run time only.
