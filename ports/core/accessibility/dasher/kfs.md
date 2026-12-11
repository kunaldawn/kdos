## About

Dasher writes text without a keyboard. Letters stream towards the pointer in boxes, and a
predictive language model sets the size of each box. Steering into a box writes its letter, so a
mouse, an eye tracker, a head pointer or a single switch is enough to type.

It is a GTK 3 application. Its direct mode types into the focused window of another X11
application, one running under
[Xwayland](../../../../docs/kdos/06-reference/glossary.md#xwayland), through AT-SPI
([at-spi2-core](#port-at-spi2-core)). A native Wayland window does not receive it. Dasher can
speak what has been written through [speech-dispatcher](#port-speech-dispatcher). The source is
upstream's git tree at the commit that `_commit` names in the recipe.

## Flags

- `--enable-atspi` — Direct mode sends its characters to the focused application through AT-SPI 2
  rather than through the X test extension. Because the flag is named, configure (the script that
  inspects the system and prepares the build) stops with "atspi 2 requested but not found" when
  the library is missing, instead of falling back.
- `--enable-speech=speechdispatcher` — Text-to-speech through speech-dispatcher's `libspeechd`.
  Left unset, configure only warns when no speech module is found and builds without one. Naming
  the module makes its absence an error.
- `--with-gsettings` — Keeps the user's preferences in GSettings. Because the flag is named,
  configure stops with "GSettings requested but not found" when GSettings is missing. Otherwise
  it would fall back to GConf or, without that, to a Dasher that stores no preferences.
- `--with-cairo` — Draws with cairo. This is upstream's default, and naming it means the choice
  cannot change.
- `--without-gnome` — Leaves out `Data/Help/Gnome`, the GNOME help. It is a DocBook manual whose
  makefile is built from yelp-tools' `YELP_HELP_RULES`, and yelp-tools is not a port.
- `--disable-japanese`, `--disable-joystick`, `--disable-tilt` — Leave out Kanji entry (which
  needs the Canna library, not a port), Linux joystick input and the experimental tilt-sensor
  input. All three are off by default upstream. Naming them keeps them off whatever those defaults
  become.

## Patches

- `atspi-no-extern-c.patch` — A git commit, 5eed251f, carried with its `commit` and `Author:` lines rather than a mail header. It drops the `extern "C" { }` wrapped around `#include <atspi/atspi.h>` in `Src/Gtk2/dasher_editor_external_atspi.cpp`. GLib's headers use C++ templates when compiled as C++, and a template inside C linkage is a compile error.
- `x11-backend.patch` — Debian's patch (its header is DEP-3, not a mail header). It calls `gdk_set_allowed_backends("x11")` in `Src/main.cc` before GDK starts. Dasher reads the pointer position with X11 calls, which do not work on the Wayland backend, so the window always opens under Xwayland. Direct mode reaches only X11 windows even then.

## Notes

The tarball is a git snapshot with no `configure`, so `build.sh` runs `autoreconf -fi` to
generate one. Before that it writes `$version` into `.tarball-version`. `AC_INIT` takes the
version from `build-aux/mkversion`, which prints that file when it exists and otherwise runs
`git describe`, and `git describe` has no repository to read here.

`build.sh` writes its own `dasher.desktop`, the file that puts Dasher in the application menu,
over the one upstream installs. The KDOS file has `TryExec`, `StartupWMClass=dasher` and search
keywords. It leaves out upstream's `GNOME` category, its GNOME Bugzilla keys and the translated
names and comments that upstream's build merges in from `po/`.

`keep-panes-visible.patch` makes the main window's minimum size include the text pane and the
canvas. Upstream packs both so that they can shrink. A window given its minimum size then shows
its menu bar, toolbar and speed bar and nothing else, and maximising it leaves the text pane at
no height. With the patch the smallest window is about 270 by 410 pixels and shows a text pane of
75 pixels above a canvas of 200.

`alphabet-combo-before-interface.patch` makes `dasher_main_populate_alphabet_combo` return while
the alphabet list does not exist yet. Building the interface sets the alphabet, and the change
notification that follows would fill the toolbar's alphabet combo before
`dasher_main_load_interface` has created the combo and its list store. Every start would then
log a run of `Gtk-CRITICAL` assertions from `gtk_list_store_*`, `gtk_combo_box_set_active_iter`
and `g_signal_handlers_unblock_matched` on a null object. Nothing is lost, because
`dasher_main_populate_controls` fills the combo once the interface is built.
