# Install the Xsession script required by our X11 desktop.
EXTRA_OEMESON += "-Dgdm-xsession=true"

FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI:append:tegra234 = " file://10-tegra-x11.conf"

# mutter can't composite WebKitGTK's Wayland buffers on NVIDIA. Force X11.
do_install:append:tegra234() {
    install -d ${D}${systemd_system_unitdir}/gdm.service.d
    install -m 0644 ${UNPACKDIR}/10-tegra-x11.conf \
        ${D}${systemd_system_unitdir}/gdm.service.d/10-tegra-x11.conf
}
