# Native consumers need rsvg-convert, not the broken pixbuf loader.
PACKAGECONFIG:remove:class-native = "gdkpixbuf"
