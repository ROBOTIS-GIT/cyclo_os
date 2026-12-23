#!/bin/sh
set -u

iface="${1:-eth0}"

log() {
    echo "dynamixel-hub-ethernet-tuning: $*"
}

try() {
    desc="$1"
    shift

    if "$@"; then
        log "applied: ${desc}"
    else
        rc="$?"
        log "skipped: ${desc} (exit ${rc})"
    fi
}

# On the K1 onboard RTL8168H, MSI-X can leave completed RX/TX descriptors
# unserviced until the TX watchdog resets the link. Select level-triggered
# INTx before NetworkManager starts; msi_bus takes effect at driver probe.
is_hat() {
    [ "${iface}" = enP8p1s0 ] || return 1
    netdev="/sys/class/net/${iface}/device"
    dev=$(readlink -f "${netdev}") || return 1
    slot=${dev##*/}
    [ "${slot}" = 0008:01:00.0 ] || return 1
    driver=$(readlink -f "${dev}/driver") || return 1
    [ "${driver##*/}" = r8168 ] || return 1
    [ "$(cat "${dev}/vendor")" = 0x10ec ] &&
        [ "$(cat "${dev}/device")" = 0x8168 ] &&
        [ "$(cat "${dev}/revision")" = 0x15 ]
}

hat_irq_mode() {
    if [ -d "${dev}/msi_irqs" ]; then
        set -- "${dev}"/msi_irqs/*
        cat "$1"  # All vectors share the same mode (msi or msix).
    else
        echo intx
    fi
}

# Both INTx setup and rollback must reopen the link and verify the IRQ mode.
bind_hat() {
    printf '%s\n' "${slot}" > "${driver}/bind" || return 1
    for _ in 1 2 3 4 5; do
        [ "$(readlink -f "${netdev}")" = "${dev}" ] && break
        sleep 1
    done
    [ "$(readlink -f "${netdev}")" = "${dev}" ] &&
        open_link &&
        [ "$(cat "${dev}/msi_bus")" = "$1" ] &&
        [ "$(hat_irq_mode)" = "$2" ]
}

configure_hat_irq() (
    read -r previous < "${dev}/msi_bus" || return 1
    previous_mode=$(hat_irq_mode) || return 1
    if [ "${previous}" = 0 ] && [ "${previous_mode}" = intx ]; then
        open_link
    elif ! printf '%s\n' "${slot}" > "${driver}/unbind"; then
        log "could not unbind ${slot}; keeping msi_bus=${previous}"
        open_link
    elif printf '0\n' > "${dev}/msi_bus" && bind_hat 0 intx; then
        log "selected INTx on ${iface} (${slot})"
    else
        log "INTx setup failed on ${slot}; restoring ${previous_mode}"
        if [ -L "${dev}/driver" ]; then
            printf '%s\n' "${slot}" > "${driver}/unbind" || return 1
        fi
        printf '%s\n' "${previous}" > "${dev}/msi_bus" ||
            log "could not write msi_bus=${previous}; attempting rebind anyway"
        if ! bind_hat "${previous}" "${previous_mode}"; then
            log "failed to restore ${previous_mode} on ${slot}"
            return 1
        fi
    fi
)

# Let NAPI collect a trailing RX descriptor without waiting for unrelated TX.
# This was measured on the K1 HAT link with the vendor r8168 driver.
configure_napi() (
    netdev="/sys/class/net/${iface}"
    driver=$(readlink "${netdev}/device/driver") || return 0
    [ "${driver##*/}" = r8168 ] || return 0

    timeout="${netdev}/gro_flush_timeout"
    defer="${netdev}/napi_defer_hard_irqs"
    if [ ! -w "${timeout}" ] || [ ! -w "${defer}" ]; then
        log "NAPI repoll controls unavailable on ${iface}"
        return 0
    fi
    read -r old_timeout < "${timeout}" || return 1
    printf '%s\n' 50000 > "${timeout}" || return 1
    if ! printf '%s\n' 2 > "${defer}"; then
        printf '%s\n' "${old_timeout}" > "${timeout}"
        return 1
    fi
    log "applied 50 us NAPI repoll and 2 deferred empty polls on ${iface}"
)

open_link() (
    try "bring ${iface} down for deterministic reconfiguration" \
        ip link set dev "${iface}" down

    try "disable Energy Efficient Ethernet" \
        ethtool --set-eee "${iface}" eee off

    try "disable packet batching offloads" \
        ethtool -K "${iface}" gro off gso off tso off lro off

    try "reduce RX/TX ring depth to 64 packets" \
        ethtool -G "${iface}" rx 64 tx 64

    try "disable interrupt coalescing" \
        ethtool -C "${iface}" rx-usecs 0 rx-frames 0 tx-usecs 0 tx-frames 0

    # rtl8168_open requests the IRQ. Check IFF_UP, independent of carrier.
    ip link set dev "${iface}" up || return 1
    read -r flags < "/sys/class/net/${iface}/flags" || return 1
    [ "$((flags & 1))" -eq 1 ]
)

if [ ! -d "/sys/class/net/${iface}" ]; then
    log "${iface} does not exist"
    exit 0
fi

if ! is_hat; then
    try "bring ${iface} up" open_link
elif ! configure_hat_irq; then
    log "could not prepare the HAT interface ${iface}"
    exit 1
fi

configure_napi || log "could not configure NAPI repoll on ${iface}"

exit 0
