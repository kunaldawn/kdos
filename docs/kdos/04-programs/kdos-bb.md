# kdos-bb

`kdos-bb` is the demo that ships with KDOS: animation drawn in text characters, with music, run from
a terminal. It is a fork of `bb`, the AA-project's 1997 demo. It works on a text console, in Konsole
and over ssh.

## Running it

```sh
kdos-bb                 # the whole demo, with music
kdos-bb 2               # start at stage 2: the credits
kdos-bb -loop           # play in an endless loop
kdos-bb -nosound        # silent
```

It has no entry in the Start menu, and it starts at once, without asking anything. The music goes to
ALSA's `default` device, which is PipeWire in a desktop session. For a login with no session, see
[Audio on a bare console](#audio-on-a-bare-console).

The demo has three stages, one for each soundtrack. A digit says where to start:

| Stage | Plays |
|---|---|
| 1 | The scenes and the authors' biographies, the credits, then the closing text |
| 2 | The credits, then the closing text. The end of stage 1 flashes past first |
| 3 | The closing text |

### Keys

| When | Key | Does |
|---|---|---|
| During the demo | `s`, `S`, `Backspace` | Skip to the next soundtrack |
| During the demo | `q`, `Esc` | Quit |
| In the closing text | `b`, `k`, `↑`, `Backspace` | Back half a screen |
| In the closing text | `f`, `j`, `Space`, `↓`, `←` | Forward half a screen |
| In the closing text | `1`, `2`, `3` | Switch to that soundtrack |
| In the closing text | `q`, `Q`, `Esc` | Fade out and leave |

The closing text turns its own pages, then fades out and the program exits. Any key stops the
automatic turning, and from then on you turn the pages and leave with `q`.

You can resize the window while the demo runs. The picture takes the new size at the next scene.

## Synopsis

```
kdos-bb [aalib-options] [-loop] [-nosound] [-mixer] [N]
```

| Option | Does |
|---|---|
| `-loop` | Play in an endless loop from the chosen stage, without the closing text |
| `-nosound` | Run silent. The closing text then takes a fixed 150 seconds |
| `-mixer` | Show the mixing switches and the sample rate first, and wait for Continue |
| `N` | The stage to start at, `1` to `3` |
| `-driver`, `-kbddriver`, `-mousedriver` | Select an AAlib output, keyboard or mouse driver |
| `-width`, `-height`, `-minwidth`, `-minheight`, `-maxwidth`, `-maxheight`, `-recwidth`, `-recheight` | Size hints for AAlib |
| `-dim`, `-bold`, `-reverse`, `-normal`, `-boldfont`, `-no<attr>` | Which character attributes may be used |
| `-extended`, `-eight` | Use all 256 characters; use eight-bit ASCII |
| `-font <font>` | Name the console font where AAlib cannot determine it |
| `-inverse`, `-noinverse`, `-bright <val>`, `-contrast <val>`, `-gamma <val>` | Image controls |
| `-nodither`, `-floyd_steinberg`, `-error_distribution`, `-random <val>` | Dithering |
| `-dimmul <val>`, `-boldmul <val>` | Brightness factors for dim and bold characters |

AAlib takes its own options first, and it reads the same ones from the `AAOPTS` environment
variable. Anything else that is not in the table, `-help` included, prints a usage summary and exits
with status 1. `man kdos-bb` lists every option.

Do not combine `-loop` with stage 3. There is nothing to repeat, so the program shows nothing, reads
no keys and keeps one processor core busy until you `kill` it.

The `-mixer` screen lists seven switches, `0` to `6`, then `7` for the sample rate (5512 to 48000 Hz)
and `8` for Continue. Without `-mixer` the demo mixes at 48000 Hz.

| Exit status | Meaning |
|---|---|
| 0 | The demo finished, or you quit it |
| 1 | An unrecognised argument, or a terminal ncurses cannot describe |
| 2 | AAlib could not start any output driver |
| 3 | AAlib could not start the keyboard |

If ncurses prints `cannot initialize terminal type`, `TERM` is unset or unknown. Put `TERM=linux` or
`TERM=xterm-256color` in front of the command.

If the sound system cannot start, the demo says `Sound initialization failed` for a second and runs
silent. A module that cannot be loaded gives `Failed to load module`, and that track is silent.
Modules are looked for in `/usr/share/kdos-bb`, then in the working directory.

## Files

| Path | What |
|---|---|
| `/usr/bin/kdos-bb` | The program |
| `/usr/share/kdos-bb/bb.s3m`, `bb2.s3m`, `bb3.s3m` | The three soundtracks |
| `/usr/share/man/man1/kdos-bb.1` | The manual page |
| `/usr/share/licenses/kdos-bb/COPYING`, `AUTHORS` | The licence, GPL-2.0-or-later, and the original authors |

The port is `src/art/kdos-bb`. It is built in the `41_system` phase and links `aalib`, `libmikmod`
and `ncurses`.

## Audio on a bare console

An ssh login, or root on a serial console, has no PipeWire, so ALSA's `default` cannot be opened and
the demo is silent. Send it straight to the sound card:

```sh
KDOS_ALSA_DEFAULT=kdos_card kdos-bb
```

`kdos_card` and PipeWire exclude each other: while one holds the card, the other cannot open it. If
PipeWire is meant to be there and is not running, ALSA reports `Host is down`. Both names come from
`/etc/alsa/conf.d/99-kdos-pipewire.conf`, described under
[The session](../03-architecture/session.md#reaching-the-graph-from-a-plain-alsa-program-on-the-host).

If even the card cannot be opened, check what the boot did. `/etc/init.d/01_udev.sh` loads the sound
driver, and `/etc/init.d/50_alsa.sh` restores the saved volume, or sets a usable one where nothing
was saved.

## The fork

KDOS takes no further changes from upstream `bb`. `KDOS-FORK`, in the port's directory, lists every
difference from version 1.3rc1, file by file, with its reason. Why KDOS forked a demo is under
[Decisions](../01-philosophy/decisions.md#freezing-a-demo-rather-than-writing-one).

The scenes, the greetings, the credits and the biographies are the AA-project's own. The fork adds
the KDOS mascot in two places, rewords the screens that would be false on KDOS, and replaces
upstream's questions at the start with `-nosound` and `-mixer`. A reworded screen keeps its number of
entries, because each entry takes a fixed slice of the soundtrack.

Upstream's configure script does not work with GCC 14. `src/aconfig.h` states its answers by hand,
and `build.sh` calls the compiler on the list of sources.

## How the code is organised

The rest of this page is for people who change the demo. The code is in `src/art/kdos-bb/src/`:

| File | Holds |
|---|---|
| `bb.c` | The arguments, the stages, the keys, and the frame loop with its cap |
| `main.c` | The music: loading, the mixer thread, the servo and the `-mixer` screen |
| `timers.c` | The scene clock, and the means to hold it back |
| `credits2.c`, `textform.c` | The closing text: its scroll and keys, and its words |
| `scene*.c`, `credits.c`, `messager.c` | The scenes, the credits and the biographies |
| `kdostux.c` | The mascot, written by `genimg.py` on a development host and never by the build |

### Memory rules

The demo was written for 32-bit x86 with glibc. Three mistakes that are harmless there corrupt memory
or flood the build with warnings on x86-64 or with musl:

- Clear a buffer at the element size it was allocated at. `clear_zbuff()` allocates per `int`, and
  clearing it per `long` is twice the size on x86-64.
- Move overlapping memory with `memmove`, never `memcpy`. The scroll in `messager.c` does this.
- Leave `REGISTERS(n)` in `config.h` empty. The attribute it is meant for exists only on 32-bit x86.

## Drawing a frame

A scene says how often it moves, and never how often it draws. With no limit the loop draws thousands
of frames a second, the terminal cannot keep up, and the picture tears.

The frame loop therefore draws at most once every 16 ms (`BB_FRAME_US`). Keep that number just under
1/60 of a second, which is the rate fourteen of the scenes move at. A longer period misses every
second step and halves the frame rate; a shorter one draws frames nobody sees. The period runs from
the start of one frame to the start of the next, so a slow draw on a large terminal does not lengthen
it. After a stall the loop moves its deadline forward instead of drawing the missed frames.

A frame at full screen is larger than a pseudo-terminal holds, so it cannot arrive in one piece.
`bbflush()` writes each one between `ESC [ ? 2026 h` and `ESC [ ? 2026 l`, which is synchronized
output. A terminal that supports it, as Konsole does, shows nothing until the frame is complete. Other
terminals ignore it. Draw only through `bbflush()`, never with AAlib's `aa_flush()` directly.

## Keeping time with the music

Every scene ends at a fixed time, so a beat that runs late is skipped and not stretched. The scenes
were composed to the length of their tracks:

| Block | Track | Length |
|---|---|---|
| Stage 1 | `bb.s3m` | 287.7 s, after a silent opening of 24 s |
| The credits | `bb2.s3m` | 111.5 s |
| The closing text | `bb3.s3m` | 278.6 s |

The music runs on the sound card's clock. When the card stops for a moment, or runs at a slightly
different rate, the picture gets ahead of it. Left alone, that gap only grows.

### The servo

`sound_sync()` closes the gap. It compares the scene clock with the player's position every 200 ms
(`BB_SYNC_US`), smooths the difference (`BB_SYNC_ALPHA`), and trims the scene clock a little on every
turn of the loop. The trim is never more than 5% (`BB_SYNC_PPM`), so no scene jumps and the clock
never runs backwards.

Rules to keep when you change it:

- **Pay the correction continuously.** Paid in one piece, it lengthens one frame, and you see it.
- **Keep the limit above the steady difference between the two clocks.** Below it the gap grows
  again.
- **Add no dead band.** Small errors that are forgiven add up to drift.
- **Keep the phase a track starts with.** The sound you hear is behind the player's position by the
  audio buffers, whose length the demo cannot see.
- **Time the servo on the untrimmed clock**, and reset its reference point `base` only when a track
  starts or restarts, or when the clock overflows after about thirty-five minutes. Any other reset
  forgives the gap for good.
- **Do not read a loaded module's position before `play()`.** It is zero, and looks like a player that
  is 24 seconds behind.
- **Read `sngtime`, not `song_progress()`.** The second assumes 64 rows to a pattern, which these
  modules do not keep to.

The comments in `main.c` give the measurements behind each rule.

### The closing text

The closing text follows the player's position, or the fixed 150 seconds when there is no sound. It
ends its scroll at 940 thousandths of the track (`SCROLL_ENDS_AT`), a little before the music does.
It moves a screen at a time, because each move is a cross-fade of one second: moving by lines would
keep the page in motion and nobody could read it.

## The mixer runs on its own thread

libmikmod has to be called often enough to keep the sound card's buffer full. In the drawing loop
that call would wait whenever the terminal is slow, and the music would stutter. So the mixer has its
own thread, which wakes every 10 ms (`SOUND_TICK_NS`).

The thread asks for real-time scheduling at priority 10 (`SOUND_RT_PRIO`). That is below the audio
server, which must be able to interrupt it, and above ordinary threads. The `audio` group, which every
person's account is in, is allowed it by `/etc/security/limits.d/25-pw-rlimits.conf`. An ssh login
does not read that file. Where the request is refused, the demo goes on with less:

| The system allows | The demo does |
|---|---|
| Real-time scheduling | Runs the mixer at `SCHED_FIFO` 10 |
| No real-time scheduling | Sets the drawing thread's nice value to 5 (`SOUND_RENDER_NICE`) |
| Neither | Runs the mixer as an ordinary thread |
| No thread at all | Feeds the mixer from a timer in the drawing loop |

Rules to keep:

- Never wrap a libmikmod call in `MikMod_Lock()`. The library takes that lock itself and it is not
  recursive, so the process stops dead.
- Stop and join the mixer thread before you free a module or shut the library down.
- Sleep at the end of every turn of the thread. At real-time priority a loop that does not sleep can
  freeze a machine with one core.
- Leave the ALSA buffer at libmikmod's 250 ms. A shorter one gives crackles.

The thread also relies on the two patches the [`libmikmod`](../06-reference/ports-catalogue.md#music-libs)
port carries: one keeps an update from sleeping in the audio write, and one keeps a missing `default`
device from aborting the program.

## Debugging

```sh
KDOS_BB_DEBUG=1 kdos-bb 2>~/sync.log
```

Redirect the error output, because the terminal is where the demo draws. The trace says how the mixer
is being fed, whether libmikmod has threads, and whether each module loaded. Every five seconds it
adds a line like this:

```
kdos-bb: sync  demo   80.01s, player  278/1000, held  -829016 us, err   1620 us, worst gap 10102 us
```

| Field | Meaning |
|---|---|
| `demo` | Seconds into the current track, on the scene clock |
| `player` | How far through the module the player is, in thousandths |
| `held` | The whole correction so far. Positive means the card lost time; negative means the player ran ahead. A smooth climb is a card at the wrong rate, and each step is one stutter |
| `err` | The largest error not yet corrected since the last line. If it climbs line after line, the 5% limit is too low |
| `worst gap` | The longest the mixer thread waited. Only a gap longer than the 250 ms buffer is heard |

`player` is not exactly proportional to the time, so compare it with what a correct run reports. A
reading above its row is ahead of the picture, and one below it is behind:

| Seconds into the track | 20 | 40 | 60 | 80 | 100 | 140 | 180 | 220 | 260 |
|---|---|---|---|---|---|---|---|---|---|
| `bb.s3m` | 83 | 151 | 218 | 292 | 353 | 495 | 636 | 771 | 906 |
| `bb2.s3m` | 166 | 333 | 500 | 666 | 834 | — | — | — | — |
| `bb3.s3m` | 59 | 132 | 205 | 278 | 350 | 496 | 641 | 787 | 932 |

## Building and changing it

The port builds only where AAlib and libmikmod are installed, which is inside the KDOS build:

```sh
make build BUILD_ARGS="--phases 41_system,70_image --rebuild kdos-bb"
```

To see it on a booted image without packing a new one, use
[the fast loop](../05-developer/testing.md#the-fast-loop) with `KDOS_QUICK_PHASES=41_system`. To hear
it in the [test rig](../05-developer/testing.md#the-flags), give `testing/vnc-shot.py` the `--audio`
flag; without a sound device the demo runs silent.

After a change to a buffer, build the sources once with `-fsanitize=address,undefined`. After a change
to the timing, compare the trace with the table above.

## Rules for other AAlib and libmikmod programs

- **Recommend the `curses` driver as well as `linux`.** The `linux` driver needs `/dev/vcsa`, which
  an ordinary user cannot open. AAlib then tries `curses`, `stdout` and `stderr`, and the last two
  scroll a new block of text up the screen for every frame.
- **Register every module loader your music needs**, or call `MikMod_RegisterAllLoaders()`. A format
  with no loader plays silence.
- **Cap the frame rate in the program.** AAlib does not.
- **Call `aa_resize()` where the picture may change size.** Nothing calls it for you.

`kdos why kdos-bb` prints the first two on an installed system.

## See also

- [The session](../03-architecture/session.md#audio) — how ALSA's `default` reaches PipeWire
- [Decisions](../01-philosophy/decisions.md#freezing-a-demo-rather-than-writing-one) — why a fork
- [Testing](../05-developer/testing.md#the-flags) — the rig and its flags
- [The kdos command](kdos-command.md#kdos-why-and-kdos-explain) — `kdos why`

<!-- book-nav -->
---

*Part IV — Programs, chapter 29.* Previous: [28. The kdos command](kdos-command.md) · [Contents](../README.md) · Next: [30. How KDOS is built](../05-developer/how-kdos-is-built.md)
