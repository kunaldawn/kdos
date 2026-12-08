## About

[ipykernel]{.idx} is the IPython kernel for Jupyter. A kernel is the process that runs the code
you type into a notebook or console. ipykernel runs [ipython](#port-ipython) behind the Jupyter
messaging protocol over ZeroMQ, a messaging library, so a front end in another process sends it
code and reads back the results.

In KDOS, [jupyterlab](#port-jupyterlab)'s notebooks and consoles run it, and
[spyder](#port-spyder)'s console runs it through spyder-kernels.

## Notes

The recipe's `series = 6` line holds the port on ipykernel 6, so the update checker does not
offer a release past that line; see
[Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering). There are two
reasons for staying there:

- The spyder-kernels in spyder's vendor bundle requires `ipykernel>=6.29.3,<7`.
- ipykernel 7 depends on `nest-asyncio2`, which is not a port.
