## About
[six]{.idx} is a single module of compatibility helpers. It is for code written to run on both
Python 2 and Python 3, two major versions of the language that are not compatible with each other.

Code that still imports six needs it at run time. In KDOS that is
[python3-dateutil](#port-python3-dateutil), [python3-html5lib](#port-python3-html5lib),
[calibre](#port-calibre), [khal](#port-khal) and the other ports that name it in `depends`.
