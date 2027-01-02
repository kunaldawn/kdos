## Flags

- `-DDUCKDB_OPTIMIZATION_PROFILE=NONE` — builds for the x86-64 baseline. Upstream's default needs AVX2 and stops with an illegal instruction on a processor or virtual machine without it.

## Notes

Extension autoloading and autoinstall are off, so the extensions in `BUILD_EXTENSIONS` are all there
are. With them on, a query that needs another downloads it from duckdb.org, and fails offline.
