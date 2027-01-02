## About

Breeze is KDE's icon theme, installed as `breeze` and `breeze-dark`. The library `KF6BreezeIcons`
carries the light theme inside it, as the fallback of every program that links
[kiconthemes](#port-kiconthemes).

## Notes

The build makes the 24-pixel icons with a Python script, so [python3](#port-python3) and
[python3-lxml](#port-python3-lxml) stay in `depends`.
