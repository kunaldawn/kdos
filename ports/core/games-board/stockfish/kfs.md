## Notes

The evaluation network is a recipe source copied into `src/`, so the build fetches nothing.
`ARCH=x86-64-universal` builds one binary that picks its instruction-set level at start-up, and the
`build` target skips profile-guided optimisation, whose benchmark-timed profile differs between
builds.
