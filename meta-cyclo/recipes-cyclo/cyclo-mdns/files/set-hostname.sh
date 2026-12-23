#!/bin/sh
# /usr/bin/set-hostname.sh

HOSTNAME_PREFIX=""

if [ -r /etc/default/cyclo-mdns ]; then
    # shellcheck source=/dev/null
    . /etc/default/cyclo-mdns
fi

# Read the serial number
serial=$(cat /data/config/serial_number 2>/dev/null)

if [ -n "$serial" ]; then
    new_hostname="${HOSTNAME_PREFIX}${serial}"

    # Set hostname immediately
    hostname "$new_hostname"

    # Use hostnamectl if available for a persistent change
    if command -v hostnamectl >/dev/null 2>&1; then
        hostnamectl set-hostname "$new_hostname"
    fi

    # Update /etc/hosts if necessary
    sed -i "s/127\.0\.1\.1\s\+.*/127.0.1.1   $new_hostname/" /etc/hosts

    echo "Hostname set to $new_hostname"
else
    echo "Serial number not found; hostname unchanged"
fi
