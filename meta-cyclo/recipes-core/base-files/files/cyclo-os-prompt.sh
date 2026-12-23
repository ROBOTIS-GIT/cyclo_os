# shellcheck shell=sh
[ -n "${PS1:-}" ] || return 0
[ "${TERM:-dumb}" != "dumb" ] || return 0

if command -v dircolors >/dev/null 2>&1; then
    eval "$(dircolors -b 2>/dev/null)" || true
fi

if ls --color=auto -d / >/dev/null 2>&1; then
    alias ls='ls --color=auto'
    alias ll='ls -alF --color=auto'
else
    alias ll='ls -alF'
fi

if grep --color=auto '' /dev/null >/dev/null 2>&1; then
    alias grep='grep --color=auto'
fi

if [ -n "${BASH_VERSION:-}" ]; then
    esc="$(printf '\033')"
    prompt_reset="\[${esc}[0m\]"
    prompt_path="\[${esc}[1;34m\]"

    if [ "$(id -u)" -eq 0 ]; then
        prompt_user="\[${esc}[1;31m\]"
    else
        prompt_user="\[${esc}[1;32m\]"
    fi

    PS1="${prompt_user}\u@\h${prompt_reset}:${prompt_path}\w${prompt_reset}\\$ "

    unset esc prompt_reset prompt_user prompt_path
fi
