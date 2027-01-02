## About
scdoc turns a small markup into manual pages. [waypipe](#port-waypipe), [kmod](#port-kmod),
[muon](#port-muon) and others build their pages with it.

## Notes
Pass `PREFIX=/usr` to both `make` calls. The first writes it into `scdoc.pc`, and a meson project runs
the path it finds there.
