# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
# NVD lookup on 2026-11-02 found no verified product mapping; retain BPN.
SUMMARY = "Cyclo mdns service"
DESCRIPTION = "Set hostname at boot based on serial number for Cyclo mdns"
HOMEPAGE = "https://github.com/ROBOTIS-GIT/cyclo_os"
BUGTRACKER = "https://github.com/ROBOTIS-GIT/cyclo_os/issues"
SECTION = "net"
LICENSE = "Apache-2.0"
# nooelint: oelint.var.licenseremotefile
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

inherit systemd features_check

SYSTEMD_AUTO_ENABLE:${PN} = "enable"
SYSTEMD_SERVICE:${PN} = "set-hostname.service"

DEPENDS += "bash"

CYCLO_MDNS_HOSTNAME_PREFIX ?= ""

SRC_URI = "file://set-hostname.sh \
           file://set-hostname.service \
           file://cyclo-mdns.default.in"

S = "${UNPACKDIR}"

do_install() {
    install -d ${D}${bindir}
    install -m 0755 ${UNPACKDIR}/set-hostname.sh ${D}${bindir}/set-hostname.sh

    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${UNPACKDIR}/set-hostname.service ${D}${systemd_system_unitdir}/set-hostname.service

    install -d ${D}${sysconfdir}/default
    sed 's|@HOSTNAME_PREFIX@|${CYCLO_MDNS_HOSTNAME_PREFIX}|g' \
        ${UNPACKDIR}/cyclo-mdns.default.in > ${D}${sysconfdir}/default/cyclo-mdns
    chmod 0644 ${D}${sysconfdir}/default/cyclo-mdns
}

FILES:${PN} += "${bindir}/set-hostname.sh"
FILES:${PN} += "${systemd_system_unitdir}/set-hostname.service"
FILES:${PN} += "${sysconfdir}/default/cyclo-mdns"

RDEPENDS:${PN} += "avahi-daemon libnss-mdns systemd"

REQUIRED_DISTRO_FEATURES = "systemd"
