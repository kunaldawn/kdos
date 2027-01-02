## About

Aurorae is the engine for window decorations that are theme files rather than code.
[kwin](#port-kwin) falls back to it when the configured decoration and Breeze both fail to load, so
a window keeps its frame.

## Notes

The decoration's QML imports [kirigami](#port-kirigami), which the configure does not look for. Keep
it in `depends`.
