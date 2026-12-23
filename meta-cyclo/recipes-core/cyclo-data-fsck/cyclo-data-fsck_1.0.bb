# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
SUMMARY = "Enable unattended filesystem repair for /data"
DESCRIPTION = "Configures systemd-fsck to automatically repair the Mender data partition."
HOMEPAGE = "https://github.com/ROBOTIS-GIT/cyclo_os"
BUGTRACKER = "https://github.com/ROBOTIS-GIT/cyclo_os/issues"
SECTION = "base"
LICENSE = "Apache-2.0"
# nooelint: oelint.var.licenseremotefile
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

SRC_URI = "file://repair.conf"

S = "${UNPACKDIR}"

PACKAGE_ARCH = "${MACHINE_ARCH}"

do_install() {
    data_device=$(basename "${MENDER_DATA_PART}")
    install -D -m 0644 ${UNPACKDIR}/repair.conf \
        "${D}${systemd_system_unitdir}/systemd-fsck@dev-$data_device.service.d/repair.conf"
}

FILES:${PN} += "${systemd_system_unitdir}/systemd-fsck@dev-*.service.d"
RDEPENDS:${PN} = "e2fsprogs-e2fsck"
