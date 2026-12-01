FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

# dhcpcd discovers interfaces on its own (netlink); the udev
# integration would only add a build and runtime dependency on udev.
PACKAGECONFIG:remove = "udev"

# install dhcpcd's stock 50-ntp.conf hook (--with-hook=ntp),
# which merges the NTP servers learned via DHCP into /etc/ntp.conf at
# runtime and restarts ntpd.
PACKAGECONFIG:append = " ntp"

SRC_URI:append = " file://ntp.conf"

FILES:${PN} += " \
    ${libexecdir}/dhcpcd \
    ${sysconfdir}/ntp.conf \
    ${sysconfdir}/default/volatiles/99_dhcpcd \
    ${nonarch_libdir}/tmpfiles.d/dhcpcd.conf \
"

# /etc/ntp.conf is a symlink to /run/dhcpcd/ntp.conf on the /run tmpfs,
# which is writable under both init managers with a read-only or a
# read-write rootfs, so the stock 50-ntp.conf hook can rewrite it at
# runtime ('cat new > /etc/ntp.conf' follows the symlink) even when
# /etc itself is mounted read-only.
do_install:append () {
    install -d -m 0755 ${D}${libexecdir}/dhcpcd
    install -m 0644 ${UNPACKDIR}/ntp.conf ${D}${libexecdir}/dhcpcd/ntp.conf

    ln -snvf /run/dhcpcd/ntp.conf ${D}${sysconfdir}/ntp.conf

    install -d ${D}${sysconfdir}/default/volatiles
    cat << EOF > ${D}${sysconfdir}/default/volatiles/99_dhcpcd
d root root 0755 /run/dhcpcd none
f root root 0644 /run/dhcpcd/ntp.conf ${libexecdir}/dhcpcd/ntp.conf
EOF

    install -d ${D}${nonarch_libdir}/tmpfiles.d
    cat << EOF > ${D}${nonarch_libdir}/tmpfiles.d/dhcpcd.conf
d /run/dhcpcd 0755 root root -
C /run/dhcpcd/ntp.conf 0644 root root - ${libexecdir}/dhcpcd/ntp.conf
EOF
}
