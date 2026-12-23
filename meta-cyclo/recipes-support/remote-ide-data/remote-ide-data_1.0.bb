# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
# Installs tmpfiles configuration, not the Cursor or VS Code servers.
SUMMARY = "Relocate remote IDE servers (Cursor / VS Code) onto /data"
DESCRIPTION = "tmpfiles snippet symlinking /root/.cursor-server and \
               /root/.vscode-server to the Mender /data partition, keeping the Remote-SSH \
               server backends off the small rootfs slot."
HOMEPAGE = "https://github.com/ROBOTIS-GIT/cyclo_os"
BUGTRACKER = "https://github.com/ROBOTIS-GIT/cyclo_os/issues"
SECTION = "utils"
LICENSE = "Apache-2.0"
# nooelint: oelint.var.licenseremotefile
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

SRC_URI = "file://remote-ide-data.conf"

S = "${UNPACKDIR}"

do_install() {
    install -d ${D}${nonarch_libdir}/tmpfiles.d
    install -m 0644 ${UNPACKDIR}/remote-ide-data.conf \
        ${D}${nonarch_libdir}/tmpfiles.d/remote-ide-data.conf
}

FILES:${PN} += "${nonarch_libdir}/tmpfiles.d/remote-ide-data.conf"

# systemd-tmpfiles processes the snippet; without systemd this recipe is a no-op.
RDEPENDS:${PN} = "systemd"
