# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
# Local udev rules; no separate upstream product to map.
SUMMARY = "OMY udev rules"
DESCRIPTION = "udev rules for OMY USB devices"
HOMEPAGE = "https://github.com/ROBOTIS-GIT/cyclo_os"
BUGTRACKER = "https://github.com/ROBOTIS-GIT/cyclo_os/issues"
SECTION = "base"
LICENSE = "Apache-2.0"
# nooelint: oelint.var.licenseremotefile
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

SRC_URI = "\
    file://99-omy.rules \
"

S = "${UNPACKDIR}"

do_install() {
    install -d ${D}${sysconfdir}/udev/rules.d
    install -m 0644 ${UNPACKDIR}/99-omy.rules ${D}${sysconfdir}/udev/rules.d/
}

FILES:${PN} += "\
    ${sysconfdir}/udev/rules.d \
"

RDEPENDS:${PN} += "udev"
