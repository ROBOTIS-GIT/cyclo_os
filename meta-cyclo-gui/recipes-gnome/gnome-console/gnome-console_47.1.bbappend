FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# Initialize AdwStyleManager after GTK.
# nooelint: oelint.file.patchsignedoff
SRC_URI += "\
    file://0001-application-delay-AdwStyleManager-until-startup.patch \
    file://0002-shared-closures.patch \
    file://0003-settings-resolve-theme.patch \
    file://0004-terminal-resolve-theme.patch \
    file://0005-settings-drop-resolved-theme.patch \
"
