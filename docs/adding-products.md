# Adding a Product

## Image Composition Rules

1. **Every product image must directly require `cyclo-image-common.inc`.**
   Keep shared packages, image settings, and conditional composition rules in this file.
   Optional composition includes must not require it again.

2. **Reuse the product image for new models in the same product family.**
   For example, a future Raspberry Pi-based AISapiens should reuse `cyclo-image-aisapiens`.
   Select hardware separately; do not create an image per board, model, or
   version.

3. **Create a new image for a new product family.**
   Add `cyclo-image-<product>.bb`, directly require the common include, and add
   product-specific composition.

4. **Extract composition shared by some products into a separate include or packagegroup.**
   Name it by purpose, such as GUI support. Do not require another product's `.bb`
   recipe to reuse its contents.

5. **Do not create separate product image recipes solely for GUI differences.**
   Select the headful/headless DISTRO in KAS and reuse the product image.
   The common include installs `packagegroup-cyclo-gui` only when the DISTRO
   enables `cyclo-gui`.

## KAS Composition Rules

1. **Create one final manifest per model.** Keep model-specific hardware
   settings here, and reuse the product family's image. Select any required
   hardware packagegroup through `MACHINE_EXTRA_RDEPENDS`.
2. **Include `kas/include/base.yml` and the matching BSP include.** Use
   `kas/include/tegra.yml` for supported Orin models or
   `kas/include/raspberrypi.yml` for Raspberry Pi. Add `kas/include/gui.yml`
   only for headful builds and select product-only layers only when needed.
3. **Do not include another model's final manifest.** Extract a shared include
   only when multiple models need the same settings.

## Distro Selection Rules

1. **Select an existing DISTRO in the product's KAS configuration.**
   Use `distro: cyclo-distro-headful` for desktop GUI support or
   `distro: cyclo-distro-headless` otherwise.

2. **Enable the GUI layers in KAS for headful builds.**
   Include `kas/include/gui.yml` to select `meta-cyclo-gui`,
   `meta-gnome`, and `meta-multimedia`.

## Product Layer Selection

Select the common layer, the matching BSP layer, and any required GUI or product layer.
KAS include paths below are relative to the repository root.

Include `kas/include/base.yml` for shared repositories and Mender, Docker, and Rust support.

| Layer | When to select it | KAS configuration |
| --- | --- | --- |
| `meta-cyclo` | Every product; provides shared DISTROs, images, and applications. | Include `kas/include/base.yml`. |
| `meta-cyclo-tegra` | Products using the currently supported Orin configuration. | Include `kas/include/tegra.yml`. |
| `meta-cyclo-raspberrypi` | Raspberry Pi products, regardless of product family. | Include `kas/include/raspberrypi.yml`. |
| `meta-cyclo-gui` | Products using `cyclo-distro-headful`. | Include `kas/include/gui.yml`. |
| `meta-cyclo-omy` | OMY only; adds its applications and dedicated Pi5/HAT settings. | Select directly in `kas/omy.yml` together with Pi5/HAT configuration. |

For example, a new Raspberry Pi product with a desktop selects `meta-cyclo`,
`meta-cyclo-raspberrypi`, and `meta-cyclo-gui`. It does not select `meta-cyclo-omy`.

Reuse these layers when adding a product. Create a new BSP layer when hardware
needs local changes not covered by an existing BSP layer, or a product layer
when it needs dedicated recipes or hardware settings. A new product name alone
does not require a new layer.

## Current Examples

The examples show the effective DISTRO, local layers, and image composition.
All product images select the GUI packagegroup conditionally through the common include.
`cyclo-distro-headful` enables `cyclo-gui`; `cyclo-distro-headless` disables it.

### AISapiens

```text
kas/aisapiens-k1.yml                  # target: cyclo-image-aisapiens
  -> kas/include/base.yml             # Shared build inputs
  -> kas/include/gui.yml              # Headful GUI layers
  -> kas/include/tegra.yml            # BSP layers
  + Model hardware settings            # Orin NX, NVMe, DYNAMIXEL Hub interface

DISTRO: cyclo-distro-headful

Local layers:
  meta-cyclo                           # Every product
  meta-cyclo-tegra                     # Orin BSP
  meta-cyclo-gui                       # Headful desktop

cyclo-image-aisapiens.bb               # Rule 3: separate product entry point
  -> cyclo-image-common.inc            # Rule 1: directly required
     -> packagegroup-cyclo-gui         # Rules 4–5: selected by cyclo-gui
  + packagegroup-cyclo-orin            # Selected by model KAS via MACHINE_EXTRA_RDEPENDS
  + AISapiens-specific composition     # Rule 3: product-specific additions
```

### OMY

```text
kas/omy.yml                           # target: cyclo-image-omy
  -> kas/include/base.yml             # Shared build inputs
  -> kas/include/raspberrypi.yml      # BSP layers
  + Model hardware settings            # Pi5, storage and HAT/UART configuration

DISTRO: cyclo-distro-headless

Local layers:
  meta-cyclo                           # Every product
  meta-cyclo-raspberrypi               # Raspberry Pi BSP
  meta-cyclo-omy                       # OMY-only applications and hardware settings

cyclo-image-omy.bb                     # Rule 3: separate product entry point
  -> cyclo-image-common.inc            # Rule 1: directly required
     # GUI packagegroup omitted       # Rule 5: headless policy
  + OMY-specific composition           # Rule 3: product-specific additions

# No desktop GUI stack is added with cyclo-distro-headless.
```

## Current Limitations

- **Rule 2 is not demonstrated by these examples.** They show product entry points,
  not multiple models of one product selecting the same image. Board-specific
  dependencies still selected by product images must be scoped before reusing
  them on other platforms. Orin composition is selected separately through
  `MACHINE_EXTRA_RDEPENDS` in model KAS; the packagegroup limits supported
  machines with `COMPATIBLE_MACHINE`.

## Verification

After changing shared composition, compare the final configuration of every
consumer. Verify actual image builds and hardware behavior separately.

## To Add Later

- Hardware: select MACHINE, board, and HAT configuration and scope BSP changes.
- Releases: manage the shared Cyclo OS version and pinned build inputs.
