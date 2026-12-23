#!/bin/sh
set -eu

if ! command -v kas-container >/dev/null 2>&1; then
    echo 'Install kas 5.5 first: pipx install kas==5.5' >&2
    exit 1
fi

if [ "$(kas-container --version)" != 'kas-container 5.5' ]; then
    echo 'This repository requires kas-container 5.5.' >&2
    exit 1
fi

export KAS_CONTAINER_IMAGE='ghcr.io/siemens/kas/kas:5.5-debian-bookworm@sha256:36da90e9437c53115d2d0d474e598d3e08b022ef4520c91a620c256fdbf2ce0e'

exec kas-container "$@"
