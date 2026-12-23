FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI += "\
    file://issue \
    file://cyclo-os-motd.sh \
    file://cyclo-os-prompt.sh \
    file://root-bashrc \
"

do_install:append() {
    install -m 0644 ${UNPACKDIR}/issue ${D}${sysconfdir}/issue
    install -m 0644 /dev/null ${D}${sysconfdir}/motd
    install -d ${D}${sysconfdir}/profile.d
    install -m 0644 ${UNPACKDIR}/cyclo-os-motd.sh ${D}${sysconfdir}/profile.d/cyclo-os-motd.sh
    install -m 0644 ${UNPACKDIR}/cyclo-os-prompt.sh ${D}${sysconfdir}/profile.d/cyclo-os-prompt.sh

    # Root does not inherit /etc/skel through useradd.
    install -d ${D}/root
    for bashrc in "${D}/root/.bashrc" "${D}${sysconfdir}/skel/.bashrc"; do
        {
            printf '\n'
            cat "${UNPACKDIR}/root-bashrc"
        } >> "$bashrc"
    done
}

FILES:${PN}:append = " \
    ${sysconfdir}/profile.d/cyclo-os-motd.sh \
    ${sysconfdir}/profile.d/cyclo-os-prompt.sh \
    /root/.bashrc \
"
