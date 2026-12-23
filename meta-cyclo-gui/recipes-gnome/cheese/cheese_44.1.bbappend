# Cheese initializes capture and encoding elements even for preview.
RDEPENDS:${PN} += "\
    gstreamer1.0-plugins-bad-camerabin \
    gstreamer1.0-plugins-base-app \
    gstreamer1.0-plugins-base-audiorate \
    gstreamer1.0-plugins-base-encoding \
    gstreamer1.0-plugins-good-jpeg \
    gstreamer1.0-plugins-good-matroska \
    gstreamer1.0-plugins-good-multifile \
    gstreamer1.0-plugins-good-video4linux2 \
    gstreamer1.0-plugins-good-videocrop \
    gstreamer1.0-plugins-good-videofilter \
    gstreamer1.0-plugins-good-vpx \
"
