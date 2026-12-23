SUMMARY = "Cyclo hardware support for Jetson Orin NX"
DESCRIPTION = "Tegra utilities and NVIDIA container tools."
BUGTRACKER = "https://github.com/ROBOTIS-GIT/cyclo_os/issues"
SECTION = "base"

PACKAGE_ARCH = "${MACHINE_ARCH}"

inherit packagegroup

COMPATIBLE_MACHINE = "^p3768-0000-p3767-0000$"

RDEPENDS:${PN} = "\
    jetson-clocks-boot \
    l4t-usb-device-mode \
    nvidia-container-toolkit \
    nvidia-drm-loadconf \
    python3-jetson-stats \
    tegra-nvpmodel \
    tegra-storage-layout-base-eula \
    tegra-tools \
"
