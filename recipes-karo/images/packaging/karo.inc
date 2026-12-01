#
# Common logic for generating the flash package directory
# (bootloader binaries plus flash scripts).
#

# Vendor specific flash package generation for NXP, RZG2 and STM32MP-based machines
KARO_PACKAGING_VENDOR:use-nxp-bsp = "nxp"

require karo-${KARO_PACKAGING_VENDOR}.inc

FILESEXTRAPATHS:prepend := "${THISDIR}/templates/uuu:${THISDIR}/templates/readme:"

def karo_layer_file(d, filename):
    import bb.fetch2
    path = bb.fetch2.localpath("file://%s" % filename, d)
    if not os.path.exists(path):
        bb.fatal("Cannot find '%s' in FILESPATH" % filename)
    return path

UUU_TEMPLATE_NAME ??= "uuu.auto.template"

# Rerun do_create_flash_package when the template changes.
do_create_flash_package[file-checksums] += "${@karo_layer_file(d, d.getVar('UUU_TEMPLATE_NAME'))}:True"

KARO_PACKAGE_README_TEMPLATE ??= "README.md.template"

# Rerun do_create_flash_package when the README template changes.
do_create_flash_package[file-checksums] += "${@karo_layer_file(d, d.getVar('KARO_PACKAGE_README_TEMPLATE'))}:True"

# Recipes that make up the bootloader. Used for SBOM and license-related generation.
KARO_BOOTLOADER_RECIPES ?= ""

# Directory where the flash package is assembled
KARO_PACKAGE_DIR = "${DEPLOY_DIR_IMAGE}/${BPN}"

# Additional license files to ship in the package's licenses/texts/
# directory as 'src:destname' pairs (destname defaults to the source
# basename).
# Vendors use this for EULAs covering proprietary firmware contained in
# the shipped binaries.
KARO_PACKAGE_LICENSE_FILES ??= ""

# Vendor-specific notes rendered into the README.md
KARO_PACKAGE_LICENSE_NOTES ??= ""

KARO_UUU_UCMD ?= "oem ucmd:"
KARO_UUU_UCMD:use-nxp-bsp ?= "ucmd "

# Ordered list of flash steps rendered into the '### Flashing partitions'
# section of uuu.auto. The uuu command of each step is configured with
# KARO_UUU_FLASH_CMD_<step>; a step whose command is unset is skipped.
# Steps are rendered in list order, one command per
# line (a command may itself span multiple lines).
#
# Example:
#   KARO_UUU_FLASH_STEPS = "rootfs bootloader"
#   KARO_UUU_FLASH_CMD_bootloader = "FB: flash mmc0boot0 u-boot.bin"
#   KARO_UUU_FLASH_CMD_rootfs = "FB: flash -raw2sparse mmc0 image.wic.zst/*"
#
# Append a step to extend the script, remove one from the list
# to disable it, or override a command to change
# the flash behavior for a specific machine or image.
KARO_UUU_FLASH_STEPS ??= "rootfs bootloader"

# Fix-up GPT partition table. Default enabled for eMMC devices.
KARO_FLASH_FIX_GPT ?= "${@bb.utils.contains('MACHINE_FEATURES', 'emmc', '1', '0', d)}"

KARO_UUU_FLASH_STEPS:append = " ${@bb.utils.contains('KARO_FLASH_FIX_GPT', '1', 'fixgpt', '', d)}"

KARO_UUU_FLASH_CMD_fixgpt ?= "FB: ${KARO_UUU_UCMD}gpt rename mmc 0 1 boot"

do_create_flash_package[dirs] = "${DEPLOY_DIR_IMAGE}"

# Make sure the license files of all recipes in the dependency closure
# are available in LICENSE_DIRECTORY when the package is assembled.
do_create_flash_package[recrdeptask] += "do_populate_lic_deploy"

python () {
    # Schedule the flash script generation: image recipes (which have a
    # do_image_complete task) run it after the image is complete,
    # everything else runs it after do_unpack.
    after = "do_unpack"
    if d.getVarFlag('do_image_complete', 'task'):
        after = "do_image_complete do_unpack"
    bb.build.addtask('do_create_flash_package', 'do_build', after, d)
}

