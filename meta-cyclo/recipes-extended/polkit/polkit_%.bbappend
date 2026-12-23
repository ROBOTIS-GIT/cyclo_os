FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# Upstream's vendor-dir polkit-1 PAM file references "system-auth", which
# this image doesn't have (it uses Debian-style common-auth fragments).
SRC_URI += "file://polkit-1"

do_install:append() {
    install -d ${D}${sysconfdir}/pam.d
    install -m 0644 ${UNPACKDIR}/polkit-1 ${D}${sysconfdir}/pam.d/polkit-1
}

FILES:${PN} += "${sysconfdir}/pam.d/polkit-1"
