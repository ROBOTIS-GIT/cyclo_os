#!/bin/sh
# /usr/bin/set-wifi-country.sh

get_global_country() {
    /usr/sbin/iw reg get | awk '
        /^global$/ {
            getline
            sub(/:$/, "", $2)
            print $2
            exit
        }
    '
}

country=$(tr -d '[:space:]' 2>/dev/null < /data/config/wifi_country)

case "$country" in
    "")
        echo "WiFi country not configured; keeping default regulatory domain"
        exit 0
        ;;
    00|[A-Z][A-Z])
        ;;
    *)
        echo "Invalid WiFi country code '$country'" >&2
        exit 1
        ;;
esac

modprobe -q cfg80211 || true
/usr/sbin/iw reg set "$country" || exit 1

# iw only queues the request; wait up to five seconds for the global domain.
for attempt in 0 1 2 3 4 5; do
    observed=$(get_global_country)
    if [ "$observed" = "$country" ]; then
        echo "WiFi regulatory country set to $country"
        exit 0
    fi

    if [ "$attempt" -lt 5 ]; then
        sleep 1
    fi
done

echo "Timed out setting WiFi regulatory country: requested=$country observed=${observed:-unknown}" >&2
exit 1
