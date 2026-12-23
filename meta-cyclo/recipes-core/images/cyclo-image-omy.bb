# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
# Image composition; included packages carry their own CVE product identities.
require cyclo-image-common.inc

SUMMARY = "Cyclo OS image for OMY"
DESCRIPTION = "Cyclo OS image for OMY."

IMAGE_INSTALL:append = " \
    omy-power-control \
    omy-udev-rules \
"
