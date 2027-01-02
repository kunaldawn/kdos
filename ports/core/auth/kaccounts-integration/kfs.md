## About

kaccounts-integration is System Settings → Online Accounts, with the library through which KDE
programs use those accounts. The kinds of account come from
[kaccounts-providers](#port-kaccounts-providers).

## Notes

[signon-kwallet-extension](#port-signon-kwallet-extension) and
[signon-plugin-oauth2](#port-signon-plugin-oauth2) are in `depends` for run time. The build does not
miss them, but without them passwords are stored unencrypted and OAuth accounts cannot sign in.
