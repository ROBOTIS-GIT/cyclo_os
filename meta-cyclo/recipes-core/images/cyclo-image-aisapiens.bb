# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
# Image composition; included packages carry their own CVE product identities.
require cyclo-image-common.inc

SUMMARY = "Cyclo OS image for AISapiens"
DESCRIPTION = "Cyclo OS image for AISapiens."

IMAGE_INSTALL:append = " \
    cyclod-policyd \
    dynamixel-hub-ethernet-tuning \
    linux-firmware-ibt-20 \
    linux-firmware-iwlwifi-misc \
    linux-firmware-rtl8822 \
    linux-firmware-rtl8852 \
    tegra-firmware-rtl8822 \
    tegra-firmware-rtl8852 \
"
