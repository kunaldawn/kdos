## About

kio-gdrive opens a Google Drive account in Dolphin, as `gdrive:/`.

## Flags

- `-D CMAKE_DISABLE_FIND_PACKAGE_KAccounts6=ON` — let the worker sign in by itself, in the web
  browser, and keep the token through [qtkeychain](#port-qtkeychain).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Purpose=ON` — stop without [purpose](#port-purpose); upstream then
  drops the share action.

## Notes

Built with KAccounts, the worker has no sign-in of its own: a user with no account in System Settings
sees an empty `gdrive:/`.
