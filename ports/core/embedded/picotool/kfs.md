## Notes

The install is `cmake --install`, never `make install`, which reruns each device stub's
ExternalProject install and copies the stubs into the package under the source tree's path.
