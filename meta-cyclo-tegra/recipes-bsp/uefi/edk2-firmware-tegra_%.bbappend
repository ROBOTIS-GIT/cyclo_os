FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI:append:tegra = " file://boot-menu-timeout.cfg"
