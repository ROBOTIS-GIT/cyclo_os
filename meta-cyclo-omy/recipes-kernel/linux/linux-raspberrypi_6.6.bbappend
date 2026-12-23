FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# Match the deployed OMY kernel and its PREEMPT_RT patch.
LINUX_VERSION:raspberrypi5 = "6.6.63"
SRCREV_machine:raspberrypi5 = "e442e5c1ab6bff5b5460b4fc949beb72aaf77970"
SRCREV_meta:raspberrypi5 = "52ff0d75713ce61962b325a2090bd55e216f0cf3"

SRC_URI:append:raspberrypi5 = " file://uart-speed-overlay.dts"

do_patch:append:raspberrypi5() {
    install -m 0644 ${UNPACKDIR}/uart-speed-overlay.dts ${S}/arch/arm/boot/dts/overlays/
}
#SRC_URI:append:raspberrypi5 = " file://dxl-uart-overlay.dts;subdir=git/arch/${ARCH}/boot/dts/overlays"

SRC_URI:append:raspberrypi5 = " file://Makefile.patch"

# SRC_URI:append:raspberrypi5 = " file://patch-6.6.22-rt27.patch"
SRC_URI:append:raspberrypi5 = " file://patch-6.6.63-rt47-rc2.patch"

SRC_URI:append:raspberrypi5 = " file://rt.cfg"
SRC_URI:append:raspberrypi5 = " file://docker-config.cfg"

SRC_URI:append:raspberrypi5 = " file://dma.patch"
SRC_URI:append:raspberrypi5 = " file://0001-libbpf-preserve-const-in-resolve-full-path.patch"
# SRC_URI:append:raspberrypi5 = " file://pl011.patch"
# SRC_URI:append:raspberrypi5 = " file://1117.patch"
# SRC_URI:append:raspberrypi5 = " file://amba_rt.patch"

# SRC_URI:append:raspberrypi5 = " file://raspberrypi5-kprobes.cfg"

PACKAGE_ARCH = "${MACHINE_ARCH}"

# Copy auto.conf so out-of-tree modules (e.g. dxl-uart) can build with O=${STAGING_KERNEL_BUILDDIR}
#do_shared_workdir:append:raspberrypi5() {
#    if [ -e include/config/auto.conf ]; then
#        cp include/config/auto.conf ${STAGING_KERNEL_BUILDDIR}/include/config/
#    fi
#}
