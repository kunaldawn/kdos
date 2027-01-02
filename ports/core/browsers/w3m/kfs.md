## About

w3m is a text-mode web browser and pager. KDOS also uses `w3m -dump` to turn an HTML mail into text.

## Flags

- `--with-browser=xdg-open` — A bare name, so `PATH` finds the resolver in `/usr/local/bin` first.

## Notes

- Keep `-v` in the desktop entry's `Exec`. Without it w3m prints its usage and exits when started
  with no address.
- Set no `inline_img_protocol` in a shipped configuration: each start then asks the terminal for its
  cell size, and waits two seconds when it does not answer.
