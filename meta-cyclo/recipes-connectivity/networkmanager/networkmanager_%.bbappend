FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# NetworkManager alone provides network-online readiness.
NETWORKMANAGER_MASKED_UNITS ?= "systemd-networkd-wait-online.service"

SRC_URI += "\
    file://10-data-path.conf \
    file://20-network-ownership.conf \
    file://networkmanager-wait-online.conf \
    file://networkmanager-data-path-mount.conf \
"

do_install:append() {
    install -d ${D}${sysconfdir}/NetworkManager/conf.d
    install -m 0644 ${UNPACKDIR}/10-data-path.conf \
        ${D}${sysconfdir}/NetworkManager/conf.d/10-data-path.conf
    install -m 0644 ${UNPACKDIR}/20-network-ownership.conf \
        ${D}${sysconfdir}/NetworkManager/conf.d/20-network-ownership.conf

    install -d ${D}${systemd_system_unitdir}/NetworkManager-wait-online.service.d
    install -m 0644 ${UNPACKDIR}/networkmanager-wait-online.conf \
        ${D}${systemd_system_unitdir}/NetworkManager-wait-online.service.d/timeout.conf

    install -d ${D}${sysconfdir}/systemd/system
    for unit in ${NETWORKMANAGER_MASKED_UNITS}; do
        ln -sf /dev/null ${D}${sysconfdir}/systemd/system/$unit
    done

    install -d ${D}${systemd_system_unitdir}/NetworkManager.service.d
    install -m 0644 ${UNPACKDIR}/networkmanager-data-path-mount.conf \
        ${D}${systemd_system_unitdir}/NetworkManager.service.d/10-data-path.conf
}

FILES:${PN}-daemon += "\
    ${systemd_system_unitdir}/NetworkManager-wait-online.service.d/timeout.conf \
    ${sysconfdir}/NetworkManager/conf.d/10-data-path.conf \
    ${sysconfdir}/NetworkManager/conf.d/20-network-ownership.conf \
    ${@" ".join(d.getVar("sysconfdir") + "/systemd/system/" + unit for unit in d.getVar("NETWORKMANAGER_MASKED_UNITS").split())} \
    ${systemd_system_unitdir}/NetworkManager.service.d/10-data-path.conf \
"

CONFFILES:${PN}-daemon += "\
    ${sysconfdir}/NetworkManager/conf.d/10-data-path.conf \
    ${sysconfdir}/NetworkManager/conf.d/20-network-ownership.conf \
"
