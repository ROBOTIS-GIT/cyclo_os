# Third-party notices

Original Cyclo OS code, build metadata and documentation are licensed under
[Apache-2.0](LICENSE) unless otherwise marked. Upstream material retains its
original terms. A Yocto recipe's `LICENSE` field describes the software it
builds. This inventory covers files in this repository.

## Drivers and kernel patches

| Component | Files | License | Source |
| --- | --- | --- | --- |
| DXL UART | [dxl-uart.c][dxl-c], [dxl-uart-overlay.dts][dxl-dts] | [GPL-2.0-or-later][gpl2] | [ROBOTIS][dxl] |
| DXL UART ioctl interface | [dxl-uart.h][dxl-h] | [GPL-2.0-or-later][gpl2] WITH [Linux-syscall-note][syscall] | [ROBOTIS][dxl] |
| K1 UDP | [k1-udp-defer.patch][udp] | [GPL-2.0-or-later][gpl2] | [NVIDIA Linux for Tegra R39.2.2][linux-udp] |
| PL011 UART | [RX timeout patch][pl011] | [GPL-2.0-or-later][gpl2] | [Raspberry Pi Linux][rpi] |
| OMY device tree | [dma.patch][dma], [Makefile.patch][overlay] | [GPL-2.0-only][gpl2] | [Raspberry Pi Linux][rpi] |
| libbpf | [resolve_full_path patch][libbpf] | [LGPL-2.1-only][lgpl21] OR [BSD-2-Clause][bsd2] | [libbpf.c][libbpf-src] |
| PREEMPT_RT | [patch-6.6.63-rt47-rc2.patch][rt] | [GPL-2.0-only][gpl2] by default. File-specific terms apply. | [Linux RT][rt-src] |
| PREEMPT_RT SSL helpers | [scripts/ssl-common.h in the RT patch][ssl] | [LGPL-2.1-or-later][lgpl21] | [Linux RT][rt-src] |

## Applications and build metadata

