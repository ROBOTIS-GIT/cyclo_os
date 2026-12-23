FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI += "\
    file://daemon.json \
    file://10-data-root.conf \
"

do_install:append() {
    install -d ${D}${sysconfdir}/docker
    install -m 0644 ${UNPACKDIR}/daemon.json \
        ${D}${sysconfdir}/docker/daemon.json

    install -d ${D}${systemd_system_unitdir}/docker.service.d
    install -m 0644 ${UNPACKDIR}/10-data-root.conf \
        ${D}${systemd_system_unitdir}/docker.service.d/10-data-root.conf
}

FILES:${PN} += "\
    ${sysconfdir}/docker/daemon.json \
    ${systemd_system_unitdir}/docker.service.d/10-data-root.conf \
"

CONFFILES:${PN} += "${sysconfdir}/docker/daemon.json"

SYSTEMD_SERVICE:${PN} += "docker.service"
