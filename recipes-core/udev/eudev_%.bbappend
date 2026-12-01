FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# The systemd bbappend ships the same firmware rule for images running
# systemd udev instead of eudev.
SRC_URI:append = "\
    file://firmware.rules \
    file://rtcsymlink.sh \
    file://rtcsymlink.rule \
    ${@ bb.utils.contains('DISTRO_FEATURES', 'wayland', " file://weston.rule", "", d)}"

do_install:append() {
    install -m 0644 ${UNPACKDIR}/firmware.rules ${D}${nonarch_base_libdir}/udev/rules.d/50-firmware.rules
    install -m 0755 ${UNPACKDIR}/rtcsymlink.sh ${D}${nonarch_base_libdir}/udev/rtcsymlink.sh
    install -m 0644 ${UNPACKDIR}/rtcsymlink.rule ${D}${nonarch_base_libdir}/udev/rules.d/51-rtcsymlink.rules

    # weston.rule is only fetched when the wayland distro feature is set
    if [ -f ${UNPACKDIR}/weston.rule ]; then
        install -m 0644 ${UNPACKDIR}/weston.rule ${D}${nonarch_base_libdir}/udev/rules.d/50-weston.rules
    fi
}
