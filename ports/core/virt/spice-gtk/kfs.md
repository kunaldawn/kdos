## Notes

The coroutine backend is `gthread`, because musl has no ucontext functions.

`-Dpolkit=disabled` builds no setuid USB ACL helper, so USB redirection reaches only the device
nodes the user can already open.
