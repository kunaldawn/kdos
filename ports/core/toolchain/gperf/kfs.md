## About
GNU gperf generates a perfect hash function from a set of keywords. A perfect hash function maps
each keyword to a table slot of its own, so no two keywords collide. You give gperf the list, and
it writes C or C++ code for a table and a lookup function that recognises any word of the set with
a single probe. Programs use it for the fixed vocabularies they parse, such as configuration keys,
element names or command words.

It is a build-time tool in KDOS. [fontconfig](#port-fontconfig), [eudev](#port-eudev),
[libcap](#port-libcap), [libseccomp](#port-libseccomp), [appstream](#port-appstream),
[webkitgtk](#port-webkitgtk), [qt6-qtwebengine](#port-qt6-qtwebengine) and other ports run it
while they build.

Chromium's build looks for a prebuilt copy of gperf of its own under `third_party/`. The
[chromium](#port-chromium) port links `/usr/bin/gperf` into that place, so Chromium's build runs
this one.

The port is upstream's default build, with nothing switched on or off.
