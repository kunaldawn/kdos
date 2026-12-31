#!/bin/bash
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   KD's Homebrew Linux Distro
# ---------------------------------

patch -p1 -i "$PORT_SRC/hidapi-default-backend.patch"
patch -p1 -i "$PORT_SRC/sys-select-header.patch"

cmake -S . -B build -G Ninja \
	-D CMAKE_POLICY_VERSION_MINIMUM=3.5 \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D CMAKE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D CMAKE_C_FLAGS_RELEASE="-O3 -DNDEBUG -g0" \
	-D CMAKE_CXX_FLAGS_RELEASE="-O3 -DNDEBUG -g0" \
	-D FIX_WARNINGS=OFF \
	-D UDEVRULES_INSTALL_DIR=/usr/lib/udev/rules.d \
	-D INDI_BUILD_SERVER=ON \
	-D INDI_BUILD_CLIENT=ON \
	-D INDI_BUILD_DRIVERS=ON \
	-D INDI_BUILD_QT_CLIENT=OFF \
	-D INDI_BUILD_SHARED=ON \
	-D INDI_BUILD_STATIC=OFF \
	-D INDI_BUILD_XISF=OFF \
	-D INDI_BUILD_EXAMPLES=OFF \
	-D INDI_BUILD_UNITTESTS=OFF \
	-D INDI_BUILD_INTEGTESTS=OFF \
	-D INDI_SYSTEM_JSONLIB=ON \
	-D INDI_SYSTEM_HIDAPILIB=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build

rm "$PKG/usr/lib/udev/rules.d/99-indi_auxiliary.rules"
cat > "$PKG/usr/lib/udev/rules.d/70-indi-hid.rules" <<'RULES'
SUBSYSTEM=="usb", ENV{DEVTYPE}=="usb_device", ATTR{idVendor}=="134a", GROUP="dialout", MODE="0660"
SUBSYSTEM=="hidraw", ATTRS{idVendor}=="134a", GROUP="dialout", MODE="0660"
SUBSYSTEM=="hidraw", ATTRS{idVendor}=="04d8", ATTRS{idProduct}=="f056|f53a|f772|f812|fac2", GROUP="dialout", MODE="0660"
SUBSYSTEM=="hidraw", ATTRS{idVendor}=="20e1", ATTRS{idProduct}=="0002", GROUP="dialout", MODE="0660"
RULES
chmod 644 "$PKG/usr/lib/udev/rules.d/70-indi-hid.rules"
