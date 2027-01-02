## About

Calligra is KDE's office suite on OpenDocument: Words, Sheets, Stage for presentations and Karbon for
vector drawing. It also gives [okular](#port-okular) its readers for OpenDocument and Office files.

## Flags

- `-D RELEASE_BUILD=ON` — Leaves out the products upstream calls unmaintained, and the text shape's
  debugging tool.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Cauchy=ON` — Cauchy, behind one formula tool, is not a port.
- `-D CMAKE_DISABLE_FIND_PACKAGE_OOoSDK=ON` — The OpenOffice SDK, for one developer's tool, is not a
  port.

## Notes

- **A [poppler](#port-poppler) bump can break this build alone.** The PDF import uses Poppler's internal
  headers, which change between releases.
- **Keep the `CMAKE_REQUIRE_FIND_PACKAGE_` switches.** Each library behind them is optional upstream,
  and its feature goes without an error. Without [eigen](#port-eigen) that is the whole of Sheets.
- **The configure does not check two ports that it needs at run time**:
  [phonon-backend-vlc](#port-phonon-backend-vlc) plays sound and video, and the launcher imports
  [kirigami-addons](#port-kirigami-addons).
- **`build.sh` deletes `calligra.desktop`**, which only runs the Help Center. The installation medium
  has Calligra and not the Help Center.
- **`sheets-unset-font-colour.patch` must leave paper alone.** A printed page, a thumbnail and a table
  inside a Words document are white, and the scheme's light text would vanish on them.
- **Gemini, the touch shell, is not built**: upstream has commented it out.
