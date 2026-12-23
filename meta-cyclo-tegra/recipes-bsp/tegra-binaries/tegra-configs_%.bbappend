# Keep the container mounts in sync with the omitted video engines and plugins.
do_install:append:tegra234() {
    csv="${D}${sysconfdir}/nvidia-container-runtime/host-files-for-container.d"
    sed -i -E '/v4l2-nv(enc|dec)$/d' "$csv/devices.csv"
    sed -i -E \
        -e '/lib(gstnvvideo4linux2|v4l2_nv(cuvid)?videocodec)[.]so$/d' \
        -e '/lib(nvcuvid(v4l2)?|nvdecode2eglimage|nvidia-encode|nvvideoencode_ppe)[.]so([.]1)?$/d' \
        -e '/nvhost_nv(dec|enc)/d' "$csv/drivers.csv"
}
