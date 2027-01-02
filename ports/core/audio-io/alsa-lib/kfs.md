## About

alsa-lib is the user-space half of the [Advanced Linux Sound Architecture]{.idx}. Programs without a
sound-server library of their own play and record through it, and PipeWire drives the sound cards
with it.

## Notes

- The prefix also sets `/usr/share/alsa` and the plug-in directory `/usr/lib/alsa-lib`, where other
  ports install their ALSA plug-ins. Keep it `/usr`.
- `alsa-ucm-conf` and `alsa-topology-conf` are data that the library reads at run time, so they are
  in `depends` although nothing links them.
- The default device is PipeWire, set by a file in `/etc/alsa/conf.d` and not here; see
  [Reaching the graph from a plain ALSA program on the host](../../../../docs/kdos/03-architecture/session.md#reaching-the-graph-from-a-plain-alsa-program-on-the-host).
