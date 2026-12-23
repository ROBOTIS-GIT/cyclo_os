# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
# NVD lookup on 2026-11-02 found no verified product mapping; retain BPN.
SUMMARY = "Cyclo device daemons and local control CLI"
DESCRIPTION = "Builds cyclod, cycloctl, and cyclod-policyd for Cyclo OS WiFi \
               provisioning, policy management, and service control."
HOMEPAGE = "https://github.com/ROBOTIS-GIT/cyclo_connect"
BUGTRACKER = "https://github.com/ROBOTIS-GIT/cyclo_connect/issues"
SECTION = "utils"
LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://LICENSE;md5=86d3f3a95c324c9479bd8986968f4327"

DEPENDS += "dbus"

# Private GitHub repo: build environments should provide read-only SSH auth
# via a deploy key or ssh-agent. Do not embed tokens or keys in the recipe.
SRC_URI = "git://git@github.com/ROBOTIS-GIT/cyclo_connect.git;protocol=ssh;nobranch=1 \
           file://cyclod.service \
           file://cyclod-policyd.path \
           file://cyclod-policyd.service \
           file://bluetooth-experimental.conf"
SRCREV = "${CYCLO_DAEMON_SRCREV}"

# Product images must pin this to a real 40-character commit SHA.
CYCLO_DAEMON_SRCREV ?= "bbd4b9ad9e0264e551208f54f012b056a4da75e4"

require ${BPN}-crates.inc

inherit cargo cargo-update-recipe-crates features_check pkgconfig systemd

REQUIRED_DISTRO_FEATURES = "systemd"

# Build only the on-device daemons and internal CLI. Do not install the external
# BLE client binary unless the product explicitly needs on-device BLE tooling.
CARGO_BUILD_FLAGS += "--bin cyclod --bin cycloctl --bin cyclod-policyd"

PACKAGES =+ "cyclod-policyd"

SYSTEMD_PACKAGES = "${PN} cyclod-policyd"
SYSTEMD_SERVICE:${PN} = "cyclod.service"
SYSTEMD_SERVICE:cyclod-policyd = "cyclod-policyd.path"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"
SYSTEMD_AUTO_ENABLE:cyclod-policyd = "enable"

do_install() {
    install -d ${D}${bindir}
    install -m 0755 ${B}/target/${CARGO_TARGET_SUBDIR}/cyclod ${D}${bindir}/cyclod
    install -m 0755 ${B}/target/${CARGO_TARGET_SUBDIR}/cycloctl ${D}${bindir}/cycloctl
    install -m 0755 ${B}/target/${CARGO_TARGET_SUBDIR}/cyclod-policyd \
        ${D}${bindir}/cyclod-policyd

    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${UNPACKDIR}/cyclod.service \
        ${D}${systemd_system_unitdir}/cyclod.service
    install -m 0644 ${UNPACKDIR}/cyclod-policyd.path \
        ${D}${systemd_system_unitdir}/cyclod-policyd.path
    install -m 0644 ${UNPACKDIR}/cyclod-policyd.service \
        ${D}${systemd_system_unitdir}/cyclod-policyd.service

    install -d ${D}${systemd_system_unitdir}/bluetooth.service.d
    install -m 0644 ${UNPACKDIR}/bluetooth-experimental.conf \
        ${D}${systemd_system_unitdir}/bluetooth.service.d/experimental.conf
}

FILES:${PN} += "${systemd_system_unitdir}/bluetooth.service.d"
FILES:cyclod-policyd += "${bindir}/cyclod-policyd \
                         ${systemd_system_unitdir}/cyclod-policyd.path \
                         ${systemd_system_unitdir}/cyclod-policyd.service"

# cyclod drives NetworkManager over D-Bus (see features/wifi/network_manager.rs);
# it no longer execs hostapd/wpa_supplicant or writes their config directly.
RDEPENDS:${PN} += "\
    bluez5 \
    iproute2 \
    networkmanager-daemon \
    networkmanager-wifi \
    rmw-zenoh-mcap-writer \
    systemd \
    wpa-supplicant \
"
