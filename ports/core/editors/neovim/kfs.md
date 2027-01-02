## Notes

The bundled dependencies are laid into CMake's download directory, where their `URL_HASH` matches
and nothing is fetched; a bump that changes one of neovim's pins changes its `source` and `sha256`
too.
