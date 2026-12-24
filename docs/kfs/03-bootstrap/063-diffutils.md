# Diffutils

GNU diffutils is a set of programs that compare files. `diff` and `cmp` report how two files
differ. `diff3` compares three files, and `sdiff` shows two files side by side.

Other parts of the build rely on them. Configure scripts (the scripts that inspect the system
before a package is compiled) and test suites call these programs, and `patch` reads what `diff`
writes.

This page shows the commands of `script/phases/10_bootstrap/063_diffutils.sh` and explains them.
One of them answers a configure test in advance, and the options below say why.

**Source:** the archive of the [diffutils](#port-diffutils) port\
**Installs into:** `build/fs/usr`\
**Approximate build time:** 0.4 [SBU](../17-appendices/glossary.md#sbu)

## Installation of diffutils

The step unpacks the source, runs `./configure` with the options explained below, compiles with
`make`, and installs the result into `build/fs/usr`.

<!-- kfs:include script/phases/10_bootstrap/063_diffutils.sh lines=23-35 pin=7c7562f85d32 -->

### The meaning of the configure options

`--host=$KDOS_TARGET`, `--build=$(build-aux/config.guess)`, `--prefix=/usr`
: Together these ask for a cross build, which is a build on one system of programs meant to run on
  another. The programs are installed under `/usr`. See
  [Part III](intro.md#the-shape-of-a-step) for what each option does.

`--disable-nls`
: Build no message catalogues. A message catalogue is a file that holds a program's messages
  translated into another language.

`gl_cv_func_strcasecmp_works=y`

: Gives configure the answer to one of its tests, so that it does not run the test. The test
  comes from gnulib, a library of portability code that diffutils carries in its source, and it
  prints `checking whether strcasecmp works`. (`strcasecmp` is the C library function that
  compares two strings while ignoring upper and lower case.)

  The check has to run a test program. In a cross build it cannot, because the program is built
  for the target system. Without an answer, configure stops with
  `cannot run test program while cross compiling`. Any preset value skips the test.

  The value chosen has a consequence. gnulib accepts only a value ending in `yes` as a working
  `strcasecmp`. So `y` makes configure take musl's `strcasecmp` as faulty and compile gnulib's
  replacement into the programs. (musl is the C library KDOS uses.) The configure goes through
  either way. The native port runs the test, so it needs no answer.

## Contents of diffutils

**Installed programs:** [`cmp`]{.idx}, [`diff`]{.idx}, [`diff3`]{.idx} and [`sdiff`]{.idx}.

The [diffutils](#port-diffutils) port's page describes each program.

## Built again later

This step is not the last build of diffutils. The [diffutils](#port-diffutils) port, in
`20_selfhost`, is built inside the [chroot](../17-appendices/glossary.md#chroot). There the
`strcasecmp` test runs, so the port presets nothing.

The port adds one option, `--enable-threads=posix`, which names POSIX threads for gnulib's locking
code. [kpkg](../17-appendices/glossary.md#kpkg), the KDOS package manager, adopts the files this
step installed.

## See also

- [Part III](intro.md): the bootstrap
- [Findutils](064-findutils.md): the next step
- [The toolchain rebuilt as packages](../../kdos/05-developer/how-kdos-is-built.md#the-toolchain-rebuilt-as-packages-20_selfhost): diffutils among the tools the GCC build runs

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 17.* Previous: [16. Coreutils](062-coreutils.md) · [Contents](../README.md) · Next: [18. Findutils](064-findutils.md)
