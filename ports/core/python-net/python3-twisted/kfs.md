## About

Twisted is an event-driven networking engine for Python: a library for writing network programs
that react to events as they arrive. At its centre is a reactor over the system's event
interfaces. A reactor is a loop that waits for events, such as incoming data, and calls the code
that handles each one. Twisted provides TCP, UDP, TLS and Unix-socket transports, and protocol
implementations for HTTP, DNS, SSH, IRC, SMTP, IMAP and others. It installs the `twistd`,
`twist` and `trial` commands.

In KDOS, [kajongg](#port-kajongg) runs its game server and client over Twisted's Perspective
Broker.

The modules Twisted imports when it runs are ports of their own in `depends`, the recipe's list
of ports that must be installed before this one builds:
[python3-attrs](#port-python3-attrs),
[python3-automat](#port-python3-automat), [python3-constantly](#port-python3-constantly),
[python3-hyperlink](#port-python3-hyperlink), [python3-incremental](#port-python3-incremental),
[python3-typing-extensions](#port-python3-typing-extensions) and
[python3-zope-interface](#port-python3-zope-interface).

## Notes

Three tools take part in the build:

- Twisted builds with [python3-hatchling](#port-python3-hatchling).
- It takes its version from [python3-incremental](#port-python3-incremental)'s hatchling plugin.
- It assembles its long description with hatch-fancy-pypi-readme.

That last plugin is not a port, and it is the one entry of the recipe's `pypackages`, the key
that names what goes into the port's vendor bundle, an archive of Python sources beside the
recipe. `build.sh` installs the plugin from the bundle into `$SRC_ROOT/backends` and puts that
directory on `PYTHONPATH`, where Python searches for modules, for the build. The plugin is used,
and nothing of it lands in the build root or the package; see
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).

The other sdists (source archives) in the bundle are the plugin's own build requirements. This
build does not use them, because both installs run with `--no-build-isolation`.

The optional extras are not in `depends`:

- TLS (`pyopenssl`, `service_identity`)
- Conch's SSH (`cryptography`, `bcrypt`)
- HTTP/2 (`h2`, `priority`)
- serial ports (`pyserial`)

Twisted imports each only when a program uses the feature, and raises `ImportError` then.

The test packages (`twisted/test` and each subpackage's `test`) stay in the package. Other
Twisted modules import them, so removing them breaks those modules.
