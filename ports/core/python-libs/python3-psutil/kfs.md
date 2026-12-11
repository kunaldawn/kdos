## About
[psutil]{.idx} reports processes, CPU, memory, disks, network and sensors to a Python program.
It reads `/proc` and `/sys`, the directories where the kernel presents its state as files. For
some figures it uses the kernel's ioctl interfaces through a C extension, a Python module
written in C and compiled (`psutil/_psutil_linux.abi3.so`).

[ipython](#port-ipython), [spyder](#port-spyder), [jupyterlab](#port-jupyterlab) and
[calibre](#port-calibre) are among the ports that import it.
