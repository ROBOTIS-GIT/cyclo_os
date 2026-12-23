FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI += "\
    file://config.toml \
    file://10-data-root.conf \
"

do_install:append() {
    install -d ${D}${sysconfdir}/containerd
    install -m 0644 ${UNPACKDIR}/config.toml \
        ${D}${sysconfdir}/containerd/config.toml

    install -d ${D}${systemd_system_unitdir}/containerd.service.d
    install -m 0644 ${UNPACKDIR}/10-data-root.conf \
        ${D}${systemd_system_unitdir}/containerd.service.d/10-data-root.conf
}

FILES:${PN} += "\
    ${sysconfdir}/containerd/config.toml \
    ${systemd_system_unitdir}/containerd.service.d/10-data-root.conf \
"

CONFFILES:${PN} += "${sysconfdir}/containerd/config.toml"
