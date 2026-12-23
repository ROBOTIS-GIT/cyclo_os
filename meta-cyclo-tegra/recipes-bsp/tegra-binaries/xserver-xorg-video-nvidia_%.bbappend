# NVIDIA's vendor module needs Xorg's GLX loader; it does not replace it.
RDEPENDS:${PN}:append = " xserver-xorg-extension-glx"
RPROVIDES:${PN}:remove = "xserver-xorg-extension-glx"
RCONFLICTS:${PN}:remove = "xserver-xorg-extension-glx"
