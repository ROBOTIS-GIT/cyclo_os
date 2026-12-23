PACKAGECONFIG:tegra = "libunwind libtraceevent"
EXTRA_OEMAKE:append:tegra = " NO_LIBLLVM=1 NO_LIBCLANG=1"
