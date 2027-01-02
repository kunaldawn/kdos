# Audio

[PipeWire]{.idx} mixes the sound of every program and sends it to the sound card. [WirePlumber]{.idx}
chooses where each stream goes, and `pipewire-pulse` serves programs written for PulseAudio. Under them
is [ALSA]{.idx}, the kernel's sound layer. A headset paired on [Bluetooth](bluetooth.md) is one more
output.

## Installation

| Part | Ports |
|:--|:--|
| The sound server | [pipewire](#port-pipewire), with `pipewire-pulse`, its ALSA plugin and its own `libjack.so.0` |
| The session manager | [wireplumber](#port-wireplumber), with `wpctl` |
| ALSA | [alsa-lib](#port-alsa-lib), [alsa-ucm-conf](#port-alsa-ucm-conf), [alsa-utils](#port-alsa-utils) (`alsactl`, [`alsamixer`]{.idx}, `aplay`, `speaker-test`) |
| Firmware for Intel's [audio]{.idx} DSP | [sof-firmware](#port-sof-firmware) |
| The volume applet, the **Sound** page and the volume keys | [plasma-pa](#port-plasma-pa) |

Every image carries them. PipeWire, WirePlumber and `pipewire-pulse` are
[user services](session-and-environment.md#the-per-user-services): they start at your first login, on
the desktop or at a console, and stop at your last logout.

One system service concerns sound. `50_alsa` restores the card's mixer levels at boot and saves them at
shutdown. The installer offers it, on by default.

Programs written for PulseAudio or [JACK]{.idx} work as they are.

## Configuration

### /etc/alsa/conf.d/99-kdos-pipewire.conf

This file decides where a program that speaks only ALSA plays. It has two devices:

| Name | Plays to |
|:--|:--|
| `kdos_pipewire` | PipeWire. This is `default` |
| `kdos_card` | The sound card itself. Only one of PipeWire and this can hold the card |

The variable `KDOS_ALSA_DEFAULT` makes the other one the default for one command. Put definitions of
your own in another file in [`/etc/alsa/conf.d`]{.idx}, and read
[the rules for that file](../../kdos/03-architecture/session.md#reaching-the-graph-from-a-plain-alsa-program-on-the-host)
first: a redefinition without its `!`, or a `kdos_card` of type `plug`, breaks every ALSA program.

### PipeWire's own configuration

Upstream's files are in `/usr/share/pipewire` and `/usr/share/wireplumber`, and an upgrade replaces
them. Put a change in a `.conf.d` directory instead: under [`/etc/pipewire/`]{.idx term="/etc/pipewire"}
for the machine, or `~/.config/pipewire/` and `~/.config/wireplumber/` for yourself.

KDOS adds one such file, `/etc/pipewire/pipewire.conf.d/99-kdos-vm.conf`. Under a hypervisor, and
nowhere else, it enlarges the [quantum](../../kdos/06-reference/glossary.md#quantum), the block of sound
PipeWire handles at a time:

<!-- kfs:include fs/etc/pipewire/pipewire.conf.d/99-kdos-vm.conf lines=38-48 pin=3d3c189a4c9e -->

### The mixer levels

`50_alsa` keeps the levels in `/var/lib/alsa/asound.state`:

<!-- kfs:include fs/etc/init.d/50_alsa.sh -->

### Real-time priority

PipeWire's audio threads run ahead of ordinary programs, so that a busy machine does not click. Members
of the `audio` group may use real-time priority 95, nice -19 and 4 MiB of locked memory, from
`/etc/security/limits.d/25-pw-rlimits.conf`. Check that it took effect:

```bash
ps -L -o pid,cls,rtprio,comm -p "$(pgrep -x pipewire)"
```

The `data-loop.0` thread shows class `FF` with priority 88. `TS` means that it was not promoted.

## Usage

### Choosing the output and its volume

Click the volume applet in the system tray. It lists every output, input and playing application, with a
slider for each. System Settings → **Sound** sets a device's profile (stereo, surround, HDMI) and
balance.

From a terminal:

```bash
wpctl status                                  # devices, outputs (sinks) and streams
wpctl set-default <id>                        # the number wpctl status prints
wpctl set-volume @DEFAULT_AUDIO_SINK@ 5%+
wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle
```

### Testing the output

```bash
speaker-test -c 2 -t wav -l 1
```

A voice names each channel once. `pw-play <file>` plays a file.

### Playing from an ssh login or a root shell

Root, anything `init` starts, and an ssh login of a user who is not logged in otherwise have no
PipeWire. Play straight to the card:

```bash
KDOS_ALSA_DEFAULT=kdos_card aplay sound.wav
```

`audio open error: Resource busy` means that somebody's PipeWire holds the card.

### Keeping mixer levels

Set the levels in `alsamixer`, where `F6` chooses the card. They are saved at shutdown, or at once with:

```bash
sudo alsactl store
```

### Restarting the sound server

```bash
service --user restart pipewire
```

WirePlumber and `pipewire-pulse` restart with it.

## Tips

- `aplay -L` lists the names ALSA knows. Run it after every edit of an ALSA file. `aplay -l` lists the
  cards.
- `pw-top` shows every stream with its quantum, and in `ERR` the gaps it has had.
- `defaults.pcm.card` and `defaults.ctl.card` in `~/.asoundrc` choose the card that `kdos_card` and
  `alsamixer` use. They do not move the desktop's sound.
- `kdos restarts` lists the programs still running old code after an upgrade of pipewire or alsa-lib.

## Troubleshooting

**Nothing plays on the desktop.**

1. Check that PipeWire runs and has an output:

   ```bash
   service --user status pipewire
   wpctl status
   ```

   The logs are `$XDG_RUNTIME_DIR/ksvc/kdos-svc.pipewire.log` and `kdos-svc.wireplumber.log`.

2. If there is no output, another program may hold the card. `cat /proc/asound/card0/pcm0p/sub0/status`
   gives its `owner_pid`. Close that program.
3. If the output is there and silent, check its volume and mute, then the card's levels in `alsamixer`.

**`Host is down`.** This login has no PipeWire. Use `KDOS_ALSA_DEFAULT=kdos_card` as above.

**`Unknown PCM`.** `KDOS_ALSA_DEFAULT` names a device that does not exist. `aplay -L` lists the names.

**`default is not a compound`.** An edit wrote `pcm.default` where it must be `pcm.!default`.

**A console program plays and nothing is heard.** The card is muted, as it can be before any level is
saved. Unmute it in `alsamixer`, then run `sudo alsactl store`.

**Sound stutters in a virtual machine.** Check the quantum with `pw-metadata -n settings`, and
[raise it](../../kdos/03-architecture/session.md#the-quantum-and-why-a-virtual-machine-gets-a-bigger-one).

**An Intel laptop has no sound card.** `kdos doctor` checks the SOF firmware, and
`sudo dmesg | grep -i sof` shows what the driver asked for. See
[Microcode and firmware](microcode-and-firmware.md).

**A boxed application has no sound, or takes the card.** See
[Reaching the graph from inside a box](../../kdos/03-architecture/session.md#reaching-the-graph-from-inside-a-box).

## Known gaps

- [Features whose library has no port](../../kdos/06-reference/known-gaps.md#features-whose-library-has-no-port):
  FireWire audio interfaces, and PipeWire's ROC streaming, LC3plus and LDAC decoding

## See also

- [Audio](../../kdos/03-architecture/session.md#audio): how the session runs PipeWire
- [Session, screen and media](../../kdos/02-user-guide/desktop.md#session-screen-and-media): the volume
  keys
- [udev and device groups](udev-and-device-groups.md), [Users and groups](users-and-groups.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 430.* Previous: [429. Printing and scanning](printing-and-scanning.md) · [Contents](../README.md) · Next: [431. Displays and scaling](displays-and-scaling.md)
