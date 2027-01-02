## About
Lets a Qt program keep a password in the session's password store. In a Plasma session it asks
[kwallet](#port-kwallet) first, and then the Secret Service through [libsecret](#port-libsecret). Chat,
mail, cloud and remote desktop clients link it.

## Flags
- `-D BUILD_TRANSLATIONS=OFF` — Leave out the translated error messages.
