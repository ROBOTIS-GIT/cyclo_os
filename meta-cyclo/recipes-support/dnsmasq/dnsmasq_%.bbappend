# Keep only the binary NetworkManager uses for shared WiFi.
SYSTEMD_SERVICE:${PN} = ""

do_install:append() {
    rm -f ${D}${systemd_system_unitdir}/dnsmasq.service
    rm -f ${D}${sysconfdir}/init.d/dnsmasq
    rm -f ${D}${sysconfdir}/systemd/resolved.conf.d/dnsmasq-resolved.conf
    rmdir ${D}${systemd_system_unitdir}
    rmdir ${D}${nonarch_libdir}/systemd
    rmdir ${D}${nonarch_libdir}
}
