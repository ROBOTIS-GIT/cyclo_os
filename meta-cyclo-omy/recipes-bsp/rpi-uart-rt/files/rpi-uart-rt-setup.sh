#!/bin/sh
set -eu

set_governors() {
    for governor in /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; do
        [ -e "${governor}" ] || continue
        printf '%s\n' performance > "${governor}" 2>/dev/null || true
    done
}

disable_irqbalance() {
    if ! command -v systemctl >/dev/null 2>&1; then
        return 0
    fi

    systemctl stop irqbalance.service 2>/dev/null || true
    systemctl mask irqbalance.service 2>/dev/null || true
}

disable_rps_xps() {
    for mask in /sys/class/net/*/queues/*/rps_cpus /sys/class/net/*/queues/*/xps_cpus; do
        [ -e "${mask}" ] || continue
        printf '%s\n' 0 > "${mask}" 2>/dev/null || true
    done
}

configure_ethtool() {
    if ! command -v ethtool >/dev/null 2>&1; then
        return 0
    fi

    for netdev in /sys/class/net/*; do
        [ -d "${netdev}" ] || continue

        iface=${netdev##*/}
        [ "${iface}" = "lo" ] && continue
        [ -d "${netdev}/device" ] || continue

        ethtool -C "${iface}" rx-usecs 0 tx-usecs 0 adaptive-rx off adaptive-tx off 2>/dev/null || true
        ethtool -K "${iface}" gro off lro off gso off tso off 2>/dev/null || true
    done
}

main() {
    set_governors
    disable_irqbalance
    disable_rps_xps
    configure_ethtool
}

main "$@"
