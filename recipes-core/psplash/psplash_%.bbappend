FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:${THISDIR}/karologo:"

SPLASH_IMAGES = "file://karologo.png;outsuffix=default"

# The splash image is the Ka-Ro company logo owned by the karologo
# recipe; pull it in so the logo and its license ship with the splash.
RDEPENDS:${PN}-default += "karologo"

# Single buffer only: DRM fbdev emulation cannot flip.
SRC_URI:append = " file://0001-fb-never-request-double-buffering.patch"
