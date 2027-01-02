## About

The kinds of account you can add in System Settings → Online Accounts: Google, Nextcloud and
ownCloud.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6WebEngineQuick=ON` — Without the module, the build leaves out
  the Nextcloud provider and only says so.

## Notes

[signon-plugin-oauth2](#port-signon-plugin-oauth2) and [signon-ui](#port-signon-ui) are in `depends`
for run time. The build does not miss them, but without either a Google account cannot be added.
