## About

Skanpage scans a document of several pages to a PDF or to images, and reads its text with
[tesseract](#port-tesseract).

## Notes

- configure asks for [ksanecore](#port-ksanecore) of the same Gear release, so bump the two together.
- [qt6-qtwebengine](#port-qt6-qtwebengine) is in `depends` for Qt PDF, which shows the saved file.
