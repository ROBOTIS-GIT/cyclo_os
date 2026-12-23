BUGTRACKER = "https://github.com/ROBOTIS-GIT/cyclo_os/issues"
SECTION = "base"

LICENSE = "Apache-2.0"

IMAGE_FEATURES += "bash-completion-pkgs splash"
# Root logs in over SSH with its password.
# nooelint: oelint.var.badimagefeature
IMAGE_FEATURES += "allow-root-login package-management post-install-logging"
COMPLEMENTARY_GLOB[bash-completion-pkgs] = "*-bash-completion"

inherit core-image extrausers

IMAGE_VERSION_SUFFIX = "-${DISTRO_VERSION}-${CYCLO_OS_GIT_SHA}-${DATETIME}"
IMAGE_LINK_NAME = "cyclo-os-${CYCLO_OS_PRODUCT}"
IMAGE_NAME = "cyclo-os-${CYCLO_OS_PRODUCT}${IMAGE_VERSION_SUFFIX}"

IMAGE_INSTALL:append = " \
    bash \
    bash-completion \
    bpftool \
    coreutils \
    curl \
    cyclo-daemon \
    cyclo-data-fsck \
    cyclo-mdns \
    docker \
    docker-buildx \
    docker-compose \
    ethtool \
    git \
    glibc \
    glibc-utils \
    htop \
    i2c-tools \
    iproute2 \
    iproute2-ss \
    iw \
    kernel-modules \
    ldd \
    less \
    libbpf \
    libstdc++ \
    lsof \
    nano \
    ncurses-terminfo \
    openssh \
    openssh-sftp-server \
    perf \
    procps \
    psmisc \
    python3 \
    python3-pip \
    remote-ide-data \
    rsync \
    rt-tests \
    strace \
    stress-ng \
    sudo \
    sysstat \
    tcpdump \
    tmux \
    trace-cmd \
    tree \
    tzdata-asia \
    tzdata-core \
    util-linux \
    vim \
    wifi-tweaks \
    wireguard-tools \
    wireless-regdb-static \
    wpa-supplicant \
    xz \
    zip \
"

# Escaped dollar signs in the password hash are not line continuations.
# nooelint: oelint.vars.multilineident
EXTRA_USERS_PARAMS:append = " \
    usermod -p '\$6\$nfw8fTscjM9stehL\$cLnLF4t/nQDUnC.G70t0/tJiOrsFwP6cQpS/d0xB5VOEFVkCJc9nk2k.xmUYTHjEraUOS5pBL.tuNyaSFXr37.' -s /bin/bash root; \
    useradd -p '\$6\$nfw8fTscjM9stehL\$cLnLF4t/nQDUnC.G70t0/tJiOrsFwP6cQpS/d0xB5VOEFVkCJc9nk2k.xmUYTHjEraUOS5pBL.tuNyaSFXr37.' -m -G video,render,input,wheel,docker -s /bin/bash cyclo; \
"

IMAGE_INSTALL:append = "${@bb.utils.contains('DISTRO_FEATURES', 'cyclo-gui', ' packagegroup-cyclo-gui', '', d)}"
