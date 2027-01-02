## About

kde-inotify-survey warns when a user is about to run out of inotify watches, which leaves file
managers and editors blind to changes, and offers to raise the limit.

## Notes

`-include sys/types.h` is for `uid_t`, which `entries.h` uses without declaring it on musl.

The root helper runs `sysctl --system`, which needs [procps-ng](#port-procps-ng)'s `sysctl`. The new
limit survives a restart only while `/etc/init.d/10_sysctl.sh` runs the same command.
