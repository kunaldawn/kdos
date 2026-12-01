# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   KD's Homebrew Linux Distro
# ---------------------------------

pdfium_ver=$(pkg-config --modversion libpdfium)
pdfium_build=${pdfium_ver#*.*.}
export GIVEN_FULLVER="$pdfium_ver"
export PDFIUM_PLATFORM="system-search:${pdfium_build%%.*}"
export PDFIUM_BINARY=/usr/lib/libpdfium.so
export PDFIUM_HEADERS=/usr/include/pdfium
pip3 install --ignore-installed --no-deps --no-index --no-build-isolation --root=$PKG --prefix=/usr .
