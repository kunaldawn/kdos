## Notes

Do not pass the library directory: gflags declares it a `PATH` variable, so a value on the command
line is taken relative to the build directory.
