# AISapiens K1 Flash Guide

For AISapiens K1 (Orin NX) only. Run on the Linux host connected to the
board's USB recovery port. Flashing overwrites the target storage.

## Host Setup

On Ubuntu/Debian:

```sh
sudo apt-get update
sudo apt-get install -y bmap-tools gdisk udisks2 usbutils openssh-client zstd
```

On a GNOME desktop, disable removable-media automount:

```sh
gsettings set org.gnome.desktop.media-handling automount false
gsettings set org.gnome.desktop.media-handling automount-open false
```

## Flash

Put the board into recovery mode and connect it over USB. Confirm that an
NVIDIA recovery device appears:

```sh
lsusb -d 0955:
```

Choose the AISapiens K1 `.tegraflash-tar.zst` artifact, extract it into a fresh
directory, and flash:

```sh
flash_dir=$(mktemp -d "$HOME/aisapiens-flash.XXXXXX")
tar -xf /absolute/path/to/aisapiens-image.tegraflash-tar.zst -C "$flash_dir"
cd "$flash_dir"
sudo ./initrd-flash
```

## Set the Serial Number

Keep USB connected and wait for the board to boot. Once SSH is available at
`192.168.55.1`, store the board's serial number **without** the `k1-` prefix.
Replace `snpr50a9999` with the actual serial number:

```sh
ssh root@192.168.55.1 'mkdir -p /data/config && echo snpr50a9999 > /data/config/serial_number'
ssh root@192.168.55.1 reboot
```

After reboot, check the hostname from a host with mDNS resolution:

```sh
ssh root@k1-snpr50a9999.local hostname
```

Expected output: `k1-snpr50a9999`. To shut down after verification:

```sh
ssh root@k1-snpr50a9999.local poweroff
```
