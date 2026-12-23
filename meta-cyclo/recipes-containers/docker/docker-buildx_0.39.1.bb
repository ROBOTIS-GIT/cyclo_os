SUMMARY = "Docker CLI plugin for extended build capabilities with BuildKit"
DESCRIPTION = "Buildx provides Docker image builds using BuildKit, including multi-platform builds and remote builders."
HOMEPAGE = "https://github.com/docker/buildx"
BUGTRACKER = "https://github.com/docker/buildx/issues"
SECTION = "devel"
LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://src/${GO_IMPORT}/LICENSE;md5=3b83ef96387f14655fc854ddc3c6bd57"

SRC_URI = "git://github.com/docker/buildx.git;protocol=https;branch=v0.39;destsuffix=${GO_SRCURI_DESTSUFFIX}"
SRCREV = "334b63fe2bb0f0e89a8fd067704a0d113f57ec25"

CVE_PRODUCT = "docker:buildx"

GO_IMPORT = "github.com/docker/buildx"
GO_INSTALL = "${GO_IMPORT}/cmd/buildx"

inherit go-mod

# Link the Go runtime statically like docker-moby and docker-compose so the
# plugin does not pull go-runtime into rootfs or embed a dead dynlink RPATH.
GO_LINKSHARED = ""
GO_RPATH = ""

GOBUILDFLAGS += "-mod=vendor"
GO_EXTRA_LDFLAGS += "-X ${GO_IMPORT}/version.Version=v${PV} -X ${GO_IMPORT}/version.Revision=${SRCREV}"

do_install() {
    install -d ${D}${nonarch_libdir}/docker/cli-plugins
    install -m 0755 ${B}/${GO_BUILD_BINDIR}/buildx ${D}${nonarch_libdir}/docker/cli-plugins/docker-buildx
}

FILES:${PN} += "${nonarch_libdir}/docker/cli-plugins/docker-buildx"
RDEPENDS:${PN} += "docker"
