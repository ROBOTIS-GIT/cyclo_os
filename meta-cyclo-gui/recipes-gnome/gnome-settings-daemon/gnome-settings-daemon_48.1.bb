# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
# NVD lookup on 2026-11-02 found no verified product mapping; retain BPN.
# CVE-2024-38394 has no NVD CPE mapping; applicability needs separate review.
SUMMARY = "GNOME settings daemon"
DESCRIPTION = "Background services for GNOME settings."
HOMEPAGE = "https://gitlab.gnome.org/GNOME/gnome-settings-daemon"
BUGTRACKER = "https://gitlab.gnome.org/GNOME/gnome-settings-daemon/-/work_items"
SECTION = "x11/gnome"
LICENSE = "LGPL-2.0-only"
LIC_FILES_CHKSUM = "file://COPYING;md5=59530bdf33659b29e73d4adb9f9f6552"

DEPENDS = "\
    alsa-lib \
    colord \
    gcr \
    geoclue \
    geocode-glib \
    gnome-desktop \
    gtk+3 \
    lcms \
    libcanberra \
    libgweather4 \
    libnotify \
    libwacom \
    libx11 \
    libxfixes \
    modemmanager \
    networkmanager \
    upower \
"

inherit gnomebase gsettings gobject-introspection gettext features_check upstream-version-is-even

# all these are mandatory
REQUIRED_DISTRO_FEATURES = "alsa polkit pulseaudio systemd gobject-introspection-data"
GIR_MESON_OPTION = ""

# The patch imported from meta-openembedded has no Signed-off-by trailer.
# nooelint: oelint.file.patchsignedoff
SRC_URI += "file://0001-gsd-smartcard-enum-types.c.in-fix-reproducibility-is.patch"
SRC_URI[archive.sha256sum] = "3860a2ea214dcbcb6600ae7a1e3358a5389215087bc3e4a47cee3f87baee062e"

PACKAGECONFIG ??= "\
    ${@bb.utils.filter('DISTRO_FEATURES', 'systemd wayland', d)} \
    gudev \
    smartcard \
    cups \
"
PACKAGECONFIG[cups] = "-Dcups=true,-Dcups=false,cups"
PACKAGECONFIG[gudev] = "-Dgudev=true,-Dgudev=false,libgudev"
PACKAGECONFIG[smartcard] = "-Dsmartcard=true,-Dsmartcard=false,gcr"
PACKAGECONFIG[wayland] = "-Dwayland=true,-Dwayland=false"
PACKAGECONFIG[systemd] = "-Dsystemd=true,-Dsystemd=false,systemd"

def gnome_verdir(v):
   return oe.utils.trim_version(v, 1)

FILES:${PN} += "\
    ${systemd_user_unitdir} \
    ${libdir}/gnome-settings-daemon-${@gnome_verdir("${PV}")}/libgsd.so \
"
