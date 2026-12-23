FILESEXTRAPATHS:prepend:raspberrypi5 := "${THISDIR}/files:"

# The RX timeout workaround targets Raspberry Pi 5's RP1 UART.
SRC_URI:append:raspberrypi5 = " file://0001-serial-amba-pl011-debounce-rx-timeout-before-stopping-dma.patch"