def do_copyfile (src, destdir):
    import shutil

    bb.note("Copying %s to %s" % (src, destdir))
    try:
        shutil.copy(src, os.path.join(destdir, os.path.basename(src)))
    except OSError as e:
        bb.fatal("Failed to copy %s to %s: %s" % (src, destdir, e))

def karo_uuu_flash_cmds(d):
    """
    Return the flash commands for the '### Flashing partitions' section
    of uuu.auto: one command per configured step from
    KARO_UUU_FLASH_STEPS, in list order.
    """
    cmds = []
    for step in (d.getVar('KARO_UUU_FLASH_STEPS') or '').split():
        cmd = (d.getVar('KARO_UUU_FLASH_CMD_%s' % step) or '').strip()
        if not cmd:
            continue
        cmds.append(cmd)
    return '\n'.join(cmds)

def karo_generate_uuu_script(d, extra_subs=None):
    """
    Render the uuu.auto.template from the layer into the flash package
    directory as uuu.auto. Available placeholders: $image, $machine,
    $flash_cmds and everything passed in extra_subs.
    """
    from string import Template

    if not d.getVar('KARO_UUU_FLASH_STEPS'):
        return

    img_dirname = d.getVar('KARO_PACKAGE_DIR')
    template_path = karo_layer_file(d, d.getVar('UUU_TEMPLATE_NAME'))
    uuu_auto_path = os.path.join(img_dirname, "uuu.auto")

    subs = {
        'image': d.getVar('BPN'),
        'machine': d.getVar('MACHINE'),
        'flash_cmds': karo_uuu_flash_cmds(d),
    }
    if extra_subs:
        subs.update(extra_subs)

    bb.utils.mkdirhier(img_dirname)

    # read uuu template
    f = open(template_path, 'r')
    uuu_template_string = f.read()
    f.close()

    # generate uuu auto script
    bb.note("Creating '%s' from '%s'" % (uuu_auto_path, template_path))
    try:
        with open(uuu_auto_path, 'w') as uuu_script:
            uuu_script.write(Template(uuu_template_string).substitute(subs))
    except OSError:
        bb.fatal('Unable to open %s' % (uuu_auto_path))

