# Omit the H.264/HEVC plugins while keeping camera and conversion support.
do_install:append:tegra234() {
    libs="${D}${PASSTHRU_ROOT}/usr/lib/aarch64-linux-gnu"
    rm "$libs/gstreamer-1.0/libgstnvvideo4linux2.so" \
       "$libs/libv4l/plugins/nv/${CODEC_PLUGIN}" \
       "$libs/nvidia/${CODEC_PLUGIN}"
}
