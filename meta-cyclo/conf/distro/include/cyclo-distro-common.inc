DISTRO_NAME = "Cyclo OS"
DISTRO_CODENAME = "wrynose"
MAINTAINER = "Youngho Cho <cyh@robotis.com>"
CYCLO_OS_PRODUCT ??= "cyclo-os"
DISTRO_VERSION = "0.3.5"

INHERIT += "cyclo_os_git"
INHERIT:remove = "create-spdx"

PACKAGE_CLASSES = "package_ipk"
INIT_MANAGER = "systemd"
DEFAULT_TIMEZONE ?= "UTC"
FILESYSTEM_PERMS_TABLES:remove = "files/fs-perms-volatile-log.txt"

DISTRO_FEATURES:append = " pam pni-names virtualization"

DISTRO_FEATURES_OPTED_OUT:append = " multiarch ptest"

# Exclude AVC, HEVC and AAC until patent licensing for image distribution is resolved.
# Use :remove because the Tegra demo layer unconditionally appends FAAD.
PACKAGECONFIG:remove:pn-gstreamer1.0-plugins-bad = "faac faad fdkaac libde265 openh264 uvch264 voaacenc x265"
PACKAGECONFIG:remove:pn-gstreamer1.0-plugins-ugly = "x264"

SANITY_TESTED_DISTROS ?= "ubuntu-22.04 \n debian-12"

BB_SIGNATURE_HANDLER ?= "OEEquivHash"
BB_HASHSERVE ??= "auto"

TARGET_VENDOR = "-cyclo"
SDK_VENDOR = "-cyclosdk"
SDK_VERSION = "${DISTRO_VERSION}"
