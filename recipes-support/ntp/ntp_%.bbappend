# On dhcpcd systems the dhcpcd recipe owns /etc/ntp.conf (as a symlink
# to /run/dhcpcd/ntp.conf on the /run tmpfs, seeded at boot from
# ${libexecdir}/dhcpcd/ntp.conf; see its bbappend).
FILES:${PN}:remove := "${@bb.utils.contains('DISTRO_FEATURES', 'dhcpcd', '${sysconfdir}/ntp.conf', '', d)}"

do_install:append() {
    if ${@bb.utils.contains('DISTRO_FEATURES', 'dhcpcd', 'true', 'false', d)};then
        rm -f ${D}${sysconfdir}/ntp.conf
    fi
}
