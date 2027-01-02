## About
KCachegrind shows where a program spends its time, from the profiles of
[valgrind](#port-valgrind)'s Callgrind and Cachegrind: the cost of each function, its callers, and
the source beside it.

## Notes
- **Two converters are removed**: `hotshot2calltree` is Python 2, and `pprof2calltree` is PHP, which is
  not a port. The `rm` fails when a release drops one.
- **The call graph needs `dot`** from [graphviz](#port-graphviz) at run time.
