FILESEXTRAPATHS:prepend:raspberrypi5 := "${THISDIR}/systemd-serialgetty:"

SRC_URI:append:raspberrypi5 = " file://115200-baud.conf"
S:raspberrypi5 = "${UNPACKDIR}"
RDEPENDS:${PN}:append:raspberrypi5 = " coreutils"

do_install:append:raspberrypi5() {
    install -d ${D}${sysconfdir}/systemd/system/serial-getty@ttyAMA0.service.d
    sed -e 's|@BINDIR@|${bindir}|g' ${UNPACKDIR}/115200-baud.conf \
        > ${D}${sysconfdir}/systemd/system/serial-getty@ttyAMA0.service.d/115200-baud.conf
    chmod 0644 ${D}${sysconfdir}/systemd/system/serial-getty@ttyAMA0.service.d/115200-baud.conf
}
