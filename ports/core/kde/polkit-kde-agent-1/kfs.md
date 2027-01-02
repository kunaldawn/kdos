## About

This is the password dialog of a Plasma session. [polkit](#port-polkit) asks it when a program wants
to do something only an administrator may.

## Notes

The agent works only when polkit can map it to a login session, which needs polkit built with
[elogind](#port-elogind). Otherwise it exits with status 1, and every such request is refused without
a dialog.
