## About

KQuickImageEditor is a QML library for cropping, rotating, adjusting and annotating a picture.
Spectacle's annotation editor is built on it, and Koko and Skanpage use its tools.

## Notes

Keep [kirigami](#port-kirigami) in `depends`. The QML imports it at run time, so the build does not
notice when it is missing.
