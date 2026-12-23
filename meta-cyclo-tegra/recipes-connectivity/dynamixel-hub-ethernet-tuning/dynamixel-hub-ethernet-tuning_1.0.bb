# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
# NVD lookup on 2026-11-02 found no verified product mapping; retain BPN.
SUMMARY = "Apply low-latency Ethernet settings for DYNAMIXEL Hub"
DESCRIPTION = "Installs a systemd oneshot service that applies the required \
               Ethernet ethtool latency settings before NetworkManager configures the link, \
               and a dedicated static DYNAMIXEL Hub connection profile."

HOMEPAGE = "https://github.com/ROBOTIS-GIT/cyclo_os"
BUGTRACKER = "https://github.com/ROBOTIS-GIT/cyclo_os/issues"
SECTION = "net"
LICENSE = "Apache-2.0"
# nooelint: oelint.var.licenseremotefile
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

COMPATIBLE_MACHINE = "(tegra)"

DYNAMIXEL_HUB_INTERFACE ?= "eth0"

SRC_URI = "file://dynamixel-hub-ethernet.nmconnection \
           file://20-dynamixel-hub-ethernet.conf \
           file://dynamixel-hub-ethernet-tuning.service \
           file://dynamixel-hub-ethernet-tuning.sh"

S = "${UNPACKDIR}"

PACKAGE_ARCH = "${MACHINE_ARCH}"

inherit systemd

do_configure[noexec] = "1"
do_compile[noexec] = "1"

do_install() {
    install -d ${D}${libexecdir}
    install -m 0755 ${UNPACKDIR}/dynamixel-hub-ethernet-tuning.sh \
        ${D}${libexecdir}/dynamixel-hub-ethernet-tuning.sh

    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${UNPACKDIR}/dynamixel-hub-ethernet-tuning.service \
        ${D}${systemd_system_unitdir}/dynamixel-hub-ethernet-tuning.service

    # Vendor profiles are read even when the writable keyfile path is /data.
    install -d ${D}${nonarch_libdir}/NetworkManager/system-connections
    install -m 0600 ${UNPACKDIR}/dynamixel-hub-ethernet.nmconnection \
        ${D}${nonarch_libdir}/NetworkManager/system-connections/dynamixel-hub-ethernet.nmconnection
    install -d ${D}${sysconfdir}/NetworkManager/conf.d
    install -m 0644 ${UNPACKDIR}/20-dynamixel-hub-ethernet.conf \
        ${D}${sysconfdir}/NetworkManager/conf.d/20-dynamixel-hub-ethernet.conf

    sed -i 's/@DYNAMIXEL_HUB_INTERFACE@/${DYNAMIXEL_HUB_INTERFACE}/g' \
        ${D}${systemd_system_unitdir}/dynamixel-hub-ethernet-tuning.service \
        ${D}${nonarch_libdir}/NetworkManager/system-connections/dynamixel-hub-ethernet.nmconnection \
        ${D}${sysconfdir}/NetworkManager/conf.d/20-dynamixel-hub-ethernet.conf
}

FILES:${PN} += "${libexecdir}/dynamixel-hub-ethernet-tuning.sh \
                ${systemd_system_unitdir}/dynamixel-hub-ethernet-tuning.service \
                ${nonarch_libdir}/NetworkManager/system-connections/dynamixel-hub-ethernet.nmconnection \
                ${sysconfdir}/NetworkManager/conf.d/20-dynamixel-hub-ethernet.conf"

RDEPENDS:${PN} = "ethtool iproute2 networkmanager-daemon"

SYSTEMD_SERVICE:${PN} = "dynamixel-hub-ethernet-tuning.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"
