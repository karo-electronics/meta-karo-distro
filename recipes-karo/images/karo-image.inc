LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

inherit core-image features_check

IMAGE_FSTYPES:append = " wic.zst wic.bmap"

require ${@ "karo-wic.inc" if any(fstype.startswith('wic') for fstype in d.getVar('IMAGE_FSTYPES').split()) else ""}

# Ka-Ro specific flash package generation
require packaging/karo.inc

inherit extrausers
EXTRA_USERS_PARAMS ?= "usermod -p '' root"

REQUIRED_DISTRO_FEATURES ??= ""

# Default partition sizes (KiB)
BOOTFS_PARTITION_SIZE ??= "65536"
ROOTFS_PARTITION_SIZE ??= "${@bb.utils.contains('DISTRO_FEATURES','systemd','196608','131072',d)}"
USERFS_PARTITION_SIZE ??= "131072"

# First-boot auto-resize of the userfs partition into
# the remaining storage space. Enabled by default.
KARO_RESIZE_USERFS ??= "1"

# qemuwrapper-cross for running postinst scripts at rootfs time
DEPENDS:append = " qemuwrapper-cross"

# Kernel image and devicetree files are provided by the dedicated
# boot partition, so don't install them into the rootfs images.
BAD_RECOMMENDATIONS += "kernel-image* kernel-devicetree"

DEBUG_TOOLS ?= " \
    gdbserver \
    i2c-tools \
    libgpiod \
    libgpiod-tools \
    spidev-test \
    strace \
    tcpdump \
"

IMAGE_INSTALL:append = " \
    ${@bb.utils.contains('DISTRO_FEATURES','alsa', \
        'alsa-utils-aplay alsa-utils-amixer alsa-utils-alsamixer','',d)} \
    bash \
    canutils \
    coreutils \
    ${@bb.utils.contains('DISTRO_FEATURES','dhcpcd','dhcpcd','',d)} \
    ${DEBUG_TOOLS} \
    dosfstools \
    e2fsprogs \
    e2fsprogs-resize2fs \
    ethtool \
    file \
    ${@bb.utils.contains('MACHINE_FEATURES', 'gpu', d.getVar('GPU_USERLAND_LIBRARIES_INSTALL') or '', '', d)} \
    kmod \
    ldd \
    less \
    libstdc++ \
    lsof \
    mmc-utils \
    ncurses \
    net-tools \
    nfs-utils \
    ntp \
    ntp-utils \
    parted \
    ${@bb.utils.contains('MACHINE_FEATURES','pcie','pciutils','',d)} \
    rsync \
    sysfsutils \
    tzdata \
    util-linux-fsck \
    util-linux-mkfs \
    util-linux-mount \
    util-linux-setterm \
    ${@bb.utils.contains('MACHINE_FEATURES','csi','v4l-utils','',d)} \
    ${@bb.utils.contains('DISTRO_FEATURES','u-boot-fw-utils','u-boot-fw-utils u-boot-default-env','',d)} \
    ${@bb.utils.contains('MACHINE_FEATURES','wifi','wpa-supplicant','',d)} \
"

IMAGE_INSTALL:append:use-nxp-bsp = " \
    ${@ bb.utils.contains('MACHINE_FEATURES', 'wifi', bb.utils.contains('DISTRO_FEATURES', 'systemd', " firmwared", "", d), "", d)} \
"
