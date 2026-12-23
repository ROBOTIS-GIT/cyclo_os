# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
# Local udev configuration; iw is supplied by a separate recipe.
SUMMARY = "WiFi tweaks for Cyclo devices"
DESCRIPTION = "Disables WiFi power-save after interface renaming and on \
               NetworkManager connection activation, and applies an optional \
               regulatory country code from /data/config/wifi_country."

HOMEPAGE = "https://github.com/ROBOTIS-GIT/cyclo_os"
BUGTRACKER = "https://github.com/ROBOTIS-GIT/cyclo_os/issues"
SECTION = "net"
LICENSE = "Apache-2.0"
# nooelint: oelint.var.licenseremotefile
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

inherit systemd features_check

REQUIRED_DISTRO_FEATURES = "systemd"

SYSTEMD_AUTO_ENABLE:${PN} = "enable"
SYSTEMD_SERVICE:${PN} = "set-wifi-country.service"

SRC_URI = "file://90-wifi-powersave.rules \
           file://40-wifi-powersave.conf \
           file://set-wifi-country.sh \
           file://set-wifi-country.service"

S = "${UNPACKDIR}"

do_install() {
    install -d ${D}${sysconfdir}/udev/rules.d ${D}${sysconfdir}/NetworkManager/conf.d
    install -m 0644 ${UNPACKDIR}/90-wifi-powersave.rules \
        ${D}${sysconfdir}/udev/rules.d/90-wifi-powersave.rules
    install -m 0644 ${UNPACKDIR}/40-wifi-powersave.conf \
        ${D}${sysconfdir}/NetworkManager/conf.d/40-wifi-powersave.conf

    install -d ${D}${bindir}
    install -m 0755 ${UNPACKDIR}/set-wifi-country.sh ${D}${bindir}/set-wifi-country.sh

    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${UNPACKDIR}/set-wifi-country.service \
        ${D}${systemd_system_unitdir}/set-wifi-country.service
}

FILES:${PN} += "${sysconfdir}/udev/rules.d/90-wifi-powersave.rules \
                ${sysconfdir}/NetworkManager/conf.d/40-wifi-powersave.conf \
                ${bindir}/set-wifi-country.sh \
                ${systemd_system_unitdir}/set-wifi-country.service"

CONFFILES:${PN} += "${sysconfdir}/NetworkManager/conf.d/40-wifi-powersave.conf"

# udev rule and set-wifi-country.sh call /usr/sbin/iw.
RDEPENDS:${PN} += "iw"
