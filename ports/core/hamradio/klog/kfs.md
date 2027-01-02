## About
KLog is an amateur radio logbook. It tracks awards such as DXCC, reads and writes ADIF, confirms contacts
through LoTW and eQSL, and reads the radio's frequency through [hamlib](#port-hamlib).

## Flags
- `-DKLOG_COVERAGE=OFF` — No test coverage code, which is on by default.

## Patches
- `no-update-check.patch` — Turns off the question to GitHub at each start. The settings page can turn it on.

## Notes
The entry's `StartupWMClass` is `xyz.klog.klog`, which Qt makes from the organisation's domain and the
program's name. Upstream's entry has none.
