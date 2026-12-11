## About

Step is KDE Education's interactive physics simulator. The learner places bodies, springs,
motors, gases and charged particles on a canvas, starts the clock and watches the simulation.
Graphs and meters can show any quantity.

The engine behind it is called StepCore. It solves the motion with [eigen](#port-eigen) and,
optionally, the GSL integrators. Units in the property editor convert through
[libqalculate](#port-libqalculate).

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Stops the configure step with an error if
  [kdoctools](#port-kdoctools), the tool that builds KDE handbooks, is missing. Upstream looks for
  it as an optional package, and without it leaves the handbook out.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_GSL=ON` — Stops the configure step if [gsl](#port-gsl) is
  missing. Upstream marks it optional and sets `STEPCORE_WITH_GSL` from the result of the find.
  Without GSL the GSL-powered solvers are missing from the solver list, so KDOS asks for
  an error instead.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qalculate=ON` — Stops the configure step if
  [libqalculate](#port-libqalculate) is missing, for the same reason. `STEP_WITH_QALCULATE`
  follows the find, and without it property values cannot be typed with units.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Python3=ON` — Tells CMake not to look for Python. Upstream uses
  Python only to write a translated copy of every example, tutorial and object description for
  each language in `po/`. Each copy is compiled from that language's catalogue by
  `step/data/extractxml`. Those copies are translations in all but their file type, so the
  language rule would not remove them, and this tree ships English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
  Without Python the English examples, tutorials and object descriptions are still installed.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

**Finding Eigen.** Step finds Eigen through `Eigen3Config.cmake`, the file a CMake build reads to
learn where a library is. The tree's [eigen](#port-eigen) is the 5.0 series, which still installs
its CMake package under that name.

**The file type.** A MIME type is the name a desktop uses for a kind of file. Upstream installs
its own MIME package, `org.kde.step.xml`, which defines `application/x-step` for the `MimeType=`
line of the desktop entry, the file that describes Step to the application menu. `kpkg` rebuilds
the MIME database on install. [shared-mime-info](#port-shared-mime-info) is in `depends` because
the configure step requires it.

**Downloading experiments.** The *Download New Experiments* action belongs to
[knewstuff](#port-knewstuff). It hides itself on KDOS, where KNewStuff is switched off
(`[KDE Action Restrictions][$i] ghns=false` in `/usr/share/kdos/xdg/kdeglobals`). The examples
the package installs are the ones Step offers.

**The window's name.** `KAboutData` gives the window the app_id `org.kde.step`, the name of
upstream's entry.
