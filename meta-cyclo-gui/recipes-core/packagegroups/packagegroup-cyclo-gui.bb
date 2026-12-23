SUMMARY = "Cyclo desktop GUI packages"
DESCRIPTION = "GNOME desktop and audio packages for Cyclo OS."
BUGTRACKER = "https://github.com/ROBOTIS-GIT/cyclo_os/issues"
SECTION = "base"

PACKAGE_ARCH = "${MACHINE_ARCH}"

inherit packagegroup features_check

REQUIRED_DISTRO_FEATURES = "cyclo-gui"

RDEPENDS:${PN} = "\
    ${XSERVER} \
    cheese \
    cyclo-os-gsettings \
    epiphany \
    gdm \
    gnome-console \
    gnome-keyring \
    gnome-shell \
    gvfs \
    mpv \
    nautilus \
    pipewire \
    pipewire-pulse \
    rtkit \
    source-han-sans-cn-fonts \
    source-han-sans-jp-fonts \
    source-han-sans-kr-fonts \
    source-han-sans-tw-fonts \
    wireplumber \
    xhost \
    xkeyboard-config \
    xwayland \
"
