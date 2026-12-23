FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI:append:tegra = " file://30-tegra-usb.conf file://90-network-arp.conf"
SRC_URI:append:p3768-0000-p3767-0000 = " file://35-k1-usb-lan.conf"

do_install:append:tegra() {
    install -D -m 0644 ${UNPACKDIR}/30-tegra-usb.conf \
        ${D}${sysconfdir}/NetworkManager/conf.d/30-tegra-usb.conf
    install -D -m 0644 ${UNPACKDIR}/90-network-arp.conf \
        ${D}${nonarch_libdir}/sysctl.d/90-network-arp.conf
}

do_install:append:p3768-0000-p3767-0000() {
    install -D -m 0644 ${UNPACKDIR}/35-k1-usb-lan.conf \
        ${D}${sysconfdir}/NetworkManager/conf.d/35-k1-usb-lan.conf
}

FILES:${PN}-daemon:append:tegra = " \
    ${sysconfdir}/NetworkManager/conf.d/30-tegra-usb.conf \
    ${nonarch_libdir}/sysctl.d/90-network-arp.conf \
"
FILES:${PN}-daemon:append:p3768-0000-p3767-0000 = " ${sysconfdir}/NetworkManager/conf.d/35-k1-usb-lan.conf"
CONFFILES:${PN}-daemon:append:p3768-0000-p3767-0000 = " ${sysconfdir}/NetworkManager/conf.d/35-k1-usb-lan.conf"
CONFFILES:${PN}-daemon:append:tegra = " ${sysconfdir}/NetworkManager/conf.d/30-tegra-usb.conf"
