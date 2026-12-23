# nooelint: oelint.var.suggestedvar.CVE_PRODUCT
# NVD lookup on 2026-11-02 found no verified product mapping; retain BPN.
SUMMARY = "Low-latency PL011 UART driver for Dynamixel communication"
DESCRIPTION = "Bypasses the Linux TTY layer, providing a minimal character device \
               (/dev/dxlN) with direct PL011 register access, IRQ-driven ring buffer, \
               and sub-100us RX latency. Designed for Raspberry Pi 5 (RP1 PL011 UARTs) \
               at up to 6.25 Mbps."
HOMEPAGE = "https://github.com/ROBOTIS-GIT/cyclo_os"
BUGTRACKER = "https://github.com/ROBOTIS-GIT/cyclo_os/issues"
SECTION = "kernel/modules"
LICENSE = "GPL-2.0-or-later"
LIC_FILES_CHKSUM = "file://dxl-uart.c;beginline=1;endline=12;md5=c6246fdb32dc52ad53f3c9690a738197"

inherit module

SRC_URI = "\
    file://dxl-uart.c \
    file://dxl-uart.h \
    file://Makefile \
"

S = "${UNPACKDIR}"

# The module autoloads so /dev/dxlN appears at boot
KERNEL_MODULE_AUTOLOAD += "dxl-uart"

# Install the shared header for userspace (DynamixelSDK port handler)
do_install:append() {
    install -d ${D}${includedir}
    install -m 0644 ${S}/dxl-uart.h ${D}${includedir}/dxl-uart.h
}

FILES:${PN}-dev += "${includedir}/dxl-uart.h"

RPROVIDES:${PN} += "kernel-module-dxl-uart"

COMPATIBLE_MACHINE = "raspberrypi5"
