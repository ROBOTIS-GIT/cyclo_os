# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
# NVD lookup on 2026-11-02 found no verified product mapping; retain BPN.
SUMMARY = "ROS 2 MCAP writer for rmw_zenoh"
DESCRIPTION = "Records ROS 2 topics transported by rmw_zenoh into rosbag-compatible MCAP files."
HOMEPAGE = "https://github.com/ZettaScaleLabs/rmw-zenoh-mcap-writer"
BUGTRACKER = "https://github.com/ZettaScaleLabs/rmw-zenoh-mcap-writer/issues"
SECTION = "utils"
LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://LICENSE;md5=5335066555b14d832335aa4660d6c376"

# The patch submitted in upstream PR #7 has no Signed-off-by trailer.
# nooelint: oelint.file.patchsignedoff
SRC_URI = "git://github.com/ZettaScaleLabs/rmw-zenoh-mcap-writer.git;protocol=https;branch=main \
           file://rmw-zenoh-mcap-writer.service \
           file://rmw-zenoh-mcap-writer.default \
           file://0001-Support-the-QoS-depth-omitted-by-rmw_zenoh.patch"
SRCREV = "2a324eb8a2f0cddc01fe52f504f78b4c44b36d90"

require ${BPN}-crates.inc

inherit cargo cargo-update-recipe-crates features_check pkgconfig systemd

REQUIRED_DISTRO_FEATURES = "systemd"

CARGO_BUILD_FLAGS += "--bin rmw-zenoh-mcap-writer"

SYSTEMD_SERVICE:${PN} = "rmw-zenoh-mcap-writer.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

RDEPENDS:${PN} += "coreutils curl systemd"

do_install() {
    install -d ${D}${bindir}
    install -m 0755 \
        ${B}/target/${CARGO_TARGET_SUBDIR}/rmw-zenoh-mcap-writer \
        ${D}${bindir}/rmw-zenoh-mcap-writer

    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${UNPACKDIR}/rmw-zenoh-mcap-writer.service \
        ${D}${systemd_system_unitdir}/rmw-zenoh-mcap-writer.service

    install -d ${D}${sysconfdir}/default
    install -m 0644 ${UNPACKDIR}/rmw-zenoh-mcap-writer.default \
        ${D}${sysconfdir}/default/rmw-zenoh-mcap-writer
}

CONFFILES:${PN} += "${sysconfdir}/default/rmw-zenoh-mcap-writer"
