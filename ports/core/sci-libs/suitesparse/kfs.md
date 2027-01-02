## Notes
`SUITESPARSE_USE_64BIT_BLAS=OFF` matches the openblas port's 32-bit integers; a mismatched width
corrupts every BLAS call instead of failing the link.
