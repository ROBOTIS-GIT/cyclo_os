# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
# Installs a service unit; jetson_clocks is supplied by a separate recipe.
SUMMARY = "systemd unit that pins Tegra clocks and fan to max at boot"
DESCRIPTION = "\
    Drops a oneshot systemd service (jetson-clocks.service) that runs \
    /usr/bin/jetson_clocks --fan once after nvpmodel.service has applied the power \
    model. Used to remove DVFS-induced jitter for PREEMPT_RT / cyclictest \
    workloads. The jetson_clocks binary itself is provided by \
    tegra-tools-jetson-clocks (already pulled in via the tegra-tools \
    meta-package); this recipe only ships the unit file and registers it for \
    SYSTEMD_AUTO_ENABLE so the service starts automatically on first boot.\
"

HOMEPAGE = "https://github.com/ROBOTIS-GIT/cyclo_os"
BUGTRACKER = "https://github.com/ROBOTIS-GIT/cyclo_os/issues"
SECTION = "utils"
LICENSE = "Apache-2.0"
# nooelint: oelint.var.licenseremotefile
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

# Restrict to NVIDIA Tegra machines (jetson_clocks is meta-tegra specific).
# Lines us up with l4t-usb-device-mode / u2d2-udev / tegra-nvpmodel which all
# share the same scope.
COMPATIBLE_MACHINE = "(tegra)"

SRC_URI = "file://jetson-clocks.service"

S = "${UNPACKDIR}"

inherit systemd

# Pure file-drop recipe; no source to configure or compile.
do_configure[noexec] = "1"
do_compile[noexec] = "1"

do_install() {
    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${UNPACKDIR}/jetson-clocks.service \
        ${D}${systemd_system_unitdir}/jetson-clocks.service
}

FILES:${PN} += "${systemd_system_unitdir}/jetson-clocks.service"

# jetson_clocks lives in tegra-tools-jetson-clocks. We don't strictly REQUIRE
# it (the unit's ConditionPathExists= would just skip the run if missing),
# but RRECOMMENDS documents the pairing and also drags the binary in for
# images that include this recipe but happen to omit the tegra-tools
# meta-package.
RRECOMMENDS:${PN} = "tegra-tools-jetson-clocks"

# inherit systemd + SYSTEMD_AUTO_ENABLE = "enable" makes Yocto run the
# equivalent of `systemctl preset` against the rootfs at image build time,
# planting /etc/systemd/system/multi-user.target.wants/jetson-clocks.service
# -> /lib/systemd/system/jetson-clocks.service. Result: the unit is active
# from FIRST boot with no manual `systemctl enable` step on the device.
SYSTEMD_SERVICE:${PN} = "jetson-clocks.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"
