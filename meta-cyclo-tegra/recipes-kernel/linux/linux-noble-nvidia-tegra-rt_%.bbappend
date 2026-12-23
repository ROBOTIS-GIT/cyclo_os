FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# Both the in-tree btusb driver and NVIDIA's rtk_btusb driver match the
# Realtek adapter. Register rtk_btusb first so it can use the matching Tegra
# firmware, while keeping btusb available for other Bluetooth adapters.
KERNEL_MODULE_PROBECONF:append:tegra = " btusb"
module_conf_btusb:tegra = "softdep btusb pre: rtk_btusb"

# KERNEL_DEBUG prevents linux-yocto.inc from forcing PAHOLE=false.
KERNEL_DEBUG:tegra = "True"
DEPENDS:append:tegra = " pahole-native"

# Disable power-save and PCIe ASPM on mainline Realtek WiFi drivers
# (rtw88 and rtw89) to avoid latency spikes and preserve full throughput.
KERNEL_MODULE_PROBECONF:append:p3768-0000-p3767-0000 = " rtw88_core rtw88_pci rtw89_core rtw89_pci"
module_conf_rtw88_core:p3768-0000-p3767-0000 = "options rtw88_core disable_lps_deep=1"
module_conf_rtw88_pci:p3768-0000-p3767-0000 = "options rtw88_pci disable_aspm=1"
module_conf_rtw89_core:p3768-0000-p3767-0000 = "options rtw89_core disable_ps_mode=1"
module_conf_rtw89_pci:p3768-0000-p3767-0000 = "options rtw89_pci disable_clkreq=1 disable_aspm_l1=1 disable_aspm_l1ss=1"

SRC_URI:append:tegra = " file://cyclo-rt.cfg"
SRC_URI:append:tegra = " file://docker-config.cfg"
SRC_URI:append:p3768-0000-p3767-0000 = " file://ax200.cfg"
SRC_URI:append:p3768-0000-p3767-0000 = " file://rtw8822ce.cfg"
SRC_URI:append:p3768-0000-p3767-0000 = " file://rtw8852ce.cfg"
SRC_URI:append:tegra = " file://ebpf.cfg"
SRC_URI:append:tegra = " file://wens.hex"

do_configure:prepend:tegra() {
    install -m 0644 ${UNPACKDIR}/wens.hex ${S}/net/wireless/certs/wens.hex
}

# The local K1 UDP patch has no Signed-off-by trailer.
# nooelint: oelint.file.patchsignedoff
SRC_URI:append:p3768-0000-p3767-0000 = " file://k1-udp-defer.patch"
