## About
gtk-doc builds the API reference of C libraries. Ports need it even with documentation off: an autotools
project such as [gmime](#port-gmime) runs its `gtkdocize` before `autoreconf`.

## Flags
- `-Dyelp_manual=false` — the manual needs yelp-tools, which is not a port.

## Notes
Keep [python3-pygments](#port-python3-pygments) and [python3-lxml](#port-python3-lxml) in `depends`. The
tools import them at every run, and nothing else installs lxml.
