# Linux 6.6 tests this with ifdef, so "0" still enables BPF skeletons.
EXTRA_OEMAKE:append:raspberrypi5 = " ${@bb.utils.contains('PACKAGECONFIG', 'bpf-skel', '', 'BUILD_BPF_SKEL=', d)}"

do_configure:append:raspberrypi5() {
    # Preserve Yocto's pkg-config wrapper in the Linux 6.6 recursive build.
    sed -i 's/^PKG_CONFIG = /PKG_CONFIG ?= /' ${S}/tools/perf/Makefile.perf
}
