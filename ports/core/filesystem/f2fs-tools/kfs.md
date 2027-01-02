## Notes

The libuuid probe's cache answer is preset. Without libuuid `uuid_generate()` compiles to nothing
and every `mkfs.f2fs` writes the same all-zero UUID; the preset makes a missing library a link
failure.
