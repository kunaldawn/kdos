## About

KWordQuiz is KDE's flashcard trainer. It drills a vocabulary deck as flashcards, multiple choice
or typed question-and-answer, and it edits the decks. Decks are KVTML files, KDE's file format
for vocabulary, read and written through [libkeduvocdocument](#port-libkeduvocdocument). The
interface is Kirigami.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`, because the
  image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Fails configure if [kdoctools](#port-kdoctools)
  is missing. The handbook (the program's manual) is optional upstream: when kdoctools is not
  found it is left out and the package is only listed as a missing optional one in configure's
  summary.

## Notes

The translation catalogues are not built (`KF_SKIP_PO_PROCESSING`), and the package prune removes
the translated handbooks; see
[Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy).

KVTML is not in the shared MIME database, the system's list of file types. `build.sh` therefore
installs `kdos-kvtml.xml`, which defines `application/x-kvtml` for `*.kvtml`. KWordQuiz is the
one entry that claims it.

The menu entry is replaced. `KAboutData` makes the Wayland app_id `org.kde.kwordquiz`, the name
by which the window identifies its program, and the entry gives that name as `StartupWMClass`.
Upstream's entry names the icon `org.kde.kwordquiz`, which exists only as a scalable SVG the
panel does not read. The hicolor PNGs upstream installs are named `kwordquiz`, and the
replacement entry names those.

KNewStuff, the KDE framework an application uses to download extra content, is off on KDOS
(`[KDE Action Restrictions][$i] ghns=false` in `/usr/share/kdos/xdg/kdeglobals`). The welcome
page's "Download Deck" card would stay on the page with its action disabled under it, a card that
does nothing. `kiosk-get-new.patch` hides the card under the kiosk check the action reads.
