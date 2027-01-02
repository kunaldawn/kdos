## Notes
The cpu_features release beside the source fills the empty submodule and is linked in statically.
`FMT_DEPRECATED_HEAVY_CORE` is defined because `qa_utils.cc` includes only `<fmt/core.h>`, which in
fmt 12 includes `format.h` only under that macro.
