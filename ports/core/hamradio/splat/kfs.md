## Notes

Upstream's `build` script is not used: it exits 0 after a failed compile, so a broken build would
package an empty directory.
