## About

ksystemstats is the daemon that reads the sensors for Plasma's monitor widgets and
[System Monitor](#port-plasma-systemmonitor). The session bus starts it at the first request.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_UDev=ON` — Without libudev there are no GPU sensors, and configure
  does not stop.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Libcap=ON` — The install would run `setcap` on the Intel helpers,
  and a kpkg package does not keep file capabilities.

## Notes

- **Intel GPU usage reads nothing** on a default kernel, because the helpers have no `CAP_PERFMON`.
  Temperature, memory and frequency work.
- **`refresh-rate-loop.patch`** is to be offered upstream. Without it two sessions keep changing
  NetworkManager's refresh rate back and forth.
