FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# Without this, page content renders blank on Tegra (see the conf file).
SRC_URI:append:tegra234 = " file://webkitgtk-nvidia-dmabuf.conf"

do_install:append:tegra234() {
    install -d ${D}${sysconfdir}/environment.d
    install -m 0644 ${UNPACKDIR}/webkitgtk-nvidia-dmabuf.conf ${D}${sysconfdir}/environment.d/50-webkitgtk-nvidia-dmabuf.conf
}

FILES:${PN}:append:tegra234 = " ${sysconfdir}/environment.d/50-webkitgtk-nvidia-dmabuf.conf"
