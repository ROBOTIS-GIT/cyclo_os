# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
# NVD lookup on 2026-11-02 found no verified product mapping; retain BPN.
SUMMARY = "Raspberry Pi UART runtime tuning helpers"
DESCRIPTION = "CPU, IRQ, and network tuning for Raspberry Pi UART workloads."
HOMEPAGE = "https://github.com/ROBOTIS-GIT/cyclo_os"
BUGTRACKER = "https://github.com/ROBOTIS-GIT/cyclo_os/issues"
SECTION = "utils"
LICENSE = "Apache-2.0"
# nooelint: oelint.var.licenseremotefile
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

SRC_URI = "\
    file://rpi-uart-rt.service \
    file://rpi-uart-rt-setup.sh \
"

S = "${UNPACKDIR}"

inherit systemd

do_install() {
    install -d ${D}${libexecdir}
    install -d ${D}${systemd_system_unitdir}
    install -m 0755 ${UNPACKDIR}/rpi-uart-rt-setup.sh ${D}${libexecdir}/rpi-uart-rt-setup.sh
    install -m 0644 ${UNPACKDIR}/rpi-uart-rt.service ${D}${systemd_system_unitdir}/rpi-uart-rt.service
}

FILES:${PN} += "\
    ${libexecdir}/rpi-uart-rt-setup.sh \
    ${systemd_system_unitdir}/rpi-uart-rt.service \
"

RDEPENDS:${PN} += "ethtool"

SYSTEMD_SERVICE:${PN} = "rpi-uart-rt.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"
