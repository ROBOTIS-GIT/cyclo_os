# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
# Local desktop defaults and wallpaper; no separate upstream product to map.
SUMMARY = "Cyclo OS dconf defaults for the GNOME desktop"
DESCRIPTION = "Cyclo wallpaper and GNOME desktop defaults."
HOMEPAGE = "https://github.com/ROBOTIS-GIT/cyclo_os"
BUGTRACKER = "https://github.com/ROBOTIS-GIT/cyclo_os/issues"
SECTION = "x11/gnome"
LICENSE = "Apache-2.0"
# nooelint: oelint.var.licenseremotefile
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

SRC_URI = "file://01-cyclo-os-wallpaper file://cyclo_wallpaper.png file://user"
S = "${UNPACKDIR}"

do_install() {
    install -d ${D}${sysconfdir}/dconf/db/local.d
    install -m 0644 ${UNPACKDIR}/01-cyclo-os-wallpaper ${D}${sysconfdir}/dconf/db/local.d/01-cyclo-os-wallpaper

    # Without this, dconf never reads system-db:local and the key above
    # is silently ignored.
    install -d ${D}${sysconfdir}/dconf/profile
    install -m 0644 ${UNPACKDIR}/user ${D}${sysconfdir}/dconf/profile/user

    install -d ${D}${datadir}/backgrounds/cyclo
    install -m 0644 ${UNPACKDIR}/cyclo_wallpaper.png ${D}${datadir}/backgrounds/cyclo/cyclo_wallpaper.png
}

FILES:${PN} += "${sysconfdir}/dconf ${datadir}/backgrounds"

RDEPENDS:${PN} = "dconf"

# dconf isn't runnable under the qemu-user rootfs chroot; defer to first boot.
pkg_postinst_ontarget:${PN}[doc] = "Update the dconf database on the target."
pkg_postinst_ontarget:${PN}() {
    dconf update
}
