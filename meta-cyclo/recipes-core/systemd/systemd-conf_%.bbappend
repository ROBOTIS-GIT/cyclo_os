FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
SRC_URI:append = " file://79-networkmanager.network"

# General Ethernet belongs to NetworkManager. Keep the explicit USB gadget
# networkd rules supplied by l4t-usb-device-mode.
PACKAGECONFIG:remove = "dhcp-ethernet"

do_install:append() {
    install -D -m 0644 ${UNPACKDIR}/79-networkmanager.network \
        ${D}${systemd_unitdir}/network/79-networkmanager.network
}
