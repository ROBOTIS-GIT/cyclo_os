# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
# Local udev rules; no separate upstream product to map.
SUMMARY = "udev rules for ROBOTIS U2D2 (FTDI FT232HQ, 0403:6014)"
DESCRIPTION = "\
    Drops FTDI ftdi_sio latency_timer from 16 ms to 1 ms (required for high-rate \
    Dynamixel control via DynamixelSDK), creates a stable /dev/u2d2 symlink, and \
    opens 0666 permissions so non-root processes (docker containers, ROS2 nodes) \
    can open the device without dialout group plumbing.\
"
HOMEPAGE = "https://github.com/ROBOTIS-GIT/cyclo_os"
BUGTRACKER = "https://github.com/ROBOTIS-GIT/cyclo_os/issues"
SECTION = "base"
LICENSE = "Apache-2.0"
# nooelint: oelint.var.licenseremotefile
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

# Only meaningful on machines that actually have USB host ports the U2D2
# can plug into. Restricting to tegra also lines us up with l4t-usb-device-
# mode's COMPATIBLE_MACHINE so the two recipes are scoped consistently.
COMPATIBLE_MACHINE = "(tegra)"

SRC_URI = "file://99-u2d2.rules"

S = "${UNPACKDIR}"

do_configure[noexec] = "1"
do_compile[noexec] = "1"

do_install() {
    install -d ${D}${sysconfdir}/udev/rules.d
    install -m 0644 ${S}/99-u2d2.rules ${D}${sysconfdir}/udev/rules.d/
}

FILES:${PN} += "${sysconfdir}/udev/rules.d/99-u2d2.rules"

# We don't strictly REQUIRE these here -- the kas yml's usb_host_serial
# block is what guarantees the modules are in the rootfs -- but RRECOMMENDS
# documents the dependency so this recipe is self-contained when reused.
RRECOMMENDS:${PN} = "kernel-module-usbserial kernel-module-ftdi-sio"
