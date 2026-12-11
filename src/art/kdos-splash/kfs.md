## About
`kdos-splash` is the boot animation: the picture you see while the system starts, until the login
screen takes over. It draws straight to `/dev/fb0`, the kernel's framebuffer device, which is a
plain block of memory that the screen shows. It needs no graphics library and no desktop.

The animation has three forms, and the kernel command line (the options the boot menu passes to
the kernel) picks one:

- By default, the KDOS mark fades in from black.
- With `kdos.splash=phosphor`, it plays Phosphor mode's CRT power-on.
- With `kdos.splash=snow`, the holiday look's flakes fall behind the mark for the first seconds.

After that it shows the list of boot stages under a progress bar, until `rcS`, the boot script,
hands the screen to the display manager.

One process covers the whole boot. The
[initramfs](../../../docs/kdos/06-reference/glossary.md#initramfs), the small system that runs
first and mounts the real one, starts it. It survives `switch_root`, the step that moves from the
initramfs to the real system. Later stages reach it through the FIFO `/dev/.kdos-splash`; a FIFO
is a named pipe, a file that one program writes to and another reads from. What the splash draws,
the commands it takes and the three facts about the framebuffer that constrain it are in
[The splash](../../../docs/kdos/03-architecture/boot-and-init.md#the-splash).

The build compiles one C file and installs one font. `build.sh` compiles `kdos-splash.c` to a
static binary, one that carries all its code and needs no shared library at run time. It also
decompresses Terminus' 16-pixel console font from [terminus-font](#port-terminus-font) to
`/usr/share/kdos/splash.psf`, the file the program loads its glyphs from. The image step
`script/phases/70_image/090_initramfs.sh` copies both into the initramfs. When the binary is
missing the build warns and the machine boots with no splash.

## Flags
- `-static-pie` — Links a static, position-independent executable: one with every library built
  in, which can be loaded at any address. The initramfs step copies `kdos-splash` with a plain
  `cp`, without the shared libraries it gathers for its other programs, so the binary must need
  none.
- `-I"$LIBS/libkcolor"` — Tells the compiler to look for header files in the tree's colour
  library, where it finds `kcolor.h`. The splash takes only the header's table of accent schemes.
  The table is compiled in because no `/etc/kdos/accent` can be read when the initramfs starts
  the splash. It links no code from libkcolor.
- `-lm` — Links the maths library, for the `sin` and `pow` the animation's curves are computed
  with.
- `-O2`, `-Wall` — The tree's optimisation level, which `$CFLAGS` already carries and the command
  names again, and the usual compiler warnings.

## Notes
**Two commands end the splash**, and both return only once it has stopped drawing. While it
draws, the splash holds the foreground virtual terminal (VT), the kernel's text console, in
`KD_GRAPHICS` mode, so no console text lands on the picture.

- `quit` puts the VT back in text mode with its cursor shown. It is for when a text prompt comes
  next: the initramfs's rescue shell, or a single-user boot's `sulogin`. The VT then redraws the
  boot messages it buffered. The `quit` client does the same even after the splash has gone, but
  only on a VT in `VT_AUTO` mode. A splash killed before it finished therefore does not leave the
  rescue shell or getty drawing nothing.
- `handoff` is what `rcS` sends on every other boot. It runs no power-off animation. It draws the
  settled frame once more and leaves it on the framebuffer, with tty1 in graphics mode. That frame
  stays up until the greeter's compositor sets its first display mode, and KSplash's bar carries
  on from it. (The greeter is the login screen, and a compositor is the program that draws a
  graphical session's windows on the display.) `kdos-getty` puts the VT back into text mode when
  it has to show a prompt there instead.

**After `handoff` the splash holds the frame** until a compositor has drawn over it, then blanks
the framebuffer and exits.

The blank matters. A compositor that lets go of the display later, at a login or a logout,
uncovers whatever fbdev's buffer holds (fbdev is the kernel's framebuffer layer). That must be
black, not a stale boot picture. The blank has to land before that hand-back, since the kernel
shows fbdev's buffer again in the instant the compositor drops DRM master. DRM is the kernel's
graphics interface, and its master is the one program allowed to set what the display shows.

The hold works like this:

1. The splash pans the framebuffer every 100 ms. A pan refused with `EBUSY` means a DRM master
   holds the device, which after the hand-off can only be a compositor.
2. On the first `EBUSY` it opens the DRM card (`dri/card0` to `dri/card3`, the first with a lit
   CRTC, the part of a card that sends a picture to one display). It asks `DROP_MASTER` so that a
   stray `EBUSY` leaves no master behind, and records the framebuffer each lit CRTC scans out.
3. When a CRTC scans out a different framebuffer, the compositor's first frame is on the display.
   The splash zeroes the framebuffer unseen and exits.

It does not blank on the first `EBUSY`. That comes before the compositor's first mode set, the
moment it chooses the display's resolution. fbdev's deferred-I/O flush writes into the buffer
still on the display whoever is master, so a blank then would show black for the rest of the
compositor's start. On virtio-gpu the greeter's KWin draws its first frame about 0.6 to 0.7 s
after the first `EBUSY` (a live session's about 1.0 to 1.1 s), and the greeter's picture appears
2.6 to 3.4 s after it.

The other ways the hold ends:

| Reason in the log | When | Blanks? |
|---|---|---|
| `margin` | 5 s past the first `EBUSY` with no new frame seen — always the way out where no card or lit CRTC could be read; it ends 1.6 to 2.4 s after the greeter appears | yes |
| `text` | tty1 returns to text mode — before any `EBUSY` (`kdos-getty`'s prompt), or after one (a login typed inside the margin, blanked a frame after fbdev's buffer is back) | only after an `EBUSY` |
| `fb-gone` | `FBIOGET_VSCREENINFO` fails: a native GPU driver replaced the firmware framebuffer, and its mode set has replaced the frame | no |
| `timeout` | 60 s, whatever it has seen | yes |
| `signal` | the process is told to stop | yes |

tty1 entering `VT_PROCESS` mode is logged and ends nothing. The greeter's session start hangs
tty1 up, and the descriptor opened in the initramfs then answers `EIO`. The splash reopens tty1
through a descriptor on the devtmpfs `/dev` it opened before `switch_root`. (A descriptor is a
program's handle on an open file, and devtmpfs is the kernel's own filesystem of device files.)

Every way out writes one line to the kernel log, which `dmesg | grep kdos-splash` shows:
`kdos-splash: hold ended by <frame|margin|timeout|signal|fb-gone|text> after …`. The line gives
the times of `VT_PROCESS` and the first `EBUSY`, counted from the hand-off. The self-test drives
the hold through a preloaded stand-in for `/dev` (`testing/fixtures/splash-hold/shim.c`).

**Colours and contrast.** A stage closed with `skip` reads `SKIP` in the tagline's colour. The
tagline is text, so it holds WCAG AA contrast, 4.5:1, on the ground in every scheme. WCAG is the
web accessibility standard, and 4.5:1 is the least contrast its AA level allows for ordinary text.

- Where the scheme's `pdark` (`KT_MID`'s slot) reaches that floor, the tagline is `pdark`.
- Otherwise it is `pdark` moved toward `primary` one percent at a time until it does. This is the
  case for Amber and Ice, whose `pdark` is 3.56:1 and 4.42:1.

The walk aims at 4.52 rather than the floor itself. The splash measures with the WCAG formula in
floating point, while libkcolor's `kcol_contrast`, which the self-test judges with, rounds each
channel through a table. The detail lines under a failed stage's `WHY:` are in the scheme's text
colour.

**A GPU driver that loads late.** A GPU driver loaded after `switch_root` replaces the firmware
framebuffer under the running splash (`vmwgfx`, `i915`, `amdgpu` and `nouveau` are modules the
initramfs does not carry). Every call on the old `fb0` descriptor then fails. The splash checks
the descriptor once a frame. When it has gone, the splash opens `fb0` again through its descriptor
on the devtmpfs `/dev` until the driver's framebuffer registers, lays the picture out for that
size and draws on. The boot is then not black from the device manager to the greeter. The
self-test replaces `fb0` with a larger one under a running splash through the same stand-in for
`/dev`.

**Choosing the motion.** The motion comes from the kernel command line because the power-on runs
in the initramfs, before any root filesystem with a setting in it is mounted. Two things help when
you work on the splash: `KDOS_SPLASH_CMDLINE` names a file read in place of the kernel command
line, and `kdos-splash preview` takes the motion and then an accent as optional last arguments.
Every motion and every scheme can therefore be rendered and compared on a development host.

**The snow.** Modern is the name of the default motion, the fade from black. The snow is drawn
from each flake's index through an integer hash, so a boot and a `preview` at the same second draw
the same flakes. It falls only in the band above the rule, never over the stage list. Flakes start
for six seconds and each falls once more, so the frame a hand-off holds, which KSplash starts
from, is Modern's, and the self-test compares the two pixel for pixel. The frames come every 66 ms
while flakes can still be falling and every 90 ms after, as in Modern.

**The release under the wordmark.** The line under the wordmark names the release:
`Kool Desktop Operating System 0.3`, with `+<BUILD_ID>` on any build but a release one. It comes
from a root's `/etc/kdos-release` (its `VERSION`), or from `/etc/os-release`'s `VERSION_ID` and
`BUILD_ID` when there is no record. The splash, `kdos version`, the boot menu, the installer and
the greeter therefore give one form.

Getting the right release takes two steps:

- When it starts, the splash reads the initramfs's copy.
  `script/phases/70_image/090_initramfs.sh` takes that copy from the image, where
  `script/phases/70_image/045_identity.sh` wrote it. It is the release of the image that built
  the initramfs, and an installed machine keeps one initramfs across every update that is not a
  slot image.
- For that reason the initramfs's `sp_root_release` runs
  `KDOS_SPLASH_ROOT=/newroot kdos-splash release` before `switch_root`. The client reads the
  mounted root's record and sends it as `R<release>`, and the running splash draws that instead.
  The running splash cannot read the record itself, because after `switch_root` every path it
  opens is in the emptied initramfs.

A root with neither file gives the name alone. A release too wide to share the name's line within
nine tenths of the screen takes its own line under the tagline, in the tagline's colour, and the
self-test holds that line to 4.5:1 too. `KDOS_SPLASH_ROOT` names a directory whose `etc/` is read
in place of `/etc`. In `preview`, `KDOS_SPLASH_NEWROOT` names the root whose release arrives at
the sample boot's `switch_root`.

KSplash's copy of the picture (`kdos-plasma-look`) draws the name without the release, and keeps
the rule two lines under the tagline. At the login the release leaves the name's line, and when it
had a line of its own the rule and the bar move up by two lines.

**When the splash does not run.** The same command line decides whether the splash runs at all.
`run` without `quiet` exits at once, so the verbose and single-user entries show the boot's text
instead.

**The progress bar.** The bar gives the initramfs a fixed first share and `rcS` the rest. The
splash finds the boundary from its own root. `/init` is there while the initramfs runs and gone
once `switch_root` has emptied it, so the first `total` that arrives with `/init` missing is
`rcS`'s. `preview` replays a whole boot through the same commands, its failed stage and the
stages after it included, so one render shows the bar, the pinned failure and the reason panel
together.

**The font.** `splash.psf` is decompressed at build time because `font_load()` reads a bare PSF1
or PSF2 file (PSF is the console font format), and the static binary carries no decompressor. It
falls back to `/usr/share/consolefonts/ter-v16n.psf` and then exits without drawing. Every failure
path in the program does the same, so a missing font costs the splash and never the boot.

**The Python scripts.** The three Python scripts beside the C file run on a development host,
never in the build (`genbanner.py` needs Pillow, and `genbackdrop.py` Pillow and NumPy):

- `genlogo.py` writes the terminal banner `fs/usr/share/kdos/logo.txt` from `penguin.h`.
- `genbanner.py` restamps the two caption lines of the boot menu's banner,
  `fs/usr/share/kdos/boot/kdos-banner.png`.
- `genbackdrop.py` draws the menu's backdrop, `fs/usr/share/kdos/boot/kdos-backdrop.png`, from
  that banner.

Their output is committed, so changing the mascot or a caption means running the script and
committing what it writes.
