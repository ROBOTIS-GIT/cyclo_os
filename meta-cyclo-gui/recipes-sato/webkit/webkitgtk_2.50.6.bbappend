# Tegra's EGL provider does not pull in WebKitGTK's GBM dependency.
DEPENDS:append:tegra234 = " virtual/libgbm"
