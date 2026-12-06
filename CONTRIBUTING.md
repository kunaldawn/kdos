# Contributing to KDOS

KDOS is one repository: the recipes every package is built from, KDOS's own programs, the files
laid onto the image, the build, and the two books that describe it. A contribution is a pull request
against it. The easiest one is a port, a recipe for one piece of software.

## Before you start

- **Read the book first.** [The KDOS book](docs/kdos/README.md) is the authority on how the system
  works and why; its reading paths say where to begin. [Developing](docs/kdos/05-developer/developing.md)
  lists what a development machine needs and the short loops that rebuild one thing.
- **For a port, read [Writing ports](docs/kdos/05-developer/writing-ports.md).** It covers the two
  files of a recipe (`kpkgbuild` and `build.sh`), choosing its shelf from `ports/shelves`, the phase
  list it joins, and its notes in `kfs.md`, with a walkthrough of adding one.
- **Turn on the pre-push hook**, once per clone:

  ```sh
  git config core.hooksPath script/hooks
  ```

  It refuses a push that breaks the ports layout, adds a patch without a `Subject:` line, leaves
  either book failing its checks or `README.md` stale, or names a source the archive does not hold.
  [Known gaps](docs/kdos/06-reference/known-gaps.md#a-clone-does-not-check-what-it-pushes-unless-you-enable-the-hook)
  lists what it does not catch.

## The rules every change keeps

These are the project's hard rules. A pull request that breaks one is sent back, however good the
rest of it is.

1. **A change updates its documentation in the same change.** Every page of `docs/kdos` and
   `docs/kfs`, every code comment and every shipped configuration file that describes the behaviour
   you changed is rewritten to describe the new behaviour. The new text replaces the old; it does
   not sit beside it.
2. **No document or comment records history.** Write what the code does and what breaks if it
   changes, never which bug a line fixed or what it used to do. That belongs in the commit message.
3. **No systemd.** PID 1 is sysvinit, services are `rcS` scripts supervised by `ksvc`, `elogind` is
   the one logind and `basu` the one sd-bus library. No recipe installs a unit file.
4. **No Xorg server.** The desktop is Wayland; Xwayland is the one X server, for applications that
   need it.
5. **The desktop is KDE Plasma, and KDOS's desktop code is Qt 6 and KDE Frameworks**, under
   `src/desktop/` only. Code under `src/system/`, `src/daemons/` and `src/art/`, every `libk*`
   library and everything that runs as root or before the login links no toolkit.
6. **A recipe holds no comments explaining itself.** `kpkgbuild` and `build.sh` carry the banner and
   the commands. Why a port passes a flag or carries a patch goes in its `kfs.md`.
7. **No stream-editor edits of upstream sources.** Use a build flag. When there is none, ship a real
   `.patch` beside the recipe, and open it with a `Subject:` line saying what it changes.
8. **KDOS's own code follows the conventions in the book:** prefixed symbols in the `libk*`
   libraries, no `system()` or `sh -c` in a program that handles names, colours from a palette slot
   or a theme role and never a literal, and the command-line convention every KDOS program keeps
   (help on standard output and exit 0, a usage error on standard error and exit 2).

## Before you open a pull request

Run the checks that stand in for a build; together they take a few minutes and need no built tree:

```sh
make check
```

[Testing](docs/kdos/05-developer/testing.md#which-one-to-run) says which check covers which kind of
change, and how to test a port in the development image. GitHub runs the same checks on every push
and pull request (`.github/workflows/checks.yml`), and marks the pull request with the result.

A recipe that names a new source by its `sha256` is not complete until the source is in KDOS's
source archive. Say so in the pull request: publishing to the archive needs the maintainer's token,
and the maintainer does it before the change lands.

## How a change lands

The maintainer reviews every pull request and commits it, often several related changes as one
commit, so your commits may be squashed or reworded on the way in. You stay the author of what you
wrote.

KDOS's own code is under the [MIT licence](LICENSE); a contribution is accepted under it. A port's
own licence is upstream's and goes in its recipe.

## Questions, bugs and security

- A question: [GitHub Discussions](https://github.com/kunaldawn/kdos/discussions).
- A bug, or how KDOS ran on your machine: the bug and hardware forms under
  [New issue](https://github.com/kunaldawn/kdos/issues/new/choose), after reading
  [Known gaps](docs/kdos/06-reference/known-gaps.md).
- A vulnerability: privately, as [SECURITY.md](SECURITY.md) describes. Never in a public issue.
