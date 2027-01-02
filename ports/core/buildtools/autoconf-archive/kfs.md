## Notes
A missing `AX_*` macro does not fail at `aclocal` time; it survives into `configure` as a literal
word and fails there as `command not found`.
