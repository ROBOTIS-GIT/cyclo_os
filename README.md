# Cyclo OS

Cyclo OS is a Yocto Project Linux distribution for ROBOTIS devices. The kas
configurations in this repository build product images from OpenEmbedded layers
for the `wrynose` release. The images support Mender OTA updates.

## Table of contents

- [Supported hardware](#supported-hardware)
- [Build from source](#build-from-source)
- [First login](#first-login)
- [Update with Mender](#update-with-mender)
- [Layers and dependencies](#layers-and-dependencies)

## Supported hardware

| Product | Hardware | Yocto machine | Image target | kas configuration |
| --- | --- | --- | --- | --- |
| AISapiens K1 | Jetson Orin NX | `p3768-0000-p3767-0000` | `cyclo-image-aisapiens` | [aisapiens-k1.yml](kas/aisapiens-k1.yml) |
| OMY | Raspberry Pi 5 | `raspberrypi5` | `cyclo-image-omy` | [omy.yml](kas/omy.yml) |

## Build from source

Install Docker and pipx, then use pipx to install kas 5.5.

```sh
pipx install kas==5.5
pipx ensurepath
```

With Docker running and `kas-container` on your `PATH`, run the command for
your product from the repository root.

```sh
./scripts/kas-container.sh build kas/aisapiens-k1.yml
./scripts/kas-container.sh build kas/omy.yml
```

Images are written under `tmp-<product>/deploy/images/<machine>/` in the kas
build directory.

## First login

The default password for both `root` and `cyclo` is `cyclo1!`.
Use `passwd root` and `passwd cyclo` to set distinct passwords.

## Update with Mender

Download the `.mender` artifact for your product and release. K1 and OMY
artifacts are available from [GitHub Releases](https://github.com/ROBOTIS-GIT/cyclo_os/releases).
Copy the artifact to the device and log in as root. For a standalone update,
install from the local path.

```sh
mender-update install /path/to/image.mender && reboot
```

After reboot, reconnect and check the running OS version.

```sh
cat /etc/os-release
```

If the expected release is running and the device works, commit the update.

```sh
mender-update commit
```

If the checks fail before commit, run `mender-update rollback && reboot` to
return to the previous image.

## Layers and dependencies

The [kas includes](kas/include) pin BitBake, OpenEmbedded-Core,
meta-openembedded, Mender, and the board support layers. Each product
configuration selects the Cyclo layers it needs.

- [meta-cyclo](meta-cyclo) provides shared distributions, images, and applications.
- [meta-cyclo-tegra](meta-cyclo-tegra) customizes the Orin BSP for K1.
- [meta-cyclo-gui](meta-cyclo-gui) provides the desktop for K1.
- [meta-cyclo-raspberrypi](meta-cyclo-raspberrypi) contains Raspberry Pi BSP changes.
- [meta-cyclo-omy](meta-cyclo-omy) adds OMY applications and hardware settings.

To add a board or product family, follow the [product integration guide](docs/adding-products.md).
