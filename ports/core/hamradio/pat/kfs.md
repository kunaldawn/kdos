## About
Pat is an email client for Winlink, which carries email over amateur radio. It sends through
[ardopcf](#port-ardopcf), packet radio or VARA, or over the internet, and you use it in a browser.

## Notes
- **Keep `--addr localhost:8083` in the entry.** Ports 8080 to 8082 belong to KDOS services, and on
  Pat's default, 8080, it exits at once beside them.
- **There is no `libax25` tag.** The kernel has no AX.25. Packet radio goes through a sound modem such as
  [direwolf](#port-direwolf).
- **The web interface is upstream's built JavaScript**, one of the
  [exempt classes](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source).
