# Disable JIT disassembly to avoid pulling in target binutils.
DEPENDS:remove:class-target = "binutils"
EXTRA_OEMAKE:append:class-target = " feature-libbfd=0 feature-libbfd-liberty=0 feature-libbfd-liberty-z=0 feature-clang-bpf-co-re=0"

# Upstream make does not track feature-flag changes.
do_configure[cleandirs] = "${B}"
