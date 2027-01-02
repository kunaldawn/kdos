# The C libraries

KDOS's own C code shares nine libraries under `src/libs/`, each named `libk*`. They are compiled into
the package manager, the installer, the build screen, the root daemons, `kdos-appbox`, the `kdos`
command and a few helpers of the desktop.

This page says what each library is for and the rules to keep when you change one. What a single
function does is written beside it in the library's header.

KDOS's Qt and QML code stays out of them, with two exceptions: a small C helper that a Qt module starts
may use them, and Discover's KDOS backend compiles one file, `kp_vercmp.c`. Qt code is described in
[Writing desktop software](writing-desktop-software.md).

## How the libraries are built

A library is a directory of `.c` files with one public header. It is not installed. Each program
compiles the files it needs into its own binary, from its own `build.sh`:

```sh
cc -I$LIBS/libkbase -o foo foo.c $LIBS/libkbase/*.c
```

Three things follow:

- Nothing is under `/usr/lib` for these libraries, and nothing outside this source tree can link them.
- **An edit to any library rebuilds every port of KDOS's own**, the Qt ones too. The
  [recipe hash](../06-reference/glossary.md#recipe-hash) of each covers all of `src/libs/`, because
  `kpkg` cannot tell from a shell script which libraries it compiles.
- A program that uses another library says so on its own link line. `kdos-runner` links `basu` and
  `sqlite3` there, for example.

Some programs are built by a script and not by a recipe. Each of these names its libraries itself, so
look here when a library gains a file or a dependency:

| Script | Builds | Libraries |
|---|---|---|
| `script/phases/10_bootstrap/120_kpkg.sh` | `kpkg`, in the bootstrap | `libkbase`, `libkpkg`, `libksig` |
| `script/phases/10_bootstrap/130_kinstall.sh` | `kinstall`, in the bootstrap | `libkbase`, `libktui`, `libkcolor` |
| `script/kdosbuild.sh` | `kdosbuild`, on the build machine | `libkbase`, `libkbuild`, `libkpkg`, `libktui`, `libkcolor` |
| `script/release-image.sh` | a `kdos` command that writes the slot image | `libkbase`, `libkcolor`, `libkpkg`, `libkxdg`, `libkproc`, `libksig`, `libkpack`, and `kb_json.c` of `libkbuild` |
| `ports/srclib.sh`, `src/devtools/kdos-portup/main.c` | the recipe reader of `ports/fetch`, `ports/publish` and `kdos-portup` | `libkbase`, `libkpkg`, `libksig` |
| `ports/update` | `kdos-portup`, the version checker | `libkbase`, `libkpkg`, `libkbuild` |
| `testing/selftest.sh` | the libraries' tests, and every C program once | all nine |

## The constraint

**A library links nothing but the C library.** Not even the maths library is allowed.

The reason is `10_bootstrap`, the second phase of the build. `kpkg` and `kinstall` are compiled there,
when there is only musl and the kernel headers. If one of their libraries needed a `-l` flag, both
programs would have to wait for a later phase, and the first bootable image would have no installer or
no package manager.

The root daemons rely on it as well. Everything a daemon links runs as root, so each library added here
would be more code to trust.

Two libraries need outside code and get it without a link flag. `libksig` carries its cryptography as a
copy of the source. `libkproc` opens NVIDIA's management library at run time with `dlopen`, when that is
installed.

## The set

| Library | Header | Prefix | For | Used by |
|---|---|---|---|---|
| `libkbase` | `kbase.h` | `kb_` | Memory, strings, files, processes, hashes, and what every program needs | almost every C program |
| `libkcolor` | `kcolor.h` | `kcol_` | The palette and the arithmetic on it | `kinstall`, `kdosbuild`, `kdos-appbox`, `kdos-tools`, `kdos-theme`, `kdos-powerd`, `kdos-runner` |
| `libktui` | `ktui.h` | `ktui_` | Full-screen programs in a terminal | `kinstall`, `kdosbuild`, `kdos-appbox` |
| `libkxdg` | `kxdg.h` | `kxdg_` | Desktop entries, file types and recent files | `kdos-appbox`, `kdos-tools`, `kdos-runner`, `kdos-notice` |
| `libkpkg` | `kpkg.h` | `kp_` | Ports, packages, dependencies and versions | `kpkg`, `kdosbuild`, `kdos-portup`, `kdos-pack`, `kdos-packd`, `kdos-tools` |
| `libksig` | `ksig.h` | `ksig_` | Signatures and keys | `kpkg`, `kdos-pack`, `kdos-packd`, `kdos-tools` |
| `libkbuild` | `kbuild.h` | `kbuild_`, `kj_` | Phases, build plans, snapshots, and reading JSON | `kdosbuild`, `kdos-portup`, `kdos-tools` |
| `libkproc` | `kproc.h` | `kpr_` | Readings of the running machine | `kdos-oomd`, `kdos-energyd`, `kdos-tools` |
| `libkpack` | `kpack.h` | `kpk_` | The pack format | `kdos-pack`, `kdos-packd`, `kdos-tools` |

Every exported symbol carries its library's prefix. A generic name can clash with one in a program, and
then the two cannot be linked. The `crypto_` names in `libksig` belong to the code it copies.

Some programs take one piece only. `kdos-splash` and `kdos-addons` read the colour table out of
`kcolor.h`, `kdos-discover` compiles `kp_vercmp.c` so that it orders versions as `kpkg` does, and
`kdos-tools` compiles `kb_json.c`.

## Dependency direction

Each arrow means "is built on". Nothing lower down may call anything higher up, so check here before you
make one library call another.

```
libktui    → libkcolor, libkbase
libkcolor  → libkbase
libkxdg    → libkbase
libkpkg    → libkbase
libksig    → libkbase
libkbuild  → libkpkg, libkbase
libkproc   → libkbase
libkpack   → libksig, libkpkg, libkbase
```

`libkcolor` must go wherever `libktui` goes, on `130_kinstall.sh`'s command line too. When it is missing
there, the tests on your machine still pass, and the build fails in `10_bootstrap`.

## libkbase

`libkbase` has what every program needs: memory, strings, files, paths, locks, time, hashes and
starting other programs.

**Memory.** `kb_calloc`, `kb_realloc` and `kb_strdup` never return NULL. When memory runs out they call
the handler your program gave to `kb_set_oom_handler()`, which can put the terminal back or close a log
first. `kb_set_progname()` sets the name in the messages of `kb_die()` and `kb_warn()`.

Call `kb_small_pages()` first in `main()` of a program that runs all the time and carries megabytes of
static tables, as `ksvc` and `kdos-packd` do. Without it, one byte written there can take 2 MB of memory.

**Writing files.** Choose by what a crash may leave behind:

| Call | After a crash | Use it for |
|---|---|---|
| `kb_write_all` | perhaps half a file | files you can write again. It writes in place, so a hard link sees the change |
| `kb_replace_all` | the old file or the new one | the package database |
| `kb_write_file_atomic` | the same, and the new name is on the disk when the call returns | state that must not be lost |

`kb_copy_file` copies piece by piece. Use it for a pack, which can be hundreds of megabytes, and do not
read such a file whole.

### Processes and secrets

**Never use `system()` or `popen()`.** Names reach KDOS's code from desktop entries, from `/sys` and from
the command line, and a shell would run a crafted one as a command. Build the arguments one by one in a
`KbArgv` and start the program with `kb_run` or one of its variants.

A child's error output goes to `/dev/null` unless `kb_proc_verbose` is set. Set it when the child's own
message is how a failure is explained.

**Never put a secret in an argument.** Any user can read `/proc/<pid>/cmdline`. Give it to the child as
input, with one of these:

| Call | What happens to the child's output |
|---|---|
| `kb_run_feed` | thrown away |
| `kb_run_feed_tty` | goes to your terminal, as a pager needs |
| `kb_run_feed_to_file` | written to one file |
| `kb_run_feed_capture` | given back to you |
| `kb_run_feed_env` | errors are given back; you can also add to the child's environment |

With the calls that read back, the input must fit in one pipe buffer, because nothing is read until all
of it is written.

The `kb_run` calls flush standard output and standard error before they fork. If you fork yourself, do the
same, or a line still in the buffer comes out late or twice.

**Call `kb_child_reset_signals()` between `fork` and `exec`** in a program that ignores a signal.
`libktui` ignores `SIGPIPE`, and a child inherits that. A shell started without the reset never ends
`yes | head`.

### The argument-vector builder

`kb_argv_add()` stores the pointer you give it and makes no copy. If you format several arguments into
one buffer, the child gets the last one every time. Use `kb_argv_addf()` for a formatted argument, which
makes a copy.

A `KbArgv` holds 255 arguments (`KB_MAX_ARGV` is 256, with the final NULL). The program ends with a
message when there are more.

### Hashing

`kb_sha256_*` checks that a file is the one a recipe names. It does not say who made the file, which is
the job of [libksig](#libksig).

`kb_md5_*` only names thumbnail files, because the freedesktop standard asks for MD5. Never use it as a
security check.

### Smaller helpers

- `kb_state_path()` builds a path under `$XDG_STATE_HOME`.
- `kb_json_str()` escapes a string for JSON. Every `--json` output uses it.
- `kb_notify()` shows a desktop notification and never waits for it.
- `kb_terminal()` names the terminal to open a program in: `konsole` in a Plasma session, and NULL where
  there is none. `/usr/local/bin/xdg-terminal-exec` must give the same answer.
- `kb_desktop_prefix()` gives the desktop's name in lower case, as `kde-mimeapps.list` needs it.
- `kb_name_ok()` is the one rule for the name of a box, a pack or a service: 1 to 63 characters of
  `[A-Za-z0-9._-]`, the first a letter or a digit. Do not write a second rule, or one program will
  accept a name that the next refuses.
- `kb_trash_put()` and its neighbours are the trash that Dolphin and
  [`kdos trash`](../04-programs/kdos-command.md#kdos-trash) share.

### Landlock

`kb_landlock_*` lets a program limit what it can reach, without root.
[`kdos sandbox`](../04-programs/kdos-command.md#kdos-sandbox) is built on it. Call them in this order:

1. `kb_landlock_new()` starts with nothing reachable.
2. `kb_landlock_allow()` opens one directory, for reading or for writing too, and
   `kb_landlock_allow_tcp()` opens one port.
3. `kb_landlock_enforce()` makes it permanent for the process and everything it starts.
4. Then start the program.

Denying the network needs version 4 of the kernel's Landlock interface. Closing off abstract Unix sockets
and signals, with `kb_landlock_new_scoped()`, needs version 6. **An older kernel ignores the request and
says nothing.** When a program must not run without it, ask `kb_landlock_abi()` first and refuse.
`-EOPNOTSUPP` means that Landlock is in the kernel but switched off in `CONFIG_LSM` or `lsm=`.

### The root-daemon gate

`kb_uid_allowed(uid, group)` decides whose requests a root daemon accepts: root's, and those of the
group's members. `kdos-packd`, `kdos-powerd`, `kdos-oomd` and `kdos-energyd` all use it. The daemon takes
the user ID from `SO_PEERCRED`, which the caller cannot forge.

The sockets can be opened by anyone, on purpose, so that nobody takes the file mode for the check. Use
this one function in a new daemon and do not write your own, because a copy is not fixed when the
original is. A daemon that lets in someone more says so beside its call: see
[The daemons](../04-programs/daemons.md).

A user ID with no account is refused. Membership counts a user's primary group too, which is how the
installer's account is in `wheel`.

### kb_fuzzy

`kb_fuzzy` scores how well a few typed letters match a row: `sm` finds `System Monitor`. The letters must
be in order and need not be together. Higher is better, zero is no match, and an empty search matches
everything. Sort from high to low. No program calls it at present; only the tests do.

### Console keymaps

`kb_keymap_for(layout, variant)` gives the console keymap for a graphical keyboard layout. The installer
and `kdos-settingsd` both use it, so the disk's passphrase prompt and the desktop agree. It returns NULL
for a layout it does not know.

`kb_keymap_misses()` counts the characters of a text that would be typed differently at the boot prompt.
The installer uses it to refuse a passphrase you could not type there.

The table, `kb_keymaps.c`, is generated. Do not edit it. Run this after a build that changes kbd or
xkeyboard-config, and commit the result:

```sh
python3 src/libs/libkbase/genkeymaps.py --fs build/fs
```

`--check` exits 1 when the file differs from what the tree gives, and `--report` prints how well each map
fits. Each layout gets the map that types the fewest of its characters on another key. A layout that is
not Latin takes its map from a list in the generator, or else `us`.

Spanish takes `es-cp850`, because kbd has another map named `es` that hides the PC one. See
[kbd's note](../../../ports/core/base/kbd/kfs.md).

## libkcolor

`libkcolor` holds the one colour table of KDOS and the arithmetic on it. The boot menu, the installer,
the login screen and the desktop all take their colours from it, so they always agree.

**The palette** is the macro `KCOL_SCHEMES` in `kcolor.h`. It has the eight
[accents](../06-reference/glossary.md#accent), and each is nine colours in this order: primary, dim,
secondary, urgent, deep, text, variant, pdark and backdrop. To change a colour or add an accent, edit
this table and nothing else. How the theme files are made from it is in
[Theming](../02-user-guide/theming.md#how-the-theme-is-generated).

The tests hold each accent to two limits: a contrast of 7:1 between `text` and `deep`, and 4.5:1 between
the accent and `deep`.

**Dim is a fill, and muted is for text.** The dim colour is too faint to read. Every label takes the
colour from `kcol_muted()`, which is mixed towards the text colour until it reaches 4.5:1.

**Do not reorder the arithmetic or merge the two mixing functions.** The HLS conversions give the same
bytes as Python's `colorsys`. `kcol_mix` and `kcol_mixf` round differently, and each generated file was
written with one of them. The tests check both.

**Status colours never follow the accent.** `KCOL_GREEN` says that something worked and `KCOL_AMBER` that
something needs a look. `kcol_legible_hue()` changes only the lightness of a colour until it can be read
on two backgrounds, so a green stays green on a light one.

The library also writes the formats that cannot take the table itself:

- `kcol_limine_conf()` writes the look of the boot menu, without the two lines that name a picture and a
  font. `kdos-bootctl theme` uses it.
- `kcol_vtrgb()` writes the console's sixteen colours for `/etc/vtrgb`.
- `kcol_ansi()` gives a terminal's sixteen colours. Red, white and black are the accent's. Green and
  yellow are too, unless the accent's own are grey, blue or cyan. Then real ones take their place, so
  that an added line in a diff can be seen. Blue, magenta and cyan have fixed hues.
- `kcol_xterm256()` finds the nearest of the 256 indexed colours. It never picks one of the first
  sixteen, which a theme has changed.

`kcol_theme_name()` reads the accent the person chose, from `$XDG_CONFIG_HOME/kdos/accent`. An empty
answer means the default and is not an error.

## libktui

`libktui` draws full-screen programs in a terminal and reads the keyboard and the mouse. `kinstall` and
`kdosbuild` are built on it. `kdos-appbox` compiles it and calls nothing in it.

A program draws into a grid of cells. The library compares the grid with what the terminal shows and
writes only what changed.

Some parts are for a backend that draws pixels instead of characters: the pointer hook, the second input
queue, motion and the sprite table. Only the tests use them at present.

### Capabilities and the frame bracket

The library finds out by itself what the terminal can do. You do not need to ask.

- **Characters.** It picks one of three [glyph tiers](../06-reference/glossary.md#glyph-tier). KDOS's
  console font has 512 characters, and any other would show as a blank. Use the library's names for
  lines and marks, and not your own characters.
- **Colours.** It uses 24-bit colour when `COLORTERM` says so, in Konsole, and for a few values of `TERM`.
  Otherwise it uses 256 colours.
- **Keys.** It asks the terminal once, as the screen opens, whether it can report `Super`. The Linux
  console cannot answer and is not asked.
- **The Linux console.** It finds the real console under `sudo` too, which `Shift+Tab` and the console's
  colours need. It sets those colours for as long as it owns the screen, and then puts back the ones it
  found.

On a terminal that supports it, each frame is sent between two marks (`CSI ? 2026 h` and
`CSI ? 2026 l`), so that it appears at once. A frame left open freezes the screen, and the library
closes it on every way out.

`ktui_progress()` draws a plain bar, and its output must not change because the installer uses it. Change
`ktui_progress_ex()` instead, which has the other styles.

### Resizing, the caret and the pointer

**Resizing is your program's job.** When `ktui_resized` is set, call `ktui_draw_resize()` and then
`ktui_draw_invalidate()` in your loop. If you do not, the program goes on drawing at the old size.

**The caret.** Say where the person is typing with `ktui_term_caret()`. Without that call the cursor is
hidden.

**Running another program.** `ktui_run_console(argv)` gives the terminal to another program, waits for
Enter when it ends, and draws your screen again. `ktui_run_console_note(note, argv)` prints a line first,
such as how to come back from a shell.

**Looking at a screen without a terminal.** The library can draw at a fixed size into plain text. The
`--dump` options of `kdosbuild` and the installer use this, and it is how you see a layout mistake in a
test.

### Widgets

A widget comes in one of two forms, and some come in both:

- **One call for each frame.** `ktui_list`, the buttons and the checks draw themselves, read the keys, and
  return what happened.
- **Parts.** The text field, the slider, the table, the page strip, the dropdown and the menu have
  separate calls, such as `_draw`, `_key` and `_hit`, for a program with its own event loop.

**Give a control that comes and goes an ID of its own.** IDs are counted in the order you draw, so one
extra control shifts all those after it, and the focus with them. Put such a group between
`ktui_id_push("name")` and `ktui_id_pop()`, or name one control with `ktui_id_str()`.

`ktui_state(id, n)` keeps up to 64 bytes for one control between frames. It can answer NULL when its
table is full, so have a fallback.

**The text field** (`KtuiField`) has these rules:

- `ktui_field_key` handles the cursor keys, Home, End, Backspace, Delete, `Ctrl+U`, `Ctrl+W`,
  `Ctrl+Backspace` and ordinary characters.
- It passes everything else back as `KTUI_FIELD_PASS`: Enter, Esc, Tab, Up, Down, and each other Ctrl or
  Alt chord. So `Ctrl+S` never types an `s`.
- A paste waits until the next call of `ktui_field_key`. Call that on every wake, with NULL when there is
  no event.
- A secret field shows one bullet for each character and is one word to the word keys, so that its spaces
  do not show.

**Selection belongs to your program**, and no widget keeps it.

**Tables.** A column may have `KT_COL_SORT`, `KT_COL_RIGHT` or `KT_COL_RESIZE`. The table never reorders
your records: `ktui_table_sort()` sorts an array of indices, and records that compare equal keep their
order.

**Layout.** A `KtuiLay` hands out the rows of a page from the top, so you do not count them. Start it with
`ktui_lay_begin()` and take rows with `ktui_lay_row()`, `ktui_lay_gap()`, `ktui_lay_section()`,
`ktui_lay_field()` and `ktui_lay_cols()`.

**Text.** `ktui_draw_text()` stops at the width, `ktui_draw_text_fit()` ends a cut text with an ellipsis,
and `ktui_para()` wraps. Control characters are never sent to the terminal, because one would move the
cursor and spoil every cell after it. A TAB is drawn as one blank.

A dump cannot show that a text was cut. `ktui_draw_cut_count()` counts such texts, and
`testing/selftest.sh` refuses an installer page that has any at 80x33.

**The password meter.** `ktui_pw_meter()` rates by length alone: under 8 characters is short, 8 to 15
fair, and 16 or more good. The graphical installer uses the same limits.

**Dividers and folds.** `ktui_split()` cuts an area in two with a divider the person can move.
`ktui_fold_begin()` draws a heading that opens and closes its section, and `ktui_fold_end()` ends it.

**Dialogs.** `ktui_modal_alert()` has one button. `ktui_modal_confirm()` has two and starts on *no*, so a
doubled Enter never confirms something that cannot be undone. `Esc` is always *no*. The message wraps
only where you put `\n`, and is at most 50 characters wide.

### The sprite table

A sprite is a picture that fills whole cells. Only a backend that draws pixels shows it, and a terminal
shows the character you give as a fallback.

The table has 4,096 places and does not own the pictures. Register a function with
`ktui_sprite_evictor()`, which is called when the table lets go of a picture so that you can free it.
After `ktui_sprite_drop()` you free it yourself. A full table answers −1: draw the fallback, and never
store the −1 as a place.

### Colour

Draw with a [slot](../06-reference/glossary.md#slot), such as `KT_BG` or `KT_ERR`, and not with a number.
`KT_MID` is for labels and `KT_DIM` is a fill.

`ktui_theme_load()` takes the person's accent, and `ktui_theme_set()` takes the one your program names. A
colour from outside is brought to the nearest slot by `ktui_theme_nearest()`. Do not write a second
function for that.

`ktui_theme_night()` makes the colours warmer. Do not call it on the desktop, where KWin's Night Light
already warms the whole screen.

### Announcements

Each widget says what it is when it has the focus, with its role, label, value and place in its set, such
as "3 of 9". A new widget calls `ktui_announce()` too. Say only what you know: a wrong name is worse
than none. A secret field says that it is one and never what is in it.

No program reads these at present, so no screen reader speaks them. What works in the text installer is
in [Accessibility](../02-user-guide/accessibility.md).

### The cell's attribute byte

A cell holds a character, two slots, its style and up to three exact colours. The low byte of the
attribute holds styles such as bold and underline. The Linux console shows only reverse. The high byte
says which exact colours are set, and the shape of the underline.

Exact colours do not follow a change of accent, so only `ktui_draw_put()` and `ktui_draw_swatch()` take
them from you. Every other call takes slots.

### Two input queues

`poll_event` gives characters and cells, and it is the one to use. `poll_raw` gives key codes, presses,
releases and pixel positions, for a program that passes input on to another one.

A backend with no device of its own leaves `poll_raw` and `keymap` NULL, as the terminal does. When you
read both, take as many events from the first as `KtuiRaw.after` says before each raw one, or the order
is lost.

### Motion

`ktui_anim_start()` starts a value that moves over a fixed time, and `ktui_anim_value()` reads it. It
moves only on a backend with a frame clock. In a terminal and in a `--dump` it is at its end value from
the start.

## libkxdg

`libkxdg` starts applications and opens files by the freedesktop rules.

**Command lines.** `kxdg_exec_split` turns the `Exec=` line of a desktop entry into arguments, with no
shell. `kxdg_exec_quote` does the reverse. Every C program of KDOS that starts a desktop entry goes
through them. See [kdos-appbox](../04-programs/kdos-appbox.md#exec-lines).

**Entries.** `kxdg_launch_read()` reads how to start an entry, and answers −1 when it cannot be started.
It does not look at `NoDisplay` and `Hidden`, which only say whether the entry belongs in a menu. An
entry hidden from the menu may still be what opens a file.

### Typing an argument

`kxdg_mime_for_arg()` says what an argument is:

- A name that exists as a file is a path, whatever it looks like.
- `file:` is taken off, and the rest is a path.
- Anything else with a scheme is `x-scheme-handler/<scheme>`.

Percent signs are not decoded, so `file:///home/kdos/My%20Report.pdf` opens nothing. That is a fault in
KDOS, not in the caller.

### What opens a type

`kxdg_handlers()` lists the programs for a type, in this order:

1. your `[Default Applications]`;
2. your `[Added Associations]`;
3. the defaults in each directory of `$XDG_CONFIG_DIRS`;
4. each `applications/mimeinfo.cache`.

At each step `kde-mimeapps.list` comes before `mimeapps.list`. An entry that is not installed is passed
over. `kdos-appbox open` opens the default, or the only candidate, and asks when there are several and no
default.

### Recent files

`kxdg_recent_add()` adds a file to `recently-used.xbel`, which every desktop program shares. It keeps one
entry for each file and at most 60. `kxdg_recent()` lists one application's files, and
`kxdg_recent_all()` everyone's. A file that is gone is left out.

## libkpkg

`libkpkg` is the package manager as a library. `kpkg`, the `kdos` command, the build and the version
checker all find ports, read dependencies and compare versions with it. What the package manager does is
in [Packaging](../03-architecture/packaging.md).

**Finding a port.** A port is at `<repo>/<name>/`, or one shelf down at `<repo>/<shelf>/<name>/`.

| Function | Does |
|---|---|
| `kp_conf_set_repos` | Sets the directories to search, at most 8 |
| `kp_port_find` | Finds one port, in the first directory that holds the name. It answers 1, 0 when there is none, and −1 when one directory holds the name twice |
| `kp_port_dir` | The same, and ends the program when the name is there twice |
| `kp_ports_scan`, `kp_all_ports` | List every port. The second ends the program on a bad tree |
| `kp_depends_scan`, `kp_depends` | Read a recipe's `depends` line. The second ends the program when it is too long |

Two rules come with it:

- A `depends` line holds at most 128 names (`KP_MAX_DEPS`). A longer one is refused, never cut short,
  because a short list would build without the rest. Split a larger
  [meta port](writing-ports.md#a-meta-port).
- No shelf may be named `libs`. The recipe hash of every port without a source would take it in.

**Who owns a file.** `/bin/free` and `/usr/bin/free` are one file when `/bin` is a link. `kp_canon_path()`
gives the one spelling to compare, and `kp_owned_load()` and `kp_owned_owner()` already use it. If you
compare raw paths, you can delete a file another package needs. `kp_owned_load_some()` answers for a few
paths without loading them all. See
[Who owns a file](../03-architecture/packaging.md#who-owns-a-file).

**Changing the database.** Take the lock with `kp_db_lock()` first. Call `kp_db_settle()` before you
record a package and before you let go of the lock. It puts the files on the disk, so that a power cut
cannot leave a recorded package without its files. See
[What a power cut leaves](../03-architecture/packaging.md#what-a-power-cut-leaves).

**Facets and needs.** `kp_facet_of()` holds the rules for which files are for development or are
documentation, and `kp_facet_wanted()` names the packages a build needs the development files of.
`kp_needs_scan()` finds what a package needs to run. Change these rules here and nowhere else. See
[Facets](../03-architecture/packaging.md#facets) and
[Run-time needs](../03-architecture/packaging.md#run-time-needs).

**Comparing versions.** Use `kp_vercmp` for every question of which version is newer. `kdos cve`,
`kdos update`, `kdos-bootctl`, Discover and the pack daemon all do, and a second rule would give two
answers for one machine.

**Hashes and the package store.** `kp_hash.c` holds the
[recipe hash and the build-config hash](../03-architecture/packaging.md#deciding-what-to-rebuild), and
`kp_store.c` the [package store](../03-architecture/packaging.md#the-package-store).

## libksig

`libksig` signs the package index, packs and slot images, and checks their signatures, with Ed25519.

The cryptography is Monocypher 4.0.3, in `src/libs/libksig/monocypher/`. Never edit those files: they are
upstream's own, and `UPSTREAM` records the version, the address and the checksum. It was chosen because it
links nothing and uses no memory of its own, and because its licence (CC0 or BSD-2-Clause) allows a copy.

Three rules hold:

- **A key that comes with the signed file is never trusted.** The signature only says which of your own
  keys to check it with.
- `ksig_keygen` fails when the kernel gives it no random data. There is no weaker way.
- A secret key is in memory only during the call that uses it.

A keyring is every `*.pub` file in a directory, in the order of their names, and at most 16. Files past
that are named on the error output and are not trusted.

## libkbuild

`libkbuild` finds the build's phases, makes the build plan and decides what a snapshot holds. It also has
`kj_*`, which reads JSON and refuses a document that is not whole. It is covered in
[The build system](build-system.md#libkbuild).

## libkproc

`libkproc` reads the running machine from `/proc` and `/sys`: processes, memory, processors, disks, power
and sensors. `kdos-oomd` and `kdos-energyd` find boxes with it, and `kdos-tools` reads the battery. Only
the tests use the rest at present.

**The directory it reads can be moved.** `kpr_root_set()` points it at a recorded copy, which is how the
daemons are tested. Set `$KPR_PASSWD` as well in a test, or user names come from your own machine. Keep a
new reading inside the library, so that it can be moved too.

**Which box a process is in.** The library climbs from the process to podman's `conmon` and takes the
box's name from there. Use `kpr_box_of_pid()`, or `kpr_box_of()` when you already hold a list of
processes. Both daemons must agree on this, so do not write another way.

When you add a reading, keep to these:

- **Compare a process's start time with the uptime only.** Another clock gives a wrong age.
- **Read into a buffer** with `kpr_read_into_proc()` or `kpr_read_into_sys()`. When the buffer is full the
  value may be cut, so read it again whole. `kpr_slurp_proc()` is for files with no size limit, such as
  `/proc/cpuinfo`.
- **Keep only what cannot change**, such as a processor's name, and keep it together with
  `kpr_root_gen()`. A disk's size and the list of sensors can change, so read them each time.
- **List a directory of sensors** with `kpr_sysfs_indices()`. Their numbers have gaps.
- **`KprCpu.ncpu` is the highest processor number plus one**, and some in between may be off. Use
  `kpr_cpu_online()` for the count.
- **A `busy_percent` of −1 means the graphics driver gives no figure.** Only amdgpu and NVIDIA's library
  do. Show the engine time instead, and say that it is that.

## libkpack

`libkpack` reads and writes [packs](../06-reference/glossary.md#pack). It does not mount or run one, which
is the job of `kdos-packd`. The rules of the format are in
[Packs and boxes](../03-architecture/packs-and-boxes.md#rules-the-format-keeps).

**Raise the format number when you change which bytes the hash covers.** If you do not, every pack already
released fails its check and does not mount. The library reads every format from `KPK_FORMAT_MIN` (1)
to `KPK_FORMAT` (2), and writes the newest.

The index (`kpk_index.c`) holds the SHA-256 of every pack, so one signature covers them all. The solver
(`kpk_solve.c`) puts the packs a box needs in the order they are mounted.

## Adding a library

1. Decide what it owns. Split by who uses it and not by topic: `libkproc` is separate so that `kpkg` does
   not carry it.
2. Pick a prefix, and use it on every exported symbol. Keep the library's state private, behind functions.
3. Place it in the [dependency order](#dependency-direction), with nothing pointing back up.
4. Link nothing but the C library; see [The constraint](#the-constraint).
5. Add its files and its include path to the `build.sh` or `CMakeLists.txt` of every program that uses it,
   and to the scripts in [How the libraries are built](#how-the-libraries-are-built). `kinstall` is built
   twice, by `130_kinstall.sh` and by `src/system/kdos-installer/build.sh`, and both must compile the same
   files. So must the three lists for the recipe reader: in `ports/srclib.sh`, in
   `src/devtools/kdos-portup/main.c` and in `testing/selftest.sh`.
6. Add its tests to `src/libs/selftest.c`.
7. Add it to the step of `testing/selftest.sh` that compiles every program, so that a change to the header
   fails in minutes and not hours into a build.
8. Add a row to [The set](#the-set) and a section to this page.

Then run the tests. Run them a second time with the sanitizers when you touched code that reads a file:

```sh
testing/selftest.sh
CC="cc -fsanitize=address,undefined -g" testing/selftest.sh
```

## See also

- [Writing desktop software](writing-desktop-software.md) — KDOS's Qt, QML and KWin code
- [Testing](testing.md) — the test program and the fixtures
- [The design language](../03-architecture/design-language.md) — what each colour is for
- [The build system](build-system.md) — the phases, and where `libkbuild` fits
- [The daemons](../04-programs/daemons.md) — the programs these libraries run in as root

<!-- book-nav -->
---

*Part V — Building and developing, chapter 35.* Previous: [34. Build troubleshooting](build-troubleshooting.md) · [Contents](../README.md) · Next: [36. Writing desktop software](writing-desktop-software.md)
