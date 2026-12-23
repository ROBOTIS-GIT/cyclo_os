FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI += "\
    file://journald-persistent.conf \
    file://90-rt-unlimited.conf \
    file://no-suspend.conf \
    file://timesyncd-timeout.conf \
"

do_install:append() {
    install -d ${D}${sysconfdir}/systemd/journald.conf.d
    install -m 0644 ${UNPACKDIR}/journald-persistent.conf \
        ${D}${sysconfdir}/systemd/journald.conf.d/10-persistent.conf

    install -D -m 0644 ${UNPACKDIR}/90-rt-unlimited.conf \
        ${D}${sysconfdir}/sysctl.d/90-rt-unlimited.conf
    install -D -m 0644 ${UNPACKDIR}/no-suspend.conf \
        ${D}${sysconfdir}/systemd/sleep.conf.d/10-no-suspend.conf
    install -D -m 0644 ${UNPACKDIR}/timesyncd-timeout.conf \
        ${D}${sysconfdir}/systemd/system/systemd-timesyncd.service.d/timeout.conf
}
