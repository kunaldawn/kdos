## About
KDE's library for sending mail. It keeps the list of outgoing servers and sends through one of them, with
OAuth for Gmail and Outlook.

## Notes
Passwords go to the session's Secret Service through [qtkeychain](#port-qtkeychain). When the service
refuses one, the library offers to write it to its own settings file, which is not encrypted.
