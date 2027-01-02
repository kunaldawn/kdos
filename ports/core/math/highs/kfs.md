## Notes

`BUILD_OPENBLAS` stays off, or configure fetches OpenBLAS. `libhighs_extras.so`, which libhighs
opens at solve time for `--solver hipo`, is installed by hand, because upstream installs it only in
a static build.
