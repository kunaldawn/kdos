## About
[cloudpickle]{.idx} is a Python library that extends `pickle`, the standard module that turns a
Python object into bytes so it can be saved or sent to another program. Plain `pickle` refuses
functions, lambdas and classes defined interactively. cloudpickle handles those as well.

In KDOS, [spyder](#port-spyder)'s kernel, the separate process that runs your code, uses it to
send the values of the variables it shows across to the editor.
