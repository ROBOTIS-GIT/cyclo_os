FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# Same gap as pipewire: the user-session unit isn't auto-enabled.
pkg_postinst_ontarget:${PN}[doc] = "Enable the WirePlumber service for all users."
pkg_postinst_ontarget:${PN}() {
    systemctl --global enable wireplumber.service
}

SRC_URI += "file://52-disable-bluez-midi.conf"
SRC_URI:append:tegra234 = " file://51-prefer-hdmi-audio.conf"

do_install:append:tegra234() {
    install -d ${D}${datadir}/wireplumber/wireplumber.conf.d
    install -m 0644 ${UNPACKDIR}/51-prefer-hdmi-audio.conf \
        ${D}${datadir}/wireplumber/wireplumber.conf.d/51-prefer-hdmi-audio.conf
}

do_install:append() {
    install -d ${D}${datadir}/wireplumber/wireplumber.conf.d
    install -m 0644 ${UNPACKDIR}/52-disable-bluez-midi.conf \
        ${D}${datadir}/wireplumber/wireplumber.conf.d/52-disable-bluez-midi.conf
}

FILES:${PN} += "${datadir}/wireplumber/wireplumber.conf.d/52-disable-bluez-midi.conf"
FILES:${PN}:append:tegra234 = " ${datadir}/wireplumber/wireplumber.conf.d/51-prefer-hdmi-audio.conf"
