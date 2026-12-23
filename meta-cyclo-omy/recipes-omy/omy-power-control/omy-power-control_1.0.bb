# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
# NVD lookup on 2026-11-02 found no verified product mapping; retain BPN.
SUMMARY = "OMY Power Control Package"
DESCRIPTION = "Package for OMY power control binary"
HOMEPAGE = "https://github.com/ROBOTIS-GIT/cyclo_os"
BUGTRACKER = "https://github.com/ROBOTIS-GIT/cyclo_os/issues"
SECTION = "utils"
LICENSE = "Apache-2.0"
# nooelint: oelint.var.licenseremotefile
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

COMPATIBLE_MACHINE = "raspberrypi5"

inherit systemd cmake features_check

DEPENDS += "virtual/crypt"

SYSTEMD_AUTO_ENABLE = "enable"
SYSTEMD_SERVICE:${PN} = "omy-power-control.service"

SRC_URI = "file://omy_power_control \
           file://omy-power-control.service \
          "

S = "${UNPACKDIR}/omy_power_control"

# CMake configuration
EXTRA_OECMAKE = "\
    -DCMAKE_BUILD_TYPE=Release \
"

# Specify where to find headers and libraries
TARGET_CFLAGS += "-I${STAGING_DIR_TARGET}${includedir}"
TARGET_LDFLAGS += "-L${STAGING_DIR_TARGET}${libdir}"

do_install:append() {
    # Install the binary to the correct location
    install -d ${D}${bindir}
    install -m 0755 ${B}/power_control ${D}${bindir}

    # Install systemd service file
    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${UNPACKDIR}/omy-power-control.service ${D}${systemd_system_unitdir}
}

FILES:${PN} += "${bindir}/power_control"
FILES:${PN} += "${systemd_system_unitdir}/omy-power-control.service"
REQUIRED_DISTRO_FEATURES = "systemd"
