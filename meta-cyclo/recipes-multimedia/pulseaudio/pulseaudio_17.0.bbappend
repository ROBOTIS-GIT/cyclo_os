# Use the upstream GitLab mirror.
# This URL is removed, not fetched; no tarball checksum is needed here.
# nooelint: oelint.vars.srcurichecksum
SRC_URI:remove = "http://www.freedesktop.org/software/pulseaudio/releases/${BP}.tar.xz"
# The removed tarball is not a second source domain.
# nooelint: oelint.vars.srcuridomains
SRC_URI:prepend = "git://gitlab.freedesktop.org/pulseaudio/pulseaudio.git;protocol=https;branch=master "

# Pin the Git source that replaces the release tarball.
# nooelint: oelint.append.protvars.SRCREV
SRCREV = "1f020889c9aa44ea0f63d7222e8c2b62c3f45f68"
