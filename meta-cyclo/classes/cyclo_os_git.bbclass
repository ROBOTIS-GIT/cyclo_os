# Git metadata for this layer, available to every recipe. Resolve it to literal
# values while parsing so changes to HEAD also change dependent task signatures;
# leaving the git calls in inline Python expressions would only hash the
# expressions themselves and could incorrectly reuse stale sstate output.
CYCLO_OS_LAYERDIR ??= ""

def cyclo_os_git_value(d, args):
    import os
    import subprocess

    layerdir = d.getVar("CYCLO_OS_LAYERDIR")
    if not layerdir:
        return "unknown"

    layerdir = os.path.abspath(layerdir)
    try:
        return subprocess.check_output(
            ["git", "-C", layerdir] + args,
            stderr=subprocess.DEVNULL,
            text=True,
        ).strip()
    except Exception:
        return "unknown"

# Preserve explicit release-build overrides, then expand computed defaults now
# so both the configuration hash and dependent task signatures contain values
# rather than inline Python expressions.
CYCLO_OS_GIT_SHA ?= "${@cyclo_os_git_value(d, ['rev-parse', '--short=7', 'HEAD'])}"
CYCLO_OS_GIT_SHA := "${CYCLO_OS_GIT_SHA}"
CYCLO_OS_GIT_SHA[vardepvalue] = "${CYCLO_OS_GIT_SHA}"

CYCLO_OS_HASH ?= "${@cyclo_os_git_value(d, ['rev-parse', 'HEAD'])}"
CYCLO_OS_HASH := "${CYCLO_OS_HASH}"
CYCLO_OS_HASH[vardepvalue] = "${CYCLO_OS_HASH}"

CYCLO_OS_REV ?= "${@cyclo_os_git_value(d, ['describe', '--tags', '--always', '--dirty'])}"
CYCLO_OS_REV := "${CYCLO_OS_REV}"
CYCLO_OS_REV[vardepvalue] = "${CYCLO_OS_REV}"
