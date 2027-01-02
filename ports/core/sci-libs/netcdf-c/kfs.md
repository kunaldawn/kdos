## Notes
The HDF5 filter plugins install to `/usr/lib/hdf5/plugin`, which `NETCDF_WITH_PLUGIN_DIR` also puts
first on libnetcdf's search path; hdf5's compiled-in default is under `/usr/local`, and without the
plugins a zstd- or bzip2-compressed variable is unreadable.
