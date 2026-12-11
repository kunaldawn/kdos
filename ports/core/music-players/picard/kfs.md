## About
[MusicBrainz Picard]{.idx} tags and renames music files from the MusicBrainz database, a public
catalogue of released music. A tag is the title, artist and similar details stored inside a music
file. Picard first identifies which release your files belong to, in one of three ways:

- from the metadata already in the files;
- from an AcoustID fingerprint, a short code computed from the sound itself with
  [chromaprint](#port-chromaprint)'s `fpcalc`;
- from an audio CD's disc ID, read through [libdiscid](#port-libdiscid).

It then writes the tags and moves the files into a naming scheme. Everything except tag editing
and renaming needs the MusicBrainz server. It is a PyQt6 program, which means it is written in
Python and draws its window with Qt 6.

## Flags
- `PICARD_DISABLE_AUTOUPDATE=1` — an environment variable that the build step of Picard's
  `setup.py` reads. With it set, the step writes `autoupdate=False` into the `picard` launcher it
  generates from `scripts/picard.in`. Picard then never checks for a new release, and its
  update-check setting is hidden. KDOS passes it because the program is updated as a package.
- `--no-index` — used with `--find-links=vendor`. Together they make pip, Python's package
  installer, install only from the unpacked vendor bundle, so it never reaches the network.
- `--no-deps` — pip installs exactly the names on the line, `mutagen discid pyjwt` and Picard
  itself, and resolves nothing more. Every other runtime module is a port in `depends`, the
  recipe's list of the ports this one is built against.
- `--no-build-isolation` — build each source distribution with the build backend already
  installed from [python3-setuptools](#port-python3-setuptools) and
  [python3-wheel](#port-python3-wheel), instead of downloading one into a fresh environment. A
  build backend is the tool that turns Python source into an installable package.
- `--ignore-installed` — write the named packages into `$PKG`, the directory the package is
  assembled in, without looking for them in the build root. Without it pip finds the copy a
  previous build of this port left installed and uninstalls it from the build root before writing
  the new one; see
  [The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).

## Notes
Picard needs Python modules that are not ports, so the port carries them in a vendor bundle, an
archive of sources fetched ahead of the build. The bundle, `picard-vendor-<version>.tar.xz`, holds
source distributions only:

- the recipe's `pypackages = mutagen discid pyjwt`, which `ports/fetch` downloads without
  resolving their dependencies;
- setuptools, the build backend;
- Markdown, which `build.sh` does not install.

See
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).

mutagen, discid and PyJWT are the part of Picard's runtime that no other port imports:

- mutagen reads and writes the tags.
- discid is the ctypes binding to libdiscid behind "Lookup CD". A ctypes binding lets Python call
  a C library directly.
- PyJWT signs the tokens of the "add release" path, which hands a cluster of files to the
  MusicBrainz release editor in the browser.

PyQt6, PyYAML, charset-normalizer, tomlkit and Markdown come from their `python3-*` ports.
`pyrequirements = no` stops the fetch reading upstream's pinned `requirements.txt`. That file
names those ports' modules, pygit2 and the Windows and macOS packages as well. `pyruntime = no`
has no effect beside `pypackages`.

pygit2 is not a port. Picard imports it only when it is installed. Without it the plugin manager
cannot install plugins from git repositories; the rest of the program runs.

`build.sh` removes Picard's compiled translation catalogues, `picard/locale`, from the package;
its strings are English in the source.

The desktop entry, the file that puts a program in the application menu, is KDOS's own, written
over upstream's. Picard sets its desktop file name, and so its Wayland app id, to
`org.musicbrainz.Picard`, which `StartupWMClass` repeats. The app id is the name the desktop uses
to match a window to its menu entry. The entry claims no MIME type, so no kind of file opens in
Picard by default: audio files open in [elisa](#port-elisa), the player the shipped MIME
associations name, and Picard opens files and folders from its own window.

`runtime = python3-tomlkit`: exporting and importing an option profile reads and writes TOML
through `picard/profiles/exporter.py`, a submodule the [run-time needs](../../../../docs/kdos/03-architecture/packaging.md#run-time-needs) record does not read.
[python3-tomlkit](#port-python3-tomlkit) is a build-only port, so without the word a prebuilt
install would leave it out and the profile export would fail.
