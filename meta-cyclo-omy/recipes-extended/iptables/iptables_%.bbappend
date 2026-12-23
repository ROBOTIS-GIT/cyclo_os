# Use the nftables backend for Docker's IPv4 and IPv6 iptables commands.
PACKAGECONFIG:append:raspberrypi5 = " libnftnl"

do_install:append:raspberrypi5() {
    for tool in ip6tables ip6tables-save ip6tables-restore; do
        ln -sf ${sbindir}/xtables-nft-multi ${D}${sbindir}/$tool
    done
}
