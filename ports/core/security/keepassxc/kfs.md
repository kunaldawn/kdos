## About
A password manager that keeps everything in one encrypted file. It also holds one-time passwords and SSH
keys, and fills logins into a browser.

## Flags
- `-D KPXC_FEATURE_NETWORK=OFF` — No network code: no website icons and no breach check.
- `-D KPXC_FEATURE_UPDATES=OFF` — No check for a new release; kpkg brings it.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Readline=ON` — Otherwise `keepassxc-cli` can lose its line editing
  without an error.

## Patches
- `app-id.patch` — Makes the menu entry's `StartupWMClass` the window's app_id, `org.keepassxc.KeePassXC`.

## Notes
- `build.sh` writes the system-wide manifest that lets Firefox find `keepassxc-proxy`.
- KeePassXC draws its own grey palette unless `ApplicationTheme=classic` is set. The new account's
  `~/.config/keepassxc/keepassxc.ini` sets it.
- The Secret Service is off until the user turns it on. In a Plasma session
  [kwallet](#port-kwallet) owns its bus name.
