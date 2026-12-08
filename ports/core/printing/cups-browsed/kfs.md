## About
cups-browsed is a daemon, a program that runs in the background. It watches the network for
printers announced over DNS-SD (DNS Service Discovery) by [avahi](#port-avahi) and turns each
one it finds into a local [CUPS](#port-cups) queue, a printer you can send jobs to. The queue is
driverless: it needs no driver written for that model, and is set up through
[libcupsfilters](#port-libcupsfilters) and [libppd](#port-libppd). A network printer is then
there to print to with nothing added by hand.

`/etc/init.d/81_cups-browsed.sh` runs it under supervision after `80_cups.sh`. The program never
forks, that is, it never moves itself into the background, so it needs no foreground flag.

## Flags
- `-Wl,-z,stack-size=8388608`, added to `LDFLAGS` — asks the linker to record an 8 MiB stack in
  the program's `PT_GNU_STACK` header. The stack is the memory a thread uses for its function
  calls, and 8 MiB is the size a thread gets by default on glibc, the C library upstream develops
  on. KDOS uses the musl C library, which gives each new thread 128 KiB unless that header asks
  for more. cups-browsed starts the threads that resolve a printer and create its queue
  (`resolve_callback`, `create_queue`) with default attributes, so they get that size. The
  queue-creation thread overruns 128 KiB inside libcupsfilters. As soon as an IPP printer is
  announced the daemon dies with SIGSEGV, the signal for an invalid memory access, at a fault
  address equal to its stack pointer. The supervisor restarts it and it dies again every few
  seconds, so no queue is ever added. `readelf -lW /usr/sbin/cups-browsed` shows the size as the
  `GNU_STACK` entry's `0x800000`.
- `--enable-avahi` — browses for printers through Avahi's client library.
- `--with-rcdir=no` — installs no System V init script, because the init script is KDOS's own.
- `--with-cups-rundir=/run/cups` and `--with-cups-domainsocket=/run/cups/cups.sock` — name the
  socket that `cupsd`, the scheduler of the [cups](#port-cups) port, listens on, so
  cups-browsed reaches it there.

## Notes
cups-browsed adds queues to `cupsd` and does nothing without it, so it runs only while `cupsd`
does. `80_cups.sh` starts it once `cupsd` is supervised, unless
`/etc/service.disabled/cups-browsed` exists, and stops it before `cupsd`, so `sudo service start
cups` brings both up. Started on its own while `cupsd` is not supervised, its init script prints
`[SKIP] cups-browsed: CUPS is off` and starts nothing.
