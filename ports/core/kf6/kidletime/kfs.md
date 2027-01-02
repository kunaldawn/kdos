## About

KIdleTime tells a program how long you have not touched the keyboard or mouse. Plasma dims, locks
and suspends by it, and [konversation](#port-konversation) marks you away.

## Notes

With X11 on, the configure accepts either [libXext](#port-libXext) or
[libXScrnSaver](#port-libXScrnSaver) and builds only what it finds, so both stay in `depends`.
