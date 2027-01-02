## About

[ipykernel]{.idx} runs the Python code you type into a notebook or console, with
[ipython](#port-ipython). [jupyterlab](#port-jupyterlab) and [spyder](#port-spyder) use it.

## Notes

Stay on ipykernel 6, which `series = 6` does. The spyder-kernels in spyder's bundle requires a
version below 7, and ipykernel 7 needs `nest-asyncio2`, which is not a port.
