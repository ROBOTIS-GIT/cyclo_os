# Ship the agreement from the same BSP as the layout, without the -dev files.
PACKAGES:prepend = "${PN}-eula "
TEGRA_EULA = "Tegra_Software_License_Agreement-Tegra-Linux.txt"
FILES:${PN}-eula += "${datadir}/licenses/nvidia/${TEGRA_EULA}"

do_install:append() {
    install -Dm0644 "${S}/${TEGRA_EULA}" "${D}${datadir}/licenses/nvidia/${TEGRA_EULA}"
}

# Use the BSP's NVMe A/B template as input and keep the K1 output name.
K1_NVME_LAYOUT = "flash_l4t_t234_nvme_bigdata_rootfs_ab.xml"
K1_NVME_TEMPLATE = "flash_l4t_t234_nvme_rootfs_ab.xml"
K1_NVME_INPUT = "${@d.getVar('K1_NVME_TEMPLATE') if d.getVar('PARTITION_LAYOUT_EXTERNAL') == d.getVar('K1_NVME_LAYOUT') else d.getVar('PARTITION_LAYOUT_EXTERNAL')}"
PARTITION_FILE_EXTERNAL:p3768-0000-p3767-0000 = "${S}/tools/kernel_flash/${K1_NVME_INPUT}"

# Mender rewrites UDA's filename and drops XML comments during do_install.
# Adjust only the staged copy and restore the vendor notice afterwards.
do_install[postfuncs] += "cyclo_k1_nvme_layout"
cyclo_k1_nvme_layout[doc] = "Preserve the K1 NVMe partition layout in the staged BSP template."
python cyclo_k1_nvme_layout() {
    import hashlib
    import xml.etree.ElementTree as ET
    from pathlib import Path

    layout = d.getVar('PARTITION_LAYOUT_EXTERNAL')
    if layout != d.getVar('K1_NVME_LAYOUT'):
        return

    source = Path(d.getVar('PARTITION_FILE_EXTERNAL')).read_bytes()
    # A BSP update must not silently change deployed partition numbers or offsets.
    if hashlib.sha256(source).hexdigest() != '859b6c1f254b9c5d0540294a96f879b876d131e66c34752a89da440e28cf4b67':
        bb.fatal('K1 NVMe template changed since L4T 39.2.2. Review the partition layout.')

    staged = Path(d.getVar('D') + d.getVar('datadir')) / 'l4t-storage-layout' / layout
    tree = ET.parse(staged)
    device = tree.find('device')
    uda = device.find("partition[@name='UDA']")
    if uda.findtext('filename', '').strip() != 'DATAFILE':
        bb.fatal('K1 NVMe layout is missing the Mender data image mapping')
    uda.find('size').text = ' %d ' % (160 * 1024**3)

    # K1 predates the separate OP-TEE partition. Return its space to reserved.
    tee = device.find("partition[@name='tee-data']")
    reserved = device.find("partition[@name='reserved']/size")
    reserved.text = ' %d ' % (int(reserved.text) + int(tee.findtext('size')))
    device.remove(tee)

    header = source.split(b'<partition_layout', 1)[0]
    with staged.open('wb') as output:
        output.write(header)
        output.write(b'<!-- Cyclo OS: 160 GiB Mender UDA and legacy K1 reserved space without tee-data. -->\n')
        tree.write(output, encoding='utf-8')
        output.write(b'\n')
}