| Component | Files | License | Source |
| --- | --- | --- | --- |
| rmw-zenoh-mcap-writer | [QoS depth patch][qos] | [Apache-2.0](LICENSE) | [Upstream PR 7][qos-src] |
| GDM settings utilities | [GCC 15 compatibility patch][gdm] | [GPL-2.0-or-later][gpl2] | [GNOME GDM][gdm-src] |
| GNOME Console | [Patches 0001–0005][kgx], including [kgx-shared-closures.h][closures] | [GPL-3.0-or-later][gpl3] | [GNOME Console][kgx-src] |
| GDM build recipe | [gdm_48.0.bb][gdm-bb] | [MIT][mit] | [OpenEmbedded][oe-gdm] |
| GNOME Control Center | [Meson sysroot patch][gcc-patch] | See [OpenEmbedded patch notices](#openembedded-patch-notices) | [OpenEmbedded][oe-gcc] |
| GNOME Settings Daemon | [Smartcard reproducibility patch][gsd-patch] | See [OpenEmbedded patch notices](#openembedded-patch-notices) | [OpenEmbedded][oe-gsd] |

GDM settings utilities © 2007 William Jon McCann. GNOME Console code
© 2019–2024 Zander Brown.

### OpenEmbedded patch notices

OpenEmbedded's `meta-gnome` layer includes an [MIT notice][mit] for its
metadata. The two patches by Markus Volk above contain no separate license
declaration. The GNOME code reproduced in their diffs retains its upstream
license.

[dxl]: meta-cyclo-omy/recipes-kernel/dxl-uart/README.md
[dxl-c]: meta-cyclo-omy/recipes-kernel/dxl-uart/files/dxl-uart.c
[dxl-h]: meta-cyclo-omy/recipes-kernel/dxl-uart/files/dxl-uart.h
[dxl-dts]: meta-cyclo-omy/recipes-kernel/linux/files/raspberrypi5/dxl-uart-overlay.dts
[udp]: meta-cyclo-tegra/recipes-kernel/linux/files/k1-udp-defer.patch
[pl011]: meta-cyclo-raspberrypi/recipes-kernel/linux/files/0001-serial-amba-pl011-debounce-rx-timeout-before-stopping-dma.patch
[dma]: meta-cyclo-omy/recipes-kernel/linux/files/raspberrypi5/dma.patch
[overlay]: meta-cyclo-omy/recipes-kernel/linux/files/raspberrypi5/Makefile.patch
[libbpf]: meta-cyclo-omy/recipes-kernel/linux/files/raspberrypi5/0001-libbpf-preserve-const-in-resolve-full-path.patch
[rt]: meta-cyclo-omy/recipes-kernel/linux/files/raspberrypi5/patch-6.6.63-rt47-rc2.patch
[ssl]: meta-cyclo-omy/recipes-kernel/linux/files/raspberrypi5/patch-6.6.63-rt47-rc2.patch#L15881
[qos]: meta-cyclo/recipes-cyclo/rmw-zenoh-mcap-writer/files/0001-Support-the-QoS-depth-omitted-by-rmw_zenoh.patch
[gdm]: meta-cyclo-gui/recipes-gnome/gdm/gdm/a3e0aca75e16aeafc171751028406b54f5ed8397.patch
[kgx]: meta-cyclo-gui/recipes-gnome/gnome-console/files
[closures]: meta-cyclo-gui/recipes-gnome/gnome-console/files/0002-shared-closures.patch
[gdm-bb]: meta-cyclo-gui/recipes-gnome/gdm/gdm_48.0.bb
[gcc-patch]: meta-cyclo-gui/recipes-gnome/gnome-control-center/gnome-control-center/0001-Add-meson-option-to-pass-sysroot.patch
[gsd-patch]: meta-cyclo-gui/recipes-gnome/gnome-settings-daemon/gnome-settings-daemon/0001-gsd-smartcard-enum-types.c.in-fix-reproducibility-is.patch

[gpl2]: LICENSES/GPL-2.0-only.txt
[gpl3]: LICENSES/GPL-3.0-only.txt
[lgpl21]: LICENSES/LGPL-2.1-only.txt
[mit]: LICENSES/MIT.txt
[syscall]: LICENSES/Linux-syscall-note.txt
[bsd2]: https://spdx.org/licenses/BSD-2-Clause.html

[linux-udp]: https://gitlab.com/nvidia/nv-tegra/3rdparty/canonical/linux-noble/-/blob/db1222fd30c8b6af54155c7fb81ef6f0f8c85f3c/net/ipv4/udp.c
[rpi]: https://github.com/raspberrypi/linux/tree/e442e5c1ab6bff5b5460b4fc949beb72aaf77970
[libbpf-src]: https://github.com/raspberrypi/linux/blob/e442e5c1ab6bff5b5460b4fc949beb72aaf77970/tools/lib/bpf/libbpf.c
[rt-src]: https://cdn.kernel.org/pub/linux/kernel/projects/rt/6.6/older/patch-6.6.63-rt47-rc2.patch.xz
[qos-src]: https://github.com/ZettaScaleLabs/rmw-zenoh-mcap-writer/pull/7
[gdm-src]: https://gitlab.gnome.org/GNOME/gdm/-/commit/a3e0aca75e16aeafc171751028406b54f5ed8397
[kgx-src]: https://gitlab.gnome.org/GNOME/console
[oe-gdm]: https://github.com/openembedded/meta-openembedded/tree/e9624913eddf905d2d87727d6249043cefdc4eeb/meta-gnome/recipes-gnome/gdm
[oe-gcc]: https://github.com/openembedded/meta-openembedded/tree/e9624913eddf905d2d87727d6249043cefdc4eeb/meta-gnome/recipes-gnome/gnome-control-center
[oe-gsd]: https://github.com/openembedded/meta-openembedded/tree/f28a144aa0a0ae05ca2ee91e1aef6aa05f6a12db/meta-gnome/recipes-gnome/gnome-settings-daemon
