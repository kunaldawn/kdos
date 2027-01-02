## About

KMouth reads aloud a sentence that you type, or pick from a phrase book or the history.

## Notes

The voice comes from [speech-dispatcher](#port-speech-dispatcher) and [espeak-ng](#port-espeak-ng).
The build does not look for them, so only `depends` brings them in; without them KMouth is silent.

Upstream's `CMakeLists.txt` sets `CMAKE_CXX_FLAGS_RELEASE` itself, so the same setting on the command
line does nothing.
