# kdos-bb

`kdos-bb` is the audio-visual demo that ships with KDOS: animation and music that you start from a
terminal and watch. It is a hard fork of `bb`, the AA-project's 1997 demo. A hard fork is a copy
that is maintained separately and takes nothing further from the original.

The demo is a sequence of animated scenes drawn entirely in text characters. AAlib, the ASCII-art
library, does the drawing. The music is three tracker modules played by libmikmod. A tracker
module stores music as instrument samples plus patterns of notes, and the player renders it into
audio in real time. All three tracks are in the S3M format (`.s3m`).

The demo runs in any text terminal, whether a bare virtual console, a Konsole window on the
desktop or an ssh session.

The chapter has two audiences:

- **To watch the demo** you need only [Running it](#running-it), [Synopsis](#synopsis) and
  [Files](#files). For sound outside a desktop session, also read
  [Audio on a bare console](#audio-on-a-bare-console).
- **To work on the program**, or to build something else on the same foundations, read the rest.
  The foundations are AAlib for the picture, libmikmod for the music, and a pseudo-terminal between
  the program and the screen. A pseudo-terminal is the kernel's two-ended channel that connects a
  program to a terminal window. This part explains how the fork paces its frames, how it keeps a
  frame from tearing, how it keeps the picture in step with the music, and the measurements that
  set each limit.

Start the second part at [How the code is organised](#how-the-code-is-organised). It says where
each piece lives and defines the terms the later sections use. Two other places are useful
background. The chapter on the [session](../03-architecture/session.md#audio) covers audio
routing, and
[Every frame is bracketed in synchronized output](#every-frame-is-bracketed-in-synchronized-output)
says what a terminal has to honour.

## Running it

Type one of these in a terminal. The text after each `#` says what that form does:

```sh
kdos-bb                 # the whole demo, with music
kdos-bb 2               # start at stage 2: the credits
kdos-bb -loop           # play in an endless loop
kdos-bb -nosound        # silent
```

A bare `kdos-bb` starts at once. Music is on and nothing asks about the mixer, so there is nothing
to answer first. The demo has no launcher in the Start menu, so you run it from a terminal.

The music plays through whatever ALSA's `default` device names. ALSA is the Linux kernel's sound
system, together with the library that programs use to reach it. In a desktop session `default` is
PipeWire, the desktop's sound server. For a login with no session, see
[Audio on a bare console](#audio-on-a-bare-console).

The demo is in three **stages**, one per soundtrack. A digit on the command line picks where it
starts:

| Stage | Starts at | Plays |
|---|---|---|
| 1 | The beginning | The scenes and the four author biographies to `bb.s3m`, the credits to `bb2.s3m`, then the closing text to `bb3.s3m` |
| 2 | The credits | The credits, then the closing text |
| 3 | The closing text | Only the closing text |

Stage 2 does not cut straight to the credits. It enters the program at the third author biography
as if `s` had already been pressed. The rest of the first block flashes past in a moment and the
demo settles at the credits, where the second track is loaded.

### Keys

| When | Key | Does |
|---|---|---|
| During the demo | `s`, `S`, `Backspace` | Skip to the next soundtrack: the rest of the current block is passed over |
| During the demo | `q`, `Esc` | Quit |
| In the closing text | Any key | Stops the pages turning by themselves; from then on you turn them |
| In the closing text | `b`, `k`, `↑`, `Backspace` (letters in either case) | Back half a screen |
| In the closing text | `f`, `j`, `Space`, `↓`, `←` (letters in either case) | Forward half a screen |
| In the closing text | `1`, `2`, `3` | Switch to the first, second or third soundtrack |
| In the closing text | `q`, `Q`, `Esc` | Fade out and leave |

If you leave it alone, the closing text turns its own pages and fades out when the scroll is done
(see [The closing text turns a page at a time](#the-closing-text-turns-a-page-at-a-time)). The
program then exits.

You can resize or maximise the terminal window while the demo runs. The picture takes the new size
at the next scene change; the scene already running keeps the size it started with. A resize is not
a key press, so it neither skips nor quits.

Underneath, the demo calls `aa_resize()` as each scene starts. The KDOS build of AAlib's curses
driver reads the terminal's size there with `TIOCGWINSZ`, resizes curses in place and repaints the
whole screen. That behaviour comes from the `aalib` port's `curses-resize.patch`.

## Synopsis

This section is the full list of what you can put on the command line, and what the program reports
when it stops.

```
kdos-bb [aalib-options] [-loop] [-nosound] [-mixer] [N]
```

| Option | Does |
|---|---|
| `-loop` | Play in an endless loop from the chosen stage, never reaching the closing text (see below) |
| `-nosound` | Run silent. With no player to follow, the closing text turns its pages over a fixed 150 seconds instead of following the music |
| `-mixer` | Before starting, show libmikmod's mixing switches and sample rate and wait for Continue (see below) |
| `N` | A single digit from `1` to `3`, the stage to start at. `1` starts at the beginning; `2` or `3` starts at that stage. Any other digit is unrecognised, and prints the usage summary with exit status 1 |
| `-driver`, `-kbddriver`, `-mousedriver` | Select an AAlib output, keyboard or mouse driver |
| `-width`, `-height`, `-minwidth`, `-minheight`, `-maxwidth`, `-maxheight`, `-recwidth`, `-recheight` | Geometry hints for AAlib |
| `-dim`, `-bold`, `-reverse`, `-normal`, `-boldfont`, `-no<attr>` | Which character attributes the renderer may use |
| `-extended`, `-eight` | Use all 256 characters; use eight-bit ASCII |
| `-font <font>` | Name the console font where AAlib cannot determine it |
| `-inverse`, `-noinverse`, `-bright <val>`, `-contrast <val>`, `-gamma <val>` | Image controls |
| `-nodither`, `-floyd_steinberg`, `-error_distribution`, `-random <val>` | Dithering |
| `-dimmul <val>`, `-boldmul <val>` | Brightness factors for dim and bold characters |

AAlib's own options are consumed first. AAlib also reads the same options from the `AAOPTS`
environment variable. Anything left that is not one of the demo's options prints a usage summary
and exits with status 1. There is no `-help` flag as such: `kdos-bb -help` shows the summary by
being unrecognised. `man kdos-bb` lists every option.

**What `-loop` repeats.** The loop turns back before the closing text, so what it repeats depends
on the stage:

- From stage 1 it repeats everything up to and including the credits.
- From stage 2 the first pass is the credits alone. Every later pass plays from the third author
  biography through the credits, with `bb2.s3m` still the loaded track until the credits load it
  again. The skip flag that stage 2 starts with is cleared when the credits load their track and is
  not raised again.
- From stage 3 the loop has nothing to play. It shows nothing, reads no keys, spins a core (keeps
  one processor core fully busy) and never ends, and it has to be stopped from outside, for example
  with `kill`.

**The `-mixer` screen.** It lists seven switches numbered `0` to `6` (16-bit output, stereo, the
software mixer, the high-quality mixer, surround, interpolation, reversed stereo), then `7` for the
sample rate and `8` for Continue. A digit toggles a switch; `7` steps through fourteen rates from
5512 to 48000 Hz. Without `-mixer` the demo mixes at 48000 Hz, the rate every sink on the image
runs at, so no rate converter sits in the mixer thread's path.

**When sound fails.** If the sound system cannot initialise, the demo prints
`Sound initialization failed` on the screen for a second and runs silent. If a module cannot be
loaded it prints `Failed to load module` for a second and that track is silent. Modules are looked
for in `/usr/share/kdos-bb` first and then by bare name in the working directory.

The exit status is the number a program hands back to the shell when it ends:

| Exit status | Meaning |
|---|---|
| 0 | The demo finished, or you quit it |
| 1 | An unrecognised argument; the summary was printed. Also a terminal ncurses cannot describe (see below) |
| 2 | AAlib could not initialise any output driver |
| 3 | AAlib could not initialise the keyboard |

AAlib does not stop at the driver `-driver` names. A name it does not know prints
`Driver <name> unknown`, and a driver that cannot start (`linux` without access to
`/dev/vcsa`) is passed over. Either way AAlib tries its own drivers in turn: `linux`, `curses`,
`stdout` and `stderr`. The last two write to a plain stream and always start, so status 2 is not
reached in practice. The keyboard has two drivers, `linux` and `curses`, and no such fallback.

Whenever the `curses` driver is tried, for the screen or the keyboard, on a terminal ncurses cannot
describe, such as an unknown `TERM` or none at all, ncurses prints
`ncurses: cannot initialize terminal type ($TERM="<value>"); exiting` and ends the program itself
with status 1, before AAlib can try another driver. `TERM=linux` or `TERM=xterm-256color` in front
of the command avoids it.

## Files

These are the files the demo installs.

| Path | What |
|---|---|
| `/usr/bin/kdos-bb` | The program |
| `/usr/share/kdos-bb/bb.s3m`, `bb2.s3m`, `bb3.s3m` | The three soundtrack modules |
| `/usr/share/man/man1/kdos-bb.1` | The manual page |
| `/usr/share/licenses/kdos-bb/COPYING`, `AUTHORS` | The licence and the upstream authors |

The [port](../06-reference/glossary.md#port), meaning the directory that holds the sources and the
build instructions, is `src/art/kdos-bb`, version 1.3.0. It depends on `aalib` (1.4rc5),
`libmikmod` (3.3.14) and `ncurses`. It is built in the `41_system`
[phase](../06-reference/glossary.md#phase), named in that phase's `packages.d/src-art.txt` beside
the other `src/art` ports.

`aalib` is on the [`image-libs` shelf](../06-reference/ports-catalogue.md#image-libs) of the ports
catalogue. Its other consumers are `aview` and `gimp` on `graphics`, `gst-plugins-good` on
`media-frameworks` and `gphoto2` on `mobile`. How `src/art` joins the ports tree for that phase is
in [How KDOS is built](../05-developer/how-kdos-is-built.md#the-userland-40_lang-to-44_apps).

## The fork

This section says what KDOS took from the original demo, what it added and what it left out. The
original project is called upstream here.

The fork takes no merges from upstream. `KDOS-FORK` at the root of the port names the upstream
tarball and its checksum and lists every difference from it, file by file, with its reason. The
reasons for forking rather than writing a new demo are in
[Decisions](../01-philosophy/decisions.md#freezing-a-demo-rather-than-writing-one).

| | |
|---|---|
| Upstream | `bb` 1.3rc1, the AA-project demo |
| Licence | GPL-2.0-or-later, kept, with the authors file beside it, because the demo's own credits scroll is the authors' work |
| Carried | The C sources and headers the binary is built from (43 `.c` files and 15 headers from upstream, counted in the tree; with the two added files below, `src/` holds 44 and 16) and the three tracks under `data/` |
| Added | `KDOS-FORK`, `kpkgbuild`, `build.sh`, `src/aconfig.h`, the manual page, and `src/kdostux.c`, the KDOS mascot as a compressed greyscale image, generated by `genimg.py` (also added) on a development host and never by the build |
| Dropped | The whole autotools apparatus and upstream's distribution notes |

The upstream build system cannot work here. Its configuration script probes the compiler with a
K&R-style `main()` that GCC 14 rejects, so it fails with the misleading "C compiler cannot create
executables". The fork replaces it with two things:

- A static configuration header, `src/aconfig.h`, states the answers for this target (Linux,
  [musl](../06-reference/glossary.md#musl), x86-64).
- `build.sh` calls the compiler directly on the source list.

The demo's C relies on implicit declarations and untyped parameters throughout, which GCC 14 treats
as errors. `build.sh` passes six `-Wno-` flags rather than rewriting the code.

The demo itself is the AA-project's: the credits scroll, the greetings and the author biographies are
theirs and are kept as they are. The fork differs from upstream in the following ways:

- It starts without asking. Upstream's music and mixer questions are the `-nosound` and `-mixer`
  flags.
- Frame pacing, synchronized output, the mixer thread, music synchronisation and the closing text
  are the fork's, each described in its own section below.
- It shows the KDOS mascot in two beats. One is the twelfth of the nineteen flash words in the
  opening, which upstream left as an empty strobe. The other is the logo beat of the closing text.
  The mascot is drawn through the demo's own picture path, so it is scaled, dithered and strobed
  like the photographs.
- It rewords screens where the original text would be false on KDOS. Each keeps its original count
  of entries, because the count is the clock: each entry is a fixed slice of the soundtrack. The
  credits array stays at 166 entries; the fork's own credit takes the four slots after the last
  contributor.

## How the code is organised

From here on the chapter is for contributors. This section is the map: which file holds what, and
the words the later sections rely on. The code is under `src/art/kdos-bb/src/`:

| File | What it holds |
|---|---|
| `bb.c` | Argument parsing, the stages, the keys during the demo, the frame loop `timestuff()` with its cap (`BB_FRAME_US`), and `bbflush()`, which writes each frame inside synchronized output |
| `main.c` | The music: loading and playing a module, the mixer thread, `sound_clock()` (where the player is), `sound_sync()` (the servo), `song_progress()` (thousandths through a module) and the `-mixer` screen |
| `timers.c` | The scene clock: `__lookup_timer()` reads it and `tl_slowdown_timer()` holds it back |
| `credits2.c` | The closing text, its scroll and its keys |
| `textform.c` | The text of the closing document |
| `scene*.c`, `credits.c`, `messager.c` | The individual scenes, the credits and the biography screens |
| `kdostux.c` | The mascot image, generated |

Terms used below:

- A **scene** is one part of the demo. `timestuff()` runs it for a fixed time with two callbacks.
  Its **control** moves the animation on at a rate the scene states. Its **draw** puts the current
  picture on the screen.
- A scene in **waitmode** draws only on a turn of the loop where its control ran. A scene enters
  waitmode by stating a negative rate. A scene with no control is put in waitmode at 40 a second
  whatever rate it states. A scene stating a positive rate with a control of its own is not gated by
  its control.
- The **scene clock** is the microsecond count every scene is timed against. `TIME` in `bb.c` is
  its current reading after any correction. It is an `int`, and `__lookup_timer()` builds it as
  `1000000 ×` whole seconds, so it **turns over** after some thirty-five minutes, a length `-loop`
  reaches. The difference of two readings either side of the turnover wraps modulo 2^32 and comes
  out as the true small difference.
- The **servo** is `sound_sync()`. It compares the scene clock with how far the music player has
  got. It then trims the scene clock (slowing it, or speeding it when the player runs ahead) so the
  picture stays with the music.
- A **slew** is a correction paid out as a bounded rate over time rather than applied at once. A
  **deadband** is a band of error small enough to be left uncorrected.
- A **quantum** is one mixer buffer. The player's position moves a whole quantum at a time, so a
  plot of it over time is a staircase; each step is a **riser**.
- A **replica** is a standalone copy of the frame loop and the servo, driven by a simulated player
  and clock, used to measure how they behave under a given fault.

## Three memory rules the fork holds

Read this before you change the demo's C code. Each rule is a constraint on that code. Breaking
any of them is harmless on 32-bit x86 with glibc, the platform the demo was written for. On
x86-64 or with musl it corrupts memory or floods the build with warnings. A build that happens to
run on another system therefore proves nothing here.

- **A buffer is cleared at the element size it was allocated at.** `clear_zbuff()` in `tex.c`
  allocates per `int` and must clear per `int`. Clearing per `long` is the same size on 32-bit x86
  and twice the size on x86-64: the heap corrupts and stage 2 aborts inside the allocator.
- **An overlapping move uses `memmove`.** The scroll in `messager.c` moves a buffer onto itself
  shifted by one row. glibc tolerates `memcpy` there; musl is not required to.
- **A 32-bit-x86 calling-convention attribute is not expanded elsewhere.** `REGISTERS(n)` in
  `config.h` expands to nothing, because `regparm` is x86-32 only and warns on every declaration.

The first two are the kind of fault a sanitizer finds and a reader misses. A sanitizer is a
compiler option that adds run-time checks for memory errors and undefined behaviour. Build the port
under AddressSanitizer and UndefinedBehaviorSanitizer before trusting a change to any buffer here.

## The demo caps its own frame rate

This section explains why the demo limits how often it draws, and why the limit is built the way it
is. Without the limit the animation tears and appears to lag.

A scene states a rate for its control and never for its picture. On the hardware the demo was
written for, one draw took about twenty-five milliseconds and the loop paced itself. On current
hardware, without a cap, the loop draws as fast as the machine allows. Two measurements show the
size of that:

- In a fifty-column window, five to fifteen thousand frames a second.
- In a terminal emulator, seventeen mebibytes a second of escape sequences, for a display that
  shows sixty frames, with the demo and the terminal each spending a core on it. An escape sequence
  is a short run of bytes that tells a terminal to do something, such as move the cursor, instead
  of printing text.

Past that point the pseudo-terminal never empties. Every write comes apart mid-frame, and the
terminal composes its window from a screen it has only half received. The person watching sees the
top of one frame over the bottom of the one before it: an animation that updates in horizontal
bands and appears to lag.

The animation loop therefore draws at most once every sixteen milliseconds (`BB_FRAME_US`,
16000 µs). The cap is a deadline rather than a delay: it is measured from one frame's start to
the next, not from the end of a draw.

The difference matters. Timed from the end of one draw to the start of the next, the period would
be sixteen milliseconds plus the draw, and the draw grows with the screen: 0.46 ms at 80x25
against 1.35 ms at 240x67. The period would grow with the screen too, past the one limit it has to
stay under. That limit is `1000000 / 60`, the control interval stated by fourteen
`timestuff(-60, ...)` calls (counted in the tree). A scene in waitmode draws only on a turn its
control fired, so a period longer than the control's refuses every other tick, and the next chance
is a whole interval later. Measured over forty seconds of the same scene in a terminal emulator:

| Terminal grid | End of draw to start of next | Deadline to deadline |
|---|---|---|
| 80x25 | 59.1 fps, 0.2% of frames held ≥25 ms | 60.6 fps, 0.1% |
| 106x33 | 49.1 fps, 23.5% | 60.6 fps, 0.1% |
| 240x67 | 31.0 fps, 93.9% | 60.6 fps, 0.1% |

Timed deadline to deadline, the rate is the same at every size. Timed from the end of the draw, the
share of frames held rises from almost none at 80x25 to nearly all at 240x67.

The judder is bimodal, and its dependence on screen size is the evidence for the cause. At 106x33
there is nothing between 18 ms and 30 ms: every frame is either 16.7 ms or 33.3 ms. It is not a
shortage of time either, since one draw is 1.35 ms against a 16 ms budget and the whole loop uses
under three per cent of one core. The loss comes from the gate, not from the cost of drawing.

Three details of the code follow from this:

- The deadline reading is taken before the draw and kept across it. A reading taken after the draw
  is later by the cost of the draw and would add that cost back to the period.
- The deadline is a `static` in `timestuff()` on a clock that never restarts. It carries across
  consecutive calls, so a scene split into several calls is not handed a free frame at each seam.
- A loop that is not in waitmode sleeps until whichever comes first of the frame deadline and the
  next timer, and never past the end of the scene.

### Why sixteen milliseconds

The number has two limits to respect. The frame grid must stay under the control grid and at or
under every consumer's floor. The consumer is whatever reads the demo's output, here the terminal.

**The control grid.** The 666 µs that sixteen milliseconds leaves below `1000000 / 60` is the
margin. The margin guarantees that the deadline is never *ahead* of the control tick it is checked
against: a grid shorter than the control's falls 666 µs further behind the tick every frame, and is
never re-pegged closer than 666 µs behind. A tick is refused only after a stall, never because of
the jitter of noticing one.

**The consumer's floor.** The consumer states no such constant. A terminal window is shown no more
often than the compositor composes the output, so its floor is whatever the output runs at:
16.667 ms at sixty hertz. The compositor is the program that assembles every window into the
picture on the display. A frame produced faster than the floor is bytes the consumer must read and
parse for a picture nobody sees.

**Why faster is not smoother.** Producing faster than the consumer does not add smoothness. The
surplus is not dropped evenly; it beats against the consumer's rate at the difference, and a beat
is what an eye reads as judder.

- A scene in waitmode draws at its control's rate, which is sixty a second for the fourteen
  `timestuff(-60, ...)` calls and beats against nothing at sixty hertz.
- A scene stating a positive rate with a control of its own draws whenever the deadline has passed,
  so its picture runs at exactly the cap: 62.5 frames a second, which beats at two and a half a
  second against a sixty-hertz output. That beat is the price of the margin above.

A shorter period would mean more surplus and a longer one would halve the rate, so the number
cannot move far in either direction.

**After a stall.** A deadline more than a whole period behind is moved rather than chased. A stall
leaves the grid arbitrarily far behind, and catching up would draw every missed frame back to back:
the pseudo-terminal fills, the frames tear, and the stall is paid for twice. Instead one frame is
drawn late and the grid restarts from the deadline that was met.

**At the clock's turnover.** The frame gate has no test for a negative gap and needs none. Across
the scene clock's turnover (see [the terms](#how-the-code-is-organised)) the gap is the difference
of two readings, which wraps and comes out as the true small difference. Driven across the
turnover, the frame rate stays at 61.8 fps with no gap over 18 ms. The servo cannot produce a
negative gap either, because its trim is capped at a fraction of the time that has actually passed.

**The control is unaffected.** The control keeps its own rate. A control handler is told how many
intervals it covers, so a dropped frame moves nothing in the animation, every scene still ends on
the same microsecond, and the beats stay in step with the music.

Measured across the same window of the same run, at a terminal grid of 192x54:

| | Uncapped | Capped |
|---|---|---|
| Demo writes | 17 MiB/s | 0.09 MiB/s |
| Demo CPU | 100% of a core | 0.7% |
| Frames the display is sent | 62/s | 62/s |
| Cells the display is sent | 33,000/s | 33,000/s |

Every byte the demo writes is a byte the terminal must read and parse. The picture is identical
and the cost of producing it has almost disappeared. The same holds for any program of this kind:
frames produced faster than the display refreshes are not shown, and they tear the frames that
are.

## Every frame is bracketed in synchronized output

This section explains how the demo stops the terminal from showing half of a new frame over half of
the old one. It tells the terminal where each frame begins and ends.

A frame cannot be written atomically, meaning in one indivisible step, and that is why a bracket is
needed. AAlib hands the picture to the curses library's refresh, and refresh issues one write per
screen row: 21 writes and 2.0 KB at 75x19, 69 writes and 17.2 KB at 236x63. A pseudo-terminal holds
12288 bytes. At full screen the frame is larger than the pipe it crosses, so it cannot cross in one
piece however the program is written. A consumer composing on its own clock therefore reads a
screen that is half this frame and half the last one. Modelled against a consumer composing at
sixty hertz, 7.5% of composes show a torn frame and between eighteen and twenty-four per cent of
frames are never shown whole.

The demo therefore marks where each frame begins and ends. `bbflush()` writes every frame between
`ESC [ ? 2026 h` and `ESC [ ? 2026 l`, the set and reset of **synchronized output** (DEC private
mode 2026). Between the two, a terminal that supports the mode keeps showing the screen it already
had and composes nothing it receives. The rows may arrive in as many writes as they need and the
picture changes once, whole.

The mode is a contract with two ends, and one end alone changes nothing. The producer brackets its
frames and the consumer honours the mode. Any terminal that implements DEC private mode 2026 is a
consumer. Konsole, the desktop's terminal, does in its emulation:

- While the mode is set it holds back every screen update it would otherwise show.
- It shows the screen at once when the mode is reset.
- It shows the screen anyway one second after the mode was set when nothing resets it, so a
  producer that sets the hold and then dies cannot freeze the window.

The arrangement degrades safely in both directions:

- A producer that never sets the mode is shown as its bytes arrive.
- A hold that outlives the watchdog is composed anyway.
- A terminal that does not know the mode ignores it, as it ignores any private mode it does not
  recognise.

The escape sequences go out on the same stream as the frame, which is why they are written to
standard output and why the stream is flushed at both ends. AAlib's curses driver is initialised on
standard output, so refresh writes to that very stream. An escape sent down any other descriptor
arrives in an order nothing defines, and a hold that lands *after* the rows it was meant to cover is
worse than none. When standard output is not a terminal, no bracket is written at all.

Measured on a captured pseudo-terminal at 236x63 (frames larger than the 12288-byte pipe) over
twelve seconds: 741 frames, 100.00% of the bytes inside a bracket, no nesting errors, largest
bracketed frame 20178 bytes. Every frame goes through `bbflush()`; nothing calls AAlib's
`aa_flush()` directly.

## The animation is tuned to the music

The picture and the music run on two different clocks. This section explains why they agree to
begin with, what pulls them apart, and how the demo brings them back together.

The scenes run to an absolute deadline. `timestuff()` computes each scene's end as
`start + duration` and chains the starts from one peg at the top of each track, so a beat that runs
late is *skipped* and never stretched. The mixer, meanwhile, runs on the sound card's clock. The two
agree because the demo was composed that way, and measured at a 50x19 terminal they agree to the
frame:

| Block | Animation | Its track |
|---|---|---|
| The scenes and biographies (stage 1) | 287.74 s | `bb.s3m` 287.70 s |
| The credits and the beat after them | 111.50 s | `bb2.s3m` 111.50 s |
| The closing text | paced by the player | `bb3.s3m` 278.60 s |

The first block is loaded at the top of stage 1 and started 24 s of scene clock later, when the
opening scene calls `play()`, so the credits begin 311.74 s into a run.

The schedule does not depend on the terminal's size. Every sweep that crosses the screen divides a
fixed time budget by however many steps that width needs, so the same beats land on the same
millisecond at 50 columns and at 106.

A skipped beat is paid for in frames, and the music cannot pay that way. The module advances one
tick per tick inside the mixer, every sample it renders is written, and nothing in the demo seeks
the player forward. So any moment the card spends not playing is a moment the picture took and the
music did not. Such a moment is:

- silence after a late wake;
- a stream re-prepared from empty after an underrun, which is the card running out of sound to
  play;
- a card whose own rate differs slightly from the one the module was rendered at.

Left alone, that gap only grows, and a listener hears the demo running away from its track.

### The servo

The servo is the part that closes that gap. It makes the scene clock follow the player.
`sound_sync()` runs on every turn of the render loop. It looks at the error between the two every
200 ms (`BB_SYNC_US`) and feeds the correction into `tl_slowdown_timer()`, which is subtracted from
every later reading of the scene clock.

#### The correction is a rate

The correction is a rate and never a lump, because the frame loop is paced off the same clock. A
correction handed over in one piece lands inside one frame interval, and that frame is as long as
the piece: ten milliseconds against a sixteen-millisecond budget is a frame taking twenty-seven.

So the error is looked at every 200 ms and paid out continuously. Every call takes the slice of it
that the time since the previous call is worth, clamped to 5% of that same time (`BB_SYNC_PPM`,
50000 parts per million). The clamp does two jobs:

- It makes the correction a slew rather than a jump. A jump on this clock would skip or repeat a
  scene outright.
- It keeps the scene clock monotonic, meaning it never runs backwards, which the frame gate depends
  on.

#### The player's position is smoothed first

The player's position is a staircase, not a clock. A servo fed the raw reading spends its effort on
the quantisation rather than on the real disagreement. libmikmod's `sngtime` moves one whole mixer
buffer at a time: measured at the shipped quantum, a 90.0 ms riser every 97.7 ms, with 88.3% of
the mixer's ten-millisecond ticks advancing it by nothing at all. Fed that raw, a replica applied
5.37 corrections a second of 7.74 ms each against two clocks whose true disagreement was 0.12%.

The servo handles this in two steps:

- The reading is carried forward from the last step actually seen, by at most one riser. Past that
  the player has not paused between buffers, it has stopped, and an estimate that kept climbing
  would hide the very stall the servo exists to pay for. The riser is taken from the player as
  observed rather than stated as a constant, because it depends on the card.
- What is left is smoothed with an exponential average (`BB_SYNC_ALPHA`, 10% of the error per look,
  about two seconds of memory) before any of it is paid.

#### No deadband, a floor on the slew, and a kept phase

There is no deadband, and one would not be free. Forgiving small errors means forgiving the drift,
which is exactly what the servo exists to remove. The average already does the smoothing without
giving anything up. A 2 ms deadband on top of it reduces drift by nothing and costs steadiness in
the picture, measured as the frame interval's peak-to-peak spread (the longest interval minus the
shortest).

The slew limit has a measured floor. It must exceed the rate at which the two clocks *steadily*
disagree, or the servo saturates and the gap resumes growing at whatever is left over. What the
player renders and what the card plays are not the same second: measured on the emulated card the
demo is tested against, the module's own timeline runs 1.2% fast against the audio that comes out
of it. Above that floor the number is free, because a scene that runs a twentieth fast while it
catches up has no pitch to give it away.

The phase each track started with is kept rather than corrected to zero. What is *heard* lags what
is *rendered* by whatever the audio buffers below the player hold, and the demo cannot see that
number. Correcting to zero would put the picture ahead of the sound by exactly that buffer. Only the
growth of the error is taken out.

#### The reference point `base`

The servo removes accumulated phase and not only rate, and that depends on one variable in
`sound_sync()`: `base`, the reference point the error is measured from. The rate is set so that a
standing error would be gone in one 200 ms interval. The clamp pays at most 5% of any stretch of
time, so a larger error is paid over several looks, and `base` is what remembers the unpaid
remainder. Exactly two events reset `base`, because each starts a phase that is new rather
than an error:

- A track that has not started or has restarted. Either there is no music to follow, or the raw
  player reading is lower than the previous one. There is no music to follow when `sound_clock()`
  answers −1, which it does before `play()`, under `-nosound`, when sound failed to initialise and
  with no module loaded. The reading drops when a module falls inactive: the mixer thread (or the
  timer that stands in for it) rewinds it in place, so its reading goes back to the start. The
  correction already made is kept across the reset: it is time the machine lost, and the next track
  runs on the same machine.
- The scene clock's [integer turnover](#how-the-code-is-organised), which `-loop` reaches. The
  phase either side of it is not comparable.

Resetting `base` at any other moment throws away the unpaid error. It does not show as a bad frame;
it shows as the demo finishing seconds away from its music. Two plausible changes would reset it
that way:

- Measuring the servo's own timing on `TIME`. The look interval, the average's time constant and the
  turnover test all use the raw reading: `TIME` plus everything the servo has handed
  `tl_slowdown_timer()`, which is what `__lookup_timer()` answered and which goes backwards only at
  the turnover. `TIME` runs up to 5% slow or fast while the servo trims it, so a rate measured
  against `TIME` under-pays by exactly the rate being corrected. The turnover test is worse on the
  bent clock. Each spurious firing re-pegs `base`, discards the error not yet paid and forgives a
  stall permanently. After that the drift is bounded by nothing, since it is the single largest
  stall that sets it.
- Taking a loaded but unstarted module's position of zero as real. `Player_Load()` leaves `sngtime`
  at zero, and so does the first tick of a track, so `sound_clock()` keeps a flag of its own and
  answers "no music" (−1) until `play()` has started the player. The window is not small: `bb.s3m`
  is loaded at the top of stage 1 and `scene1()` reaches `play()` twenty-four seconds of scene clock
  later. A standing zero across that window reads as a player twenty-four seconds behind, which the
  servo would then slew the whole picture to catch.

#### The measurements

Measured on a replica over 280 s of scene clock losing 85 ms of audio every 3 s, with a draw cost of
1.35 ms:

| `sound_sync()` | fps | Frame interval, standard deviation | Frame interval, peak to peak | Doubled frames | Corrections | Drift |
|---|---|---|---|---|---|---|
| One clamped lump every 200 ms | 56.4 | 1.802 ms | 11.385 ms | 1.81/s | 4.9/s of 9883 µs | +0.100 s |
| Looked at every 200 ms, paid continuously | 60.0 | 0.377 ms | 5.773 ms | 0.00/s | 258.0/s of 162 µs | +0.100 s |
| …the same, but with a 2 ms deadband | 60.0 | 0.402 ms | 18.941 ms | 0.00/s | 258.8/s of 161 µs | +0.101 s |
| …the same, but measured on `TIME` | 62.7 | 0.571 ms | 5.384 ms | 0.00/s | 187.6/s of 159 µs | +11.980 s |

The second row is the one the fork ships. Paying continuously leaves the drift unchanged, doubles no
frames, and makes the frame interval four to five times steadier. The deadband buys nothing and
loses peak-to-peak steadiness; timing on the bent clock loses twelve seconds.

The drift is bounded, not merely small. The same run at 1200 s gives:

- for one lump every 200 ms, +0.030 s at 56.4 fps with a standard deviation of 1.809 ms;
- when paid continuously, +0.030 s at 60.0 fps and 0.379 ms;
- with a 2 ms deadband, +0.030 s with peak-to-peak 10.028 ms against 7.462 ms.

What varies between runs is the phase the track started at, which is one quantum and is kept
deliberately.

The correction is insensitive to what it is fed. Across a quantum sweep from 0 to 170 ms the frame
interval's standard deviation stays between 0.371 ms and 0.405 ms, and a 500 ms stall every 30 s
gives 0.481 ms with the same drift.

#### Which position the servo reads

The position the servo follows is the player's own `sngtime`, in units of 1/1024 s, which advances
a tick at a time at whatever tempo the module asks for. It is read without libmikmod's lock: it is
one aligned word, and taking the lock would put the render thread behind the real-time mixer.

`song_progress()` is the wrong clock for this purpose. Its reading carries a skew that belongs to
the module (see [What the player should read](#what-the-player-should-read)), which over a track is
seconds of phase that are not there.

The animation's own schedule is untouched by any of this. Measured under a pseudo-terminal with the
mixer off, stage 1 reaches the credits at 311.740156 s against 311.740147 s: nine microseconds over
five minutes.

## The closing text turns a page at a time

The closing text is the document that ends the demo. This section explains how it is kept in step
with its track and why it moves in whole pages.

The closing text places the document where the *player* is, not where a clock is.
`song_progress()` answers thousandths through `bb3.s3m`, and the text is placed at the same fraction
of its own length, so it keeps pace with the track at any mixer rate and on any terminal. The scroll
finishes at 940 thousandths (`SCROLL_ENDS_AT`) rather than 1000, so it ends shortly before the
track does. The track loops when the player falls idle, so a reading that goes backwards by more
than 50 thousandths is taken to mean the track has ended, and the scroll goes straight to the end.

It moves a screen at a time and never a line. Each change of position costs a morph, a one-second
cross-fade between the old page and the new one. The document is some fifteen screens against a
track of four and a half minutes, so a line at a time would ask for a new line every three quarters
of a second. The next step would begin before the last had landed, the page would be permanently in
motion, and nothing on it could be read.

A screen at a time is one morph and then a still page. Measured at 106x33 (24 visible rows of a
375-line document), that is 15 turns over 16 slots of the track, 16.4 seconds a slot of which one
second is the morph. Silent, the scroll runs over a fixed 150 seconds (`SCROLL_NOSOUND`) with the
same 15 turns, and a capture shows the screen unchanged for 122 of 159 seconds.

The turns are spread over one slot more than they need, so the last page arrives a slot early and
stays on screen before the scroll is done. It is the page with the most to say and the only one
nothing follows. When the scroll is done the closing text fades out and the program exits.

A shorter screen means more turns of less text each, so the time on each page shrinks exactly as
fast as the amount to read does, and no minimum has to be stated.

Any key turns the automatic scroll off for the rest of the scene. A scroll that pulled the page back
under a reader who had just paged up would be worse than none. Once a person is driving, they keep
control, and only `q`, `Q` or `Esc` then ends the scene.

## The mixer runs on its own thread

This section explains why the code that feeds the sound card runs separately from the code that
draws. When the two share one loop, the music stutters whenever the terminal is slow to take a
frame.

The module player's update call, `MikMod_Update()`, is a **pull** interface: it has to be called
often enough to keep the sound card's ring buffer full. The ring buffer is the card's queue of
sound waiting to be played. Upstream's `bb` calls the update from a ten-millisecond timer in the
same timer group the frame loop pumps. That puts it behind a caller that has just flushed a whole
frame to the terminal and is blocked while the terminal drains it.

On a bare console that coupling is invisible. In a terminal window on the desktop the terminal is
shaping a screenful of text and handing the compositor a new picture every frame. The chain of
consequences is then: the pseudo-terminal backs up, the flush sits in a write, no timer runs, the
ring empties, and the music stutters. Minimising the same window makes the sound perfect, which
shows that the fault is neither in the mixer nor in the buffer size.

The mixer therefore gets a thread with its own clock, which the render loop cannot reach. A thread
is a second line of execution inside the same program.

- The thread wakes on an absolute ten-millisecond deadline (`SOUND_TICK_NS`), so the time an update
  takes is inside the period rather than added to it.
- A deadline already missed is moved forward rather than chased.
- The sleep at the end of each turn is unconditional. At real-time priority, a path that skipped it
  would be a thread spinning, which on one core stops the machine answering.

### Real-time scheduling, and what happens without it

The thread asks for real-time scheduling, `SCHED_FIFO` at priority 10 (`SOUND_RT_PRIO`). Real-time
scheduling tells the kernel to run a thread the moment it is ready, ahead of every ordinary one. At
the ordinary policy the thread runs only when the scheduler considers it due, and the other
runnable thread in the process is a render thread writing escape sequences as fast as it may.

Every wake-up lost past what the ring holds is an underrun. libmikmod sets no software parameters,
so the stream stops on one and the driver's recovery re-prepares it from empty: a short pause in
the music, repeated.

Priority 10 is below every priority an audio server or a threaded interrupt handler takes, because
whatever drains the ring must be able to preempt the thread filling it. It is above every ordinary
thread.

Whether the request is granted depends on how you logged in. KDOS grants the limit at login through
PAM's `pam_limits`. PAM is the set of modules a login passes through, and `pam_limits` is the one
that sets per-user resource limits.

- PipeWire's `/etc/security/limits.d/25-pw-rlimits.conf` gives the `audio` group, which every human
  account is in, a real-time priority limit of 95.
- KDOS's `30-kdos.conf` gives every other login 1, which is below the thread's request; see
  [the session](../03-architecture/session.md#starting-a-session).
- An ssh login passes through no PAM stack and gets neither.

The request is never a requirement:

| What the system allows | What the demo does |
|---|---|
| Real-time scheduling | The mixer thread runs at `SCHED_FIFO` 10 |
| No real-time scheduling | The mixer thread sets the render thread's nice value to 5 (`SOUND_RENDER_NICE`) instead, which needs no privilege |
| Neither | The mixer thread runs at the ordinary policy |
| No thread at all | The mixer is fed from a ten-millisecond timer on the render loop |

The last row covers a libmikmod built without thread support, where `MikMod_InitThreads()` answers
0, and a thread that could not be created. `KDOS_BB_DEBUG` reports which of these happened; see
[Debugging](#debugging).

The `libmikmod` port carries two patches to its ALSA driver that this arrangement relies on:

- `alsa-nonblocking-update.patch` keeps the stream non-blocking for playback and makes each update
  hand over as many periods as the card accepts (at most eight) and then return, so an update never
  sleeps inside the audio write.
- `alsa-null-close.patch` stops the driver closing a null handle when the `default` device cannot
  be opened, so a machine without a usable device gets silence rather than an abort.

### The locking rule that goes with it

A lock, or mutex, lets only one thread at a time into a piece of code. The fork never wraps a
libmikmod call in libmikmod's own lock. That defensive pattern (lock, call, unlock) deadlocks the
process against itself: the library's mutexes are not recursive, and `MikMod_Update()`,
`Player_Active()` and `Player_SetPosition()` each take the same lock themselves. The process stops
dead, with the demo frozen mid-frame.

That internal locking is what `MikMod_InitThreads()` promises. The exported `MikMod_Lock()` is for
protecting the caller's own access to the library's exported variables such as `md_mode` and
`md_mixfreq`, which is a different thing.

For the same reason `sound_clock()` checks a flag of its own rather than calling `Player_Active()`
on every turn of the render loop. Each `Player_*` call takes the mutex the real-time thread holds
during an update, and the mutex has no priority inheritance.

What the library does not protect is the fork's own module pointer. Stopping a track therefore
joins the mixer thread before freeing the module, and the program joins it again before shutting
the library down. To join a thread is to wait until it has finished.

### The ring buffer stays at upstream's size

libmikmod's ALSA driver asks for a 250 ms buffer in 50 ms periods, fixed in its code, and the fork
leaves that alone. The buffer is the margin, not the defect. A shorter ring lowers the delay
between a sample being mixed and being heard, and pays for it with less slack when something
starves the feeder. The feeder is what goes wrong, and the mixer thread is what fixes it. Shrinking
the ring as well would lower a latency that is already inaudible and would add underruns, which
are audible as crackles.

There is no runtime setting for it: the driver's command-line hook is an empty function, and the
demo passes an empty parameter string.

## Rules for other AAlib and libmikmod programs

If you write or package another program on the same two libraries, these rules apply to it as well.
`kdos why kdos-bb` shows the first two on an installed system; see
[the kdos command](kdos-command.md#kdos-why-and-kdos-explain).

- **Name the curses driver, not only the console one.** AAlib's `aa_autoinit()` tries any
  recommended driver first (from `-driver` or `AAOPTS`), then sweeps its compiled-in list in order
  and takes the first that initialises. On KDOS that list is `linux`, `curses`, `stdout`, `stderr`.
  The `linux` driver writes cells into `/dev/vcsa<n>`, which an ordinary user cannot open. The
  last two print a fresh block of text for every frame, which scrolls up the terminal. A program
  that recommends a driver should recommend `curses` as well as `linux`, so that the outcome of a
  failed console driver is not left to the sweep.
- **Register every module loader your music needs.** Public-domain tracker music is spread across
  several formats (`.xm`, `.it`, `.mod` as well as `.s3m`), and a track whose loader is not
  registered fails inside `Player_Load()` and plays silence. This demo registers only the S3M
  loader, because all three of its tracks are S3M. A program that plays music from anywhere else
  should call `MikMod_RegisterAllLoaders()`.
- **Cap the frame rate in the program.** AAlib does no pacing: its flush writes whatever is in the
  text buffer every time it is called, and nothing in it knows what a screen refresh is. A program
  that states no cap writes at whatever rate its own arithmetic happens to run.
- **Call `aa_resize()` where the picture may change size.** Through the curses driver it reads the
  terminal's new size and repaints, and it sends no key event, so a program that quits on any key
  keeps running. Nothing calls it for you: a program that never calls it draws at its starting size
  for its whole run.

## Audio on a bare console

Read this if the demo is silent when you run it outside the desktop, for example on a text console
or over ssh. It covers what the system does at boot to make sound work, and how to point the demo
at the sound card yourself.

### What the boot scripts do

Two behaviours in the boot scripts (see
[rcS and the service scripts](../03-architecture/boot-and-init.md#rcs-and-the-service-scripts))
make sound work at all, and neither is specific to this program:

- Device coldplug replays devices as additions. Coldplug is the step at boot that announces the
  devices already present so that their drivers load. `/etc/init.d/01_udev.sh` runs
  `udevadm trigger` with `--action=add`. The default replays every device as a *change*, and the
  rule that loads a driver from a device alias skips anything that is not an addition. A plain
  trigger therefore loads no module, the audio controller stays unclaimed, and the sound library
  reports an unknown device.
- Sound state falls back to initialising when restoring fails. `/etc/init.d/50_alsa.sh` runs
  `alsactl restore` and, if that fails, `alsactl init`. A live image has no saved state, and a
  failed restore leaves the hardware as the kernel left it, which for Intel HD Audio (HDA) is muted
  at zero. `alsactl init` returns a distinct status when it matched a generic rule rather than a
  card-specific one, which is a success here, so its status is ignored.

### Where `default` points

In a desktop session the sound server is PipeWire, one of your
[user services](../06-reference/glossary.md#user-service), which turnstile starts at your first
login (`/etc/kdos/user-services/20_pipewire.sh`). ALSA routes its `default` device to PipeWire
only because `/etc/alsa/conf.d/99-kdos-pipewire.conf` says so, since the directory PipeWire
installs its own drop-in into is not one alsa-lib reads. See
[the session](../03-architecture/session.md#reaching-the-graph-from-a-plain-alsa-program-on-the-host).

That matters to this demo more than to most programs. libmikmod's ALSA driver opens the literal PCM
name `default` and accepts no options, so it goes wherever that name points. (A PCM is ALSA's name
for a playback or capture device.) A login with no user services (an ssh login, or root on the
serial console) has no PipeWire, and `default` then fails to open.

### Playing straight to the sound card

The same configuration file, `/etc/alsa/conf.d/99-kdos-pipewire.conf`, lets the
`KDOS_ALSA_DEFAULT` environment variable choose the device instead. `kdos_card` is the sound card itself: a pass-through onto `sysdefault`, alsa-lib's own
chain for the card. That chain is:

- format and sample-rate conversion (`plug`);
- software volume (`softvol`);
- software mixing of several streams (`dmix`), so several ALSA programs can play through it at
  once.

[The session](../03-architecture/session.md#reaching-the-graph-from-a-plain-alsa-program-on-the-host)
describes it. To use it, set the variable for this one run by writing it in front of the command:

```sh
KDOS_ALSA_DEFAULT=kdos_card kdos-bb
```

`kdos_card` and PipeWire exclude each other: while one holds the card the other cannot open it.
An undefined name fails with `Unknown PCM <name>` and an absent PipeWire daemon with
`Host is down`.

## Debugging

When the music stutters or drifts away from the picture, the demo can write a trace that says what
its sound and timing code is doing. Setting the `KDOS_BB_DEBUG` variable turns the trace on, and
`2>~/sync.log` sends it to the file `sync.log` in your home directory:

```sh
KDOS_BB_DEBUG=1 kdos-bb 2>~/sync.log
```

The demo's error output is the terminal it is drawing on, so redirect it.

The trace reports:

- which way the mixer is being fed (`mixer thread is SCHED_FIFO`,
  `no real time - render thread niced instead`, `no real time and no nice - mixer is SCHED_OTHER`,
  or a fall back to the timer);
- whether libmikmod has thread support;
- whether each module loaded.

It is silent otherwise. It also exposes the self-deadlock described under
[the locking rule](#the-locking-rule-that-goes-with-it): the log stops at the line before playback
starts.

Every five seconds of raw scene clock it reports the demo's clock against the player's position,
with what the servo has had to take out and how long the mixer thread went unscheduled, in one
line:

```
kdos-bb: sync  demo   80.01s, player  278/1000, held  -829016 us,
```

continued on the same line by `err   1620 us, worst gap 10102 us`.

| Field | Meaning |
|---|---|
| `demo` | Seconds into the current track, on the scene clock |
| `player` | How far through the module the player is, in thousandths, as `song_progress()` reads it |
| `held` | The whole trim the servo has applied to the scene clock since the demo began, signed |
| `err` | The phase the servo has not yet taken out, as a magnitude, at its largest since the previous line |
| `worst gap` | The longest the mixer thread went unscheduled since the previous line |

How to read the three diagnostic fields:

- **`held`** is positive when the scene clock has been slowed, which is audio time this machine has
  lost. It is negative when the clock has been sped up because the player runs ahead of the
  picture, as in the sample line. A smooth climb is a card running at the wrong rate. A staircase
  is a stream that stopped and restarted, and each step is one stutter.
- **`err`** that stays bounded means the correction is keeping up. An `err` that climbs line after
  line means the slew limit is below the rate at which the two clocks disagree.
- **`worst gap`** longer than the ring is silence and a shorter one costs nothing. The two look
  identical from the render loop, so the number is printed rather than a verdict. It is recorded on
  the mixer thread and printed on the render thread, because a real-time thread writing to the
  terminal could block behind it and stall the highest-priority thread in the process.

### What the player should read

Use this table to judge the `player` field of a trace. There is no formula for it.
`song_progress()` assumes 64 rows per pattern, so its reading is skewed by an amount that belongs
to the *module*: `bb.s3m` reads high, `bb3.s3m` reads low and shrinking, `bb2.s3m` reads low and
growing, by up to 63 thousandths. The figures below are what an offline render of each track
reports at the same point, and so what a correctly playing one reports too:

| Demo seconds into the track | 20 | 40 | 60 | 80 | 100 | 140 | 180 | 220 | 260 |
|---|---|---|---|---|---|---|---|---|---|
| `bb.s3m` — stage 1 | 83 | 151 | 218 | 292 | 353 | 495 | 636 | 771 | 906 |
| `bb2.s3m` — the credits | 166 | 333 | 500 | 666 | 834 | — | — | — | — |
| `bb3.s3m` — the closing text | 59 | 132 | 205 | 278 | 350 | 496 | 641 | 787 | 932 |

A player reading above its row is ahead of the animation; one reading below is behind it. Measured
on the shipped image with sound, the closing text reports 60 at 20 s and 278 at 80 s against 59 and
278, in step to the thousandth.

## Building and changing it

This section is for when you have edited the demo's source and want to build and try it.

The port compiles only where AAlib and libmikmod are installed, which means inside the build, not on
a bare development host. After a change under `src/art/kdos-bb`, rebuild the one port and
repackage. This command runs only the `41_system` and `70_image` phases and rebuilds `kdos-bb`:

```sh
make build BUILD_ARGS="--phases 41_system,70_image --rebuild kdos-bb"
```

To try the result:

- **With music, in the test rig.** The [rig](../06-reference/glossary.md#rig) guest needs a sound
  device, which `testing/vnc-shot.py` gives it with `--audio`. Without one `MikMod_Init()` fails
  and the demo runs silent. See [the rig's flags](../05-developer/testing.md#the-flags).
- **On a booted image, without repacking it.** Use
  [the fast loop](../05-developer/testing.md#the-fast-loop) with `KDOS_QUICK_PHASES=41_system`,
  since the port is not in the loop's default phase. What it shows is not evidence about the
  shipped image.

Before you trust a change:

- **To a buffer.** Build the sources once with `-fsanitize=address,undefined` (see
  [the memory rules](#three-memory-rules-the-fork-holds)).
- **To pacing or synchronisation.** Compare the `KDOS_BB_DEBUG` trace with the table above.

## See also

- [Decisions](../01-philosophy/decisions.md#freezing-a-demo-rather-than-writing-one) — why a fork
  rather than a new demo
- [The session](../03-architecture/session.md#audio) — how ALSA's `default` reaches PipeWire, and
  the quantum the servo copes with
- [Boot and init](../03-architecture/boot-and-init.md#rcs-and-the-service-scripts) — the init
  scripts named above
- [Administration](../02-user-guide/administration.md#services) — what `01_udev` and `50_alsa` do
  among the other service scripts
- [The kdos command](kdos-command.md#kdos-why-and-kdos-explain) — `kdos why`, which carries the
  library rules above
- [Testing](../05-developer/testing.md#the-flags) — the rig flag that gives a guest a sound device
- [How KDOS is built](../05-developer/how-kdos-is-built.md#the-userland-40_lang-to-44_apps) — the
  phase that builds this port with the rest of the userland
- [The ports catalogue](../06-reference/ports-catalogue.md#srcart) — the port beside the other
  `src/art` ports

<!-- book-nav -->
---

*Part IV — Programs, chapter 29.* Previous: [28. The kdos command](kdos-command.md) · [Contents](../README.md) · Next: [30. How KDOS is built](../05-developer/how-kdos-is-built.md)
