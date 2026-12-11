## About

LibYAML is a C library that parses and emits YAML, a text format for structured data. The port is
named `yaml`. It installs the header `yaml.h`, the library `libyaml-0.so.2`, and the pkg-config
module `yaml-0.1`.

In KDOS it is the fast path under the YAML readers of two languages:

- [python3-yaml](#port-python3-yaml) is built with `PYYAML_FORCE_LIBYAML=1`, so PyYAML's C loader
  and dumper are compiled against it.
- Ruby's `psych` extension links it.

Other ports use it too. [dtc](#port-dtc) uses it to write device trees as YAML, and
[universal-ctags](#port-universal-ctags) to index YAML files. libcamera links it as well, and
libblockdev and libfyaml also name it in `depends`.

The recipe is upstream's autotools build with no switches of its own.
