## About

[ipykernel]{.idx} is the IPython kernel for Jupyter: it runs [ipython](#port-ipython) behind
the Jupyter messaging protocol over ZeroMQ, so a front end in another process sends it code and
reads back the results. [jupyterlab](#port-jupyterlab)'s notebooks and consoles run it, and
[spyder](#port-spyder)'s console runs it through spyder-kernels.

## Notes

`series = 6` holds the port on ipykernel 6. The spyder-kernels in spyder's vendor bundle
requires `ipykernel>=6.29.3,<7`, and ipykernel 7 depends on `nest-asyncio2`, which is not a
port; see [Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering).
