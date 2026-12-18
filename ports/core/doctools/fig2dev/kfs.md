## About
fig2dev converts drawings saved in the `.fig` format of the Xfig drawing program to EPS, PDF, SVG,
PNG and the LaTeX picture formats (PSTricks, TikZ and others). It reads every `.fig` file it is
handed, so its fixes are for crafted input: a file made on purpose to break the program.

## Patches
The numbered patches are upstream's fixes committed after 3.2.9a. They are the set Alpine carries,
and each header names its upstream commit. Most of them close a CVE, a publicly catalogued
security flaw: `01` fixes CVE-2025-31162 and CVE-2025-31164, `02` CVE-2025-31163, `03`
CVE-2025-46400, `04` CVE-2025-46398, `05` CVE-2025-46399 and `07` CVE-2025-46397. `06` is the
commit `07` is written on top of. Every one of them is a crash or an out-of-bounds access, a read
or write outside the memory the program set aside, on a crafted `.fig` file. A release past
3.2.9a carries them, so a version bump deletes the series.