# Export the license manifests, the license texts and the README.md into
# the package directory, after all other package files have been
# assembled.
python do_export_package_licenses() {
    """
    Make the flash package directory self-contained with respect to
    licensing, so that it can be published as an archive:
    - export the license manifests into <KARO_PACKAGE_DIR>/licenses/
    - export the license texts of all recipes listed in the manifests
      into licenses/texts/ as one raw text file per distinct license
    - export additional license files (KARO_PACKAGE_LICENSE_FILES, e.g.
      vendor EULAs) into licenses/texts/
    - render the README.md from KARO_PACKAGE_README_TEMPLATE into the
      package directory
    """
    import glob
    import shutil
    from string import Template

    package_dir = d.getVar('KARO_PACKAGE_DIR')
    license_deploy_dir = d.getVar('LICENSE_DIRECTORY')
    licenses_dir = os.path.join(package_dir, 'licenses')
    texts_dir = os.path.join(licenses_dir, 'texts')

    # use the license manifests to gather all relevant recipes and
    # licenses. The license.manifest only exists for recipes with a
    # rootfs, so skip it if it is missing.
    link = d.getVar('IMAGE_LINK_NAME') or d.getVar('IMAGE_NAME') or d.getVar('BPN')
    manifest_paths = []
    for name in ('license.manifest', 'image_license.manifest'):
        paths = [os.path.realpath(p) for p in glob.glob(os.path.join(license_deploy_dir, '*', link + '*', name))]
        paths = [p for p in paths if os.path.isfile(p)]
        if not paths:
            bb.note("No '%s' found below '%s' for image '%s', skipping it" % (name, license_deploy_dir, link))
            continue
        manifest_paths.append(max(paths, key=os.path.getmtime))
    if not manifest_paths:
        bb.fatal("No license.manifest or image_license.manifest found below '%s' for image '%s'" % (license_deploy_dir, link))

    # recipes listed in the license manifests
    manifest_pns = []
    for manifest_path in manifest_paths:
        with open(manifest_path) as f:
            for line in f:
                if line.startswith('RECIPE NAME:'):
                    pn = line.split(':', 1)[1].strip()
                    if pn and pn not in manifest_pns:
                        manifest_pns.append(pn)

    # start from a clean slate so licenses of removed packages
    # disappear from the package
    bb.utils.remove(licenses_dir, recurse=True)
    bb.utils.mkdirhier(texts_dir)

    # export the license manifests; strip the FILES field from the
    # image_license.manifest, it only lists the files shipped in the
    # image and is not relevant for the flash package
    for manifest_path in manifest_paths:
        name = os.path.basename(manifest_path)
        if name == 'image_license.manifest':
            bb.note("Copying %s to %s (without FILES field)" % (manifest_path, licenses_dir))
            with open(manifest_path) as f, open(os.path.join(licenses_dir, name), 'w') as out:
                out.writelines(line for line in f if not line.startswith('FILES:'))
        else:
            do_copyfile(manifest_path, licenses_dir)

    for pn in manifest_pns:
        # do_populate_lic deploys the license files of a recipe to
        # ${LICENSE_DIRECTORY}/${SSTATE_PKGARCH}/${PN}/
        src_dirs = sorted(glob.glob(os.path.join(license_deploy_dir, '*', pn)))
        if not src_dirs:
            bb.fatal("No license files found for '%s' below '%s' (do_populate_lic missing?)" % (pn, license_deploy_dir))
        for src_dir in src_dirs:
            for f in sorted(os.listdir(src_dir)):
                if not f.startswith('generic_'):
                    # skips recipeinfo and the recipe's own license
                    # file, which duplicate a generic license text
                    continue
                # generic_<license> files are deployed from the shared
                # COMMON_LICENSE_DIR/LICENSE_PATH, so an existing file
                # with the same name has identical content
                if os.path.exists(os.path.join(texts_dir, f)):
                    continue
                do_copyfile(os.path.join(src_dir, f), texts_dir)
                # strip the 'generic_' prefix from the exported license file names
                if f.startswith('generic_'):
                    os.rename(os.path.join(texts_dir, f), os.path.join(texts_dir, f[len('generic_'):]))

    # Ship the LICENSE file of the layer in the top level directory of
    # the package.
    layer_license = os.path.realpath(os.path.join(d.getVar('THISDIR'), '..', '..', 'LICENSE'))
    if not os.path.isfile(layer_license):
        bb.fatal("Cannot find the LICENSE file of the layer at '%s'" % layer_license)
    do_copyfile(layer_license, package_dir)

    # additional license files, e.g. vendor EULAs
    for entry in (d.getVar('KARO_PACKAGE_LICENSE_FILES') or '').split():
        src, _, dest = entry.partition(':')
        src = src.strip()
        dst = os.path.join(texts_dir, dest.strip() or os.path.basename(src))
        if not os.path.isfile(src):
            bb.fatal("License file '%s' from KARO_PACKAGE_LICENSE_FILES not found" % src)
        bb.note("Copying %s to %s" % (src, dst))
        shutil.copyfile(src, dst)

    subs = {
        'package': d.getVar('BPN'),
        'machine': d.getVar('MACHINE'),
        'sbom': '%s-%s.spdx.json' % (d.getVar('BPN'), d.getVar('MACHINE')),
        'notes': (d.getVar('KARO_PACKAGE_LICENSE_NOTES') or '').strip(),
    }

    template_path = karo_layer_file(d, d.getVar('KARO_PACKAGE_README_TEMPLATE'))
    with open(template_path) as f:
        readme = Template(f.read()).substitute(subs)
    readme_path = os.path.join(package_dir, 'README.md')
    bb.note("Creating '%s' from '%s'" % (readme_path, template_path))
    with open(readme_path, 'w') as f:
        f.write(readme)
}
do_create_flash_package[postfuncs] += "do_export_package_licenses"

# Export the SBOM into the package directory. The postfuncs take
# effect wherever a do_create_image_sbom_spdx task exists.
python do_export_sbom() {
    machine = d.getVar('MACHINE')
    package_name = d.getVar('BPN')
    img_dirname = d.getVar('KARO_PACKAGE_DIR')

    bb.utils.mkdirhier(img_dirname)
    do_copyfile("%s/%s-%s.spdx.json" % \
        (d.getVar('SPDXIMAGEDEPLOYDIR'), package_name, machine), img_dirname)
}
do_create_image_sbom_spdx[postfuncs] += "do_export_sbom"
do_create_image_sbom_spdx_setscene[postfuncs] += "do_export_sbom"
