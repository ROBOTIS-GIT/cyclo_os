FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# Upstream ships "%wheel ALL=(ALL:ALL) ALL" commented out; enable via sudoers.d.
SRC_URI += "file://cyclo-os-sudo-group"

do_install:append() {
    install -d ${D}${sysconfdir}/sudoers.d
    install -m 0440 ${UNPACKDIR}/cyclo-os-sudo-group ${D}${sysconfdir}/sudoers.d/cyclo-os-sudo-group
}
