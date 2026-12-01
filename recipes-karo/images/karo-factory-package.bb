SUMMARY = "Bootloader flash package: U-Boot/bootloader binaries and flash scripts only, no Linux image"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

inherit nopackages

PACKAGE_ARCH = "${MACHINE_ARCH}"

# Ka-Ro specific flash package generation
require packaging/karo.inc

# The factory package contains bootloader binaries and flash scripts
# only, no Linux image is built here, so only flash the bootloader
# and erase the GPT partition table.
KARO_UUU_FLASH_STEPS = "gpt erase bootloader"
KARO_UUU_FLASH_CMD_gpt = "FB: ${KARO_UUU_UCMD}gpt write mmc 0 'start=1MiB,name=data,size=2MiB;'"
KARO_UUU_FLASH_CMD_erase = "FB: erase data"
KARO_FLASH_FIX_GPT = "0"

# The bootloader recipes must be in the dependency closure so their SBOMs
# are built before the combined package SBOM is generated.
DEPENDS += "${KARO_BOOTLOADER_RECIPES}"

# This package has no rootfs, so there is no task that writes a
# image_license.manifest for it. Generate one the same way image
# recipes do based on the recipes listed in KARO_BOOTLOADER_RECIPES.
python do_create_image_license_manifest() {
    import oe.license

    lic_dir = d.getVar('LICENSE_DIRECTORY')

    recipes = []
    for r in (d.getVar('KARO_BOOTLOADER_RECIPES') or '').split():
        if r.startswith('virtual/'):
            pn = d.getVar('PREFERRED_PROVIDER_%s' % r)
            if not pn:
                bb.fatal('No PREFERRED_PROVIDER for %s' % r)
        else:
            pn = r
        if pn not in recipes:
            recipes.append(pn)

    entries = {}
    for pn in recipes:
        # do_populate_lic of the recipe deploys its recipeinfo to
        # ${LICENSE_DIRECTORY}/<pkgarch>/<pn>/recipeinfo
        for pkgarch in reversed(d.getVar('SSTATE_ARCHS').split()):
            licfile = os.path.join(lic_dir, pkgarch, pn, 'recipeinfo')
            if os.path.exists(licfile):
                break
        else:
            bb.fatal("Couldn't find license information for recipe '%s'" % pn)
        with open(licfile) as f:
            entry = dict(line.rstrip('\n').split(': ', 1) for line in f)
        entry['PN'] = pn
        entries[pn] = entry

    manifest_dir = os.path.join(lic_dir, d.getVar('SSTATE_PKGARCH'), d.getVar('BPN'))
    bb.utils.mkdirhier(manifest_dir)
    manifest = os.path.join(manifest_dir, 'image_license.manifest')
    bb.note("Creating '%s'" % manifest)
    with open(manifest, 'w') as f:
        for pkg in sorted(entries):
            entry = entries[pkg]
            try:
                lic, _ = oe.license.manifest_licenses(
                    entry['LICENSE'], [], oe.license.canonical_license, d)
            except oe.license.LicenseError as exc:
                bb.fatal('%s: %s' % (pkg, exc))
            f.write("RECIPE NAME: %s\n" % entry['PN'])
            f.write("VERSION: %s\n" % entry['PV'])
            f.write("LICENSE: %s\n\n" % lic)
}
addtask do_create_image_license_manifest after do_unpack do_populate_lic before do_create_flash_package
do_create_image_license_manifest[recrdeptask] += "do_populate_lic"

# Generate a single combined SBOM (SPDX) for the bootloader components in
# the package, following the pattern of do_create_image_sbom_spdx from
# create-spdx-image-3.0.bbclass: a dedicated sstate task writes the
# document to a staging directory, which is deployed to DEPLOY_DIR_IMAGE
# via the sstate mechanism.
SPDXIMAGEDEPLOYDIR = "${SPDXDIR}/image-deploy"

python do_create_image_sbom_spdx() {
    import oe.sbom30
    import oe.spdx30

    recipes = (d.getVar('KARO_BOOTLOADER_RECIPES') or "").split()
    if not recipes:
        return

    root_elements = []
    dep_objsets = []
    for r in recipes:
        if r.startswith('virtual/'):
            pn = d.getVar('PREFERRED_PROVIDER_%s' % r)
            if not pn:
                bb.fatal('No PREFERRED_PROVIDER for %s' % r)
        else:
            pn = r
        dep_build, dep_objset = oe.sbom30.find_root_obj_in_jsonld(
            d, "builds", "build-%s" % pn, oe.spdx30.build_Build)
        root_elements.append(dep_build)
        dep_objsets.append(dep_objset)

    name = "%s-%s" % (d.getVar('BPN'), d.getVar('MACHINE'))
    objset, sbom = oe.sbom30.create_sbom(d, name, root_elements,
                                         add_objectsets=dep_objsets)

    from pathlib import Path
    oe.sbom30.write_jsonld_doc(d, objset,
        Path(d.getVar('SPDXIMAGEDEPLOYDIR')) / ("%s.spdx.json" % name))
}
addtask do_create_image_sbom_spdx after do_create_spdx before do_build
SSTATETASKS += "do_create_image_sbom_spdx"
do_create_image_sbom_spdx[sstate-inputdirs] = "${SPDXIMAGEDEPLOYDIR}"
do_create_image_sbom_spdx[sstate-outputdirs] = "${DEPLOY_DIR_IMAGE}"
do_create_image_sbom_spdx[recrdeptask] += "do_create_spdx"
do_create_image_sbom_spdx[cleandirs] = "${SPDXIMAGEDEPLOYDIR}"
do_create_image_sbom_spdx[stamp-extra-info] = "${MACHINE_ARCH}"
do_create_image_sbom_spdx[file-checksums] += "${SPDX3_DEP_FILES}"

python do_create_image_sbom_spdx_setscene() {
    sstate_setscene(d)
}
addtask do_create_image_sbom_spdx_setscene
