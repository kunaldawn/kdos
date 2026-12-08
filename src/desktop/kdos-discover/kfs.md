## About
`kdos-discover` is what makes [Discover](#port-discover), KDE's software centre, the software
centre of KDOS. Discover learns what software there is from plugins called backends, and this port
supplies the KDOS one with the programs it needs around it. It installs five things:

- **`kdos-backend.so`**, a Discover backend in `/usr/lib/qt6/plugins/discover/`. A resource is
  Discover's word for one entry it lists, and an origin is where that entry comes from. The backend
  lists software under six origins:

  | Origin | What it lists |
  |---|---|
  | `kdos-packs` | the packs in the pack store, and the catalogue rows whose pack is there |
  | `medium` | the packs and `.ktar` sets on the boot medium, and the rows whose pack is only there |
  | `kdos-store` | the rows with no pack anywhere, the catalogue's sets, and the Debian desktop applications the catalogue does not name |
  | `kdos-boxes` | boxes nothing else accounts for |
  | `kdos-ports` | host software |
  | `kdos-ports-source` | each binhost port not installed, offered built on this computer |

  The terms in the table are KDOS's own:

  - A [pack](../../../docs/kdos/06-reference/glossary.md#pack) is one application, runtime, base
    or dataset as a single signed file.
  - A [box](../../../docs/kdos/06-reference/glossary.md#box) is the container an application runs
    in.
  - The [catalogue](../../../docs/kdos/06-reference/glossary.md#catalogue) is the shipped list of
    every application KDOS knows how to build, and a row is one line of it.
  - The [medium](../../../docs/kdos/06-reference/glossary.md#medium) is the USB stick or disc
    image KDOS boots from.
  - A [binhost](../../../docs/kdos/06-reference/glossary.md#binhost) is a directory of prebuilt
    host packages with a signed index.

  Discover shows each resource's origin as the way it installs, with one label of five: Prebuilt,
  Built from source, Box app, Box app · Proprietary or Pack. `kdos app` and `kdos update install
  --dry-run` print the same words. The backend's categories add a page per label, and one per
  group of the catalogue and `/ports/groups` together. The backend also opens a `.ktar` or
  `.kpack` handed to Discover from a file manager.

  Every answer comes from the tool that owns it:

  - `kdos-appbox catalogue` says what is installed.
  - `kdos-box list` says what each box is made of.
  - [kdos-packd](#port-kdos-packd)'s socket says what the pack store and the medium hold.
  - `kpkg list` says which ports are installed.
  - `kdos-box profile` says what a box is allowed, and is asked only when the box's page opens.

  An install or a removal is a list of argument vectors and kdos-packd requests, run one
  transaction at a time, with no shell. An argument vector is a program name and its arguments as
  separate strings, so no shell reads them as a command line.

  A catalogue row whose pack is already in the store or on the medium becomes a box over that
  pack, offline. Only a row with no pack anywhere is built by the store
  [lane](../../../docs/kdos/06-reference/glossary.md#lane), the route that builds an application's
  container image on this machine. That lane reaches the Debian archive and says so before it
  starts.

  When the backend starts, it asks [kdos-sysupdated](#port-kdos-sysupdated)'s `ListJobs` for a
  system update that an earlier Discover left running. It shows that job as a "System update"
  transaction, installing the slot when the acquire ends well. An acquire is the daemon's job
  that fills the spare [root slot](../../../docs/kdos/06-reference/glossary.md#root-slot) with the
  update. A root slot is one of the two root filesystems, A and B, on an installed disk.
- **`KdosNotifier.so`**, in `discover-notifier/`, the plugin that puts the A/B system update in
  Discover's tray. It fetches nothing and reads what the machine already knows:

  - kdos-sysupdated's io.kdos.Slots1 State, for the offered version, the update job in progress
    and a slot armed with a newer version and waiting for a restart;
  - kdos-sysupdated's ListSlots, for the running slot's version;
  - `kdos cve --json`, for the known vulnerabilities an update closes;
  - `/var/lib/kdos/update.json` and `kdos-bootctl status --json`, in kdos-sysupdated's place when
    it does not answer.
- **`kdos-discover-catalog`**, which writes two files. AppStream is the freedesktop.org format
  that describes applications to software centres. From kpkg's manifests the program writes
  `/usr/share/swcatalog/xml/kdos-ports.xml`, the AppStream catalogue of the host's ports. With
  `--debian-exclude` it writes `kdos-debian-exclude.xml`, the `remove-component` merges that take
  the applications `debian-exclude` names out of every AppStream pool.
- **`kdos-ports-helper`**, the root step behind two actions. polkit is the service that decides
  whether a user's program may do something that needs root, and `pkexec` is its command that
  runs a program as root once polkit agrees. The helper is run through `pkexec` under the polkit
  action `io.kdos.ports.install` to install host software prebuilt from the signed binhost, and
  under `io.kdos.ports.remove` to remove a port installed on request.
- **`kdos-ports-builder`**, the root step behind building host software on this computer, the
  `kdos-ports-source` origin. It is run through `pkexec` under `io.kdos.ports.build`.

The port also does three smaller things:

- It points Discover's featured list at `/usr/share/kdos/discover/featured.json`.
- It ships `/usr/share/kdos/discover/debian-exclude`, the Debian packages the backend never
  offers to build in a box.
- It defines the MIME types (the names of file types) `application/vnd.kdos.ktar` and
  `application/vnd.kdos.kpack`, with a hidden desktop entry that opens both in Discover.

How Discover, the backend and the system update fit together is in
[Discover](../../../docs/kdos/04-programs/discover.md).

## Flags
- `-D BUILD_TESTING=OFF` — Builds no tests in this package. The tests in `tests/` read fixtures
  (saved samples) of every tool's output and need Qt's test library, so
  `testing/plasmatest.sh` builds and runs them in the development container.
- `-D KF_SKIP_PO_PROCESSING=ON` — Installs no translations, because the image is English only.
  Every string still goes through `i18n()`, KDE's translation call, under the domain
  `kdos-discover`.
- `-D KDE_INSTALL_USE_QT_SYS_PATHS=ON` — Installs the two plugins under Qt's own plugin
  directory, `/usr/lib/qt6/plugins`. Discover's loaders look there for `discover/` and
  `discover-notifier/`.
- `-I"$LIBS/libkbase"`, `"$LIBS"/libkbase/*.c` — Compile libkbase's sources into
  `kdos-ports-helper` and `kdos-ports-builder`. Both are C programs that use libkbase for its
  argument-vector runner and link no Qt. `$LIBS` is `src/libs`.
- `-DKPH_BUILD` — Compiles `helper/kdos-ports-helper.c` a second time as `kdos-ports-builder`,
  which runs `kdos update install --source` where the helper runs `--prebuilt`. pkexec picks the
  polkit action by the program's path, so the two routes are two programs, each under its own
  action. `io.kdos.ports.build` asks for the password every time, because the build runs a
  recipe's `build.sh` as root, and a grant kept from a prebuilt install must not cover it.

## Notes
- **It is locked to one discover release.** libdiscover, the library a Discover plugin is written
  against, is private. Discover installs no header and promises no ABI, the binary interface a
  compiled plugin depends on. Both plugin interfaces also carry discover's full version in their
  IID, the identifier string of a Qt plugin interface
  (`org.kde.discover.6.8.4.AbstractResourcesBackendFactory`). Discover's loaders skip a plugin
  whose IID differs with nothing but a debug line, so a stale build vanishes from Discover without
  an error.

  The discover recipe copies libdiscover's headers to
  `/usr/include/discover`, and `CMakeLists.txt` refuses to configure against any discover but
  `KDOS_DISCOVER_VERSION`. A discover bump, a point release included, therefore rebuilds this
  port: re-test the backend and the notifier against the new headers and change that line.
- **Nothing downloads.** A refresh asks local tools and reads local files, and Discover's "Check
  for updates" is the same refresh. Screenshots are shown only when they are files on the
  machine. The Debian lane's metadata is the DEP-11 catalogue, Debian's AppStream data, which
  [debian-dep11](#port-debian-dep11) installs under `/usr/share/swcatalog`. It is read lazily: a
  resource is made for a Debian application only when a search or a category asks for it, or when
  its box exists.
- **A link waits for the machine to be read.** Discover asks for the featured list's
  `kdos-backend://` links and for KRunner's `appstream://` links as soon as the backend loads,
  before its first refresh lands. The backend answers each link once that refresh has landed, and
  an `appstream://` link once the AppStream pool has loaded too, so neither is answered "no
  entry".
- **Every resource has an `appstreamId`.** Discover's lists drop every resource whose
  `appstreamId` an earlier one in the list has. A resource with no AppStream component therefore
  gets `io.kdos.<lane>.<id>`; its link stays `kdos-backend://<lane>/<id>`.
- **Debian applications need kdos-appbox's `deb:` form.** `install deb:<package>` and
  `uninstall deb:<package>` build and remove a box named `deb.<package>`, with each `+` in the
  package name spelled `_`. The backend reads that name back to tell that a Debian application is
  installed.
- **Host software is read-only here until a binhost is fetched, and removable only when asked
  for.** The `kdos-ports` lane lists what is installed. Whether a port can be removed depends on
  the world set, `/var/lib/kdos/world`, which lists the packages somebody installed on purpose:

  - A port of the image has no line in `/var/lib/kdos/world` and is part of the system. So is one
    that an installed package depends on.
  - Only a world port nothing installed needs gets Remove. `kdos update removable --json` names
    those ports at each refresh.
  - Remove runs `kdos update remove --dry-run` as the user and asks "Remove <Name>?" when it
    prints `remove <port>`. Only on a yes does it run `kdos-ports-helper remove` under
    `io.kdos.ports.remove`.

  Once `kdos update fetch` has put the release's signed binhost index and its catalogue in
  `/var/lib/kdos/binhost`, a port that catalogue lists can be installed, prebuilt or built here.

  A port the binhost holds is two resources with one AppStream id, `kdos-ports` and
  `kdos-ports-source`, whether it is installed or not. Discover therefore lists one application
  with two origins in its source picker. Both resources stay because Discover's application page
  keeps the most sources it has seen while it is open: a twin that came and went with the install
  would leave the page with no picker after a removal. Which of two resources with one id a
  Discover list keeps is decided by the list's sort, not by the backend. A list therefore carries
  only one of the two: the one `install =` in `/etc/kdos/update.conf` prefers, or the `kdos-ports`
  one once the port is installed. A link answers both, that one first.

  Before `pkexec`, the plan runs the install's `--dry-run` as the user and asks through
  `Transaction::proceedRequest`, so the counts come before the password. The two root programs
  then take over:

  - `kdos-ports-helper` checks the name, clears the environment pkexec handed it and runs `kdos
    update install --prebuilt <port>`.
  - `kdos-ports-builder` does the same with `--source`. It passes `--build-deps=` only when given
    one, so `build-deps =` in `/etc/kdos/update.conf` decides otherwise.
  - Both set `KDOS_UPDATE_FRONT=discover`, so the words about a cut download name the Install
    button.
  - The builder copies the run's output into `/var/log/kdos-build/<port>.log`. The log is kept on
    a failure and named under `KDOS_UPDATE_LOG` at the end of the failed build's line, since a
    failed build's work directory is removed.

  `kdos update install` owns the route: the binhost download and its checks, the build under
  `/etc/kdos/chroot.env`'s environment, the origin file and the world set. Then the helper writes
  the catalogue again.

  The helpers are separate programs because pkexec's grant names a program and at most its first
  argument, so granting `/usr/bin/kdos` would grant every subcommand. The helper's two actions
  each name their verb in `exec.argv1`. pkexec takes the first action that matches, and an action
  naming the path alone would match either verb.
- **The helper's standard input is its cancel.** SIGTERM is the signal that asks a program to stop.
  After pkexec the helper is root, and Discover's SIGTERM to its process group is refused. A build
  would go on until its next write met a closed pipe. So the transaction starts every step with an
  open stdin pipe, and Cancel closes it. The helper does the rest:

  - It runs `kdos update` in a process group of its own, with `/dev/null` for input.
  - On end of file or a hang-up on stdin (or SIGTERM, SIGINT, SIGHUP to itself) it sends SIGTERM
    to that group, and SIGKILL after 60 seconds.
  - It waits for the group to be gone, writes no catalogue and exits 130 with
    `==> <port>: cancelled`.

  The transaction ends Cancelled only on the process's exit, so the backend's refresh never meets
  a run still holding the package lock.

  Before the helper's first line, pkexec itself may end the step:

  - 126 is a dismissed password dialog, which ends the transaction Cancelled.
  - 127 with "Error executing command as another user: Not authorized" ends it Cancelled with a
    passive message. KDE's agent answers Cancel with that line, and so does polkit refusing the
    account, so the message names both.
  - Any other 127, "No authentication agent found." among them, is a failure with pkexec's line.

  A step stays in Discover's `SetupStatus` until the helper's first line, and those three readings
  apply only in that status. The SetupStatus guard keeps a 126 or 127 from the helper itself a
  failure. A helper started with stdin on `/dev/null` cancels at once. The backend test's fake
  helper ignores SIGTERM, as a root one does, and leaves only when stdin closes.
- **Host software is read from its two catalogue files, not from the AppStream pool.** The pool
  keys every component of the OS catalogue by a data id with the origin `os`. `org.kde.kate` from
  `kdos-ports.xml` and `org.kde.kate` from Debian's DEP-11 file would therefore be one component,
  whichever loaded last. The backend parses `kdos-ports.xml` and each binhost's
  `kdos-binhost.xml` directly at every refresh, and keeps the pool for the Debian lane's search
  and categories. It never offers in a box a Debian application whose component id a host port
  already has.
- **The exclusion list reaches KRunner only through the pool.** KRunner's software results search
  the AppStream pool themselves, so the backend's own filter does not reach them. The image step
  `086_swcatalog.sh` therefore runs `kdos-discover-catalog --debian-exclude` to write the
  `remove-component` merges that take each listed application out of the pool.

  A merge removes every lower-priority component of its id, a host port's in `kdos-ports.xml`
  included. That costs nothing: the backend reads `kdos-ports.xml` itself, and KRunner offers no
  installed application. The file is written at the image step and not in `build.sh`, because the
  DEP-11 catalogue it reads is in the build tree but not in the development container that builds
  this port for `plasmatest`.
- **The catalogue is written wherever packages change.** `kdos-discover-catalog` rewrites the
  whole of `kdos-ports.xml` from kpkg's manifests. A port's own metainfo, the AppStream file an
  application ships to describe itself, is its component, given the package name. A desktop entry
  no metainfo launches is read by libappstream's desktop-entry reader. The image step runs the
  program once over the finished tree.

  The program fills in what a component lacks:

  - A component with no licence or homepage takes its recipe's `license =` and `homepage =` from
    the first `kpkgbuild` of the port under `<root>/ports/core`, `<root>/ports/src` or
    `<root>/kdos/src` (the 70_image chroot binds the ports tree at `/ports` and the repository at
    `/kdos`).
  - A component with no untranslated name takes its desktop entry's `Name` (for metainfo, the
    first entry it launches).
  - A component with no summary takes the entry's `Comment`, else a `GenericName` that is not its
    name, else the recipe's `description =`, read from the same `kpkgbuild`.
  - The developer is copied only from a metainfo file the package installs, never made up;
    Discover says "Unknown author" otherwise.

  Every component read from a bare desktop entry carries the custom value `KDOS::BareEntry=1`,
  and no other component carries the key. In a catalogue with any such value the backend tells a
  suite's face, LibreOffice's start centre, by that mark alone. It never goes by a missing
  licence, which no component with a recipe lacks.

  The published binhost's catalogue has no mark anywhere, and that is the catalogue a freshly
  installed machine reads until `kdos update fetch` brings its own release's. A catalogue with no
  mark is read by what a desktop entry lacks: a desktop application with a `.desktop` id and no
  description, which the desktop-entry reader never writes, is a bare entry. Read by the mark
  alone, that catalogue would list LibreOffice as Base.
- **The install confirmation counts the cache.** `kdos update install --dry-run`'s `total` counts
  every prebuilt package and only the bytes not yet in `/var/lib/kdos/binhost`. A total with no
  bytes is therefore said as "already downloaded", never as a download of 0 bytes.
