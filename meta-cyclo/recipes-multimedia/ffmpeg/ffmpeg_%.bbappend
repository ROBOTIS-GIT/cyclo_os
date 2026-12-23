# Keep mpv and container support. Match software codecs and hardware wrappers.
PACKAGECONFIG:remove:class-target = "fdk-aac x264 x265"
EXTRA_OECONF:append:class-target = " \
    --disable-decoder='*264*,*265*,*hevc*,*aac*' \
    --disable-encoder='*264*,*265*,*hevc*,*aac*,libkvazaar' \
    --disable-hwaccel='h264*,hevc*' \
"
