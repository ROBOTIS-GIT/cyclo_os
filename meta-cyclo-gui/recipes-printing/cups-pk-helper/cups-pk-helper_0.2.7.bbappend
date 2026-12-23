# Use the upstream GitLab mirror.
# This URL is removed, not fetched; no tarball checksum is needed here.
# nooelint: oelint.vars.srcurichecksum
SRC_URI:remove = "https://www.freedesktop.org/software/cups-pk-helper/releases/cups-pk-helper-${PV}.tar.xz"
# The removed tarball is not a second source domain.
# nooelint: oelint.vars.srcuridomains
SRC_URI:prepend = "git://gitlab.freedesktop.org/cups-pk-helper/cups-pk-helper.git;protocol=https;branch=master "

# Pin the Git source that replaces the release tarball.
# nooelint: oelint.append.protvars.SRCREV
SRCREV = "cd8d6422959985bde867f1d57aa55b1f6592e8ed"
