# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
# The default BPN matches the product in NVD's gnome:gnome-session CPE.
SUMMARY = "GNOME session"
DESCRIPTION = "GNOME desktop session management."
HOMEPAGE = "https://gitlab.gnome.org/GNOME/gnome-session"
BUGTRACKER = "https://gitlab.gnome.org/GNOME/gnome-session/-/work_items"
SECTION = "x11/gnome"
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://COPYING;md5=b234ee4d69f5fce4486a80fdaf4a4263"

DEPENDS = "\
    glib-2.0-native \
    gnome-desktop \
    gtk+3 \
    json-glib \
    libice \
    libsm \
    systemd \
    virtual/libx11 \
    xtrans \
"

inherit gnomebase gettext gsettings upstream-version-is-even features_check

REQUIRED_DISTRO_FEATURES = "polkit systemd pam gobject-introspection-data"

SRC_URI = "https://download.gnome.org/sources/gnome-session/${@oe.utils.trim_version('${PV}', 1)}/gnome-session-${PV}.tar.xz"
SRC_URI[sha256sum] = "dd909fbc5b22cdbdb2fc4df1a47d78d1b5943ccc5e61e6a20a1846246347c417"

PACKAGECONFIG ??= "${@bb.utils.filter('DISTRO_FEATURES', 'x11', d)}"
PACKAGECONFIG[x11] = "-Dx11=true,-Dx11=false"

PACKAGECONFIG[docbook] = "-Ddocbook=true, -Ddocbook=false"
PACKAGECONFIG[man] = "-Dman=true, -Dman=false,xmlto-native libxslt-native"

FILES:${PN} += "\
    ${datadir}/xdg-desktop-portal \
    ${datadir}/xsessions \
    ${datadir}/wayland-sessions \
    ${systemd_user_unitdir} \
"
