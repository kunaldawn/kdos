## Notes

The driver installs into its libdir's `dri`, which must be the directory libva searches.
`ENABLE_KERNELS` stays `ON`, with the prebuilt shaders (`BUILD_KERNELS=OFF`): turning it off is not
a size trim, it switches off every feature that needs a prebuilt shader.
