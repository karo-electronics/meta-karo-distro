SUMMARY = "Ka-Ro company logo"
DESCRIPTION = "The Ka-Ro electronics GmbH company logo (karologo.png), embedded into the psplash boot splash of Ka-Ro images."
HOMEPAGE = "https://www.karo-electronics.de/"

# The logo is copyright and trademark of Ka-Ro electronics GmbH and is
# deliberately not under an OSI-approved license; see the license file.
LICENSE = "Ka-Ro-Logo"
LIC_FILES_CHKSUM = "file://LICENSE;md5=ec116b0b25ebd50075ac1fcf2e83a8fb"
NO_GENERIC_LICENSE[Ka-Ro-Logo] = "LICENSE"

SRC_URI = " \
    file://karologo.png \
    file://LICENSE \
"

S = "${UNPACKDIR}"

# This recipe is only used for tracking the logo's license.
ALLOW_EMPTY:${PN} = "1"
