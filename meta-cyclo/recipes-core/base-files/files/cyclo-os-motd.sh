# shellcheck shell=sh
[ -t 1 ] || return 0

if [ "${CYCLO_OS_MOTD:-1}" = "0" ]; then
    return 0
fi

os_release_file="${CYCLO_OS_OS_RELEASE_FILE:-/etc/os-release}"

if [ -r "${os_release_file}" ]; then
    # shellcheck source=/dev/null
    . "${os_release_file}"
fi

os_name="${PRETTY_NAME:-${NAME:-${IMAGE_ID:-cyclo-os}}}"
kernel="$(uname -r 2>/dev/null || echo unknown)"
machine="$(uname -m 2>/dev/null || echo unknown)"

if [ -r /proc/device-tree/model ]; then
    board="$(tr -d '\000' < /proc/device-tree/model 2>/dev/null)"
else
    board="${machine}"
fi

uptime_text="unknown"
if [ -r /proc/uptime ]; then
    uptime_s="$(cut -d. -f1 /proc/uptime 2>/dev/null)"
    if [ -n "${uptime_s}" ]; then
        days=$((uptime_s / 86400))
        hours=$(((uptime_s % 86400) / 3600))
        mins=$(((uptime_s % 3600) / 60))
        if [ "${days}" -gt 0 ]; then
            uptime_text="${days}d ${hours}h ${mins}m"
        elif [ "${hours}" -gt 0 ]; then
            uptime_text="${hours}h ${mins}m"
        else
            uptime_text="${mins}m"
        fi
    fi
fi

if [ "${TERM:-dumb}" = "dumb" ]; then
    reset=""
    cyan=""
    yellow=""
else
    reset="$(printf '\033[0m')"
    cyan="$(printf '\033[1;36m')"
    yellow="$(printf '\033[1;33m')"
fi

info_line() {
    printf "%s%-8s%s %s\n" "${yellow}" "$1:" "${reset}" "$2"
}

print_pair() {
    printf "%s%-40s%s %s\n" "${cyan}" "$1" "${reset}" "$2"
}

printf '%s%s%s\n' "${cyan}" '                   __' "${reset}"
print_pair '  _______  _______/ /___     ____  _____' "${yellow}Links${reset}"
print_pair ' / ___/ / / / ___/ / __ \   / __ \/ ___/' 'Website: https://www.robotis.com/en/'
print_pair '/ /__/ /_/ / /__/ / /_/ /  / /_/ (__  )' 'GitHub:  https://github.com/ROBOTIS-GIT'
print_pair '\___/\__, /\__ /_/\____/   \____/____/' 'Docs:    https://docs.robotis.com/'
printf '%s%s\n' "${cyan}" '    /____/'
printf '%s%s\n\n' '         ROBOTIS C Y C L O - O S' "${reset}"
info_line OS "${os_name}"
info_line Board "${board}"
info_line Kernel "${kernel}"
info_line Uptime "${uptime_text}"
printf '\n'
