SUMMARY = "The climate: process, view and Nina's part"
OWN = "hvac"
NODE = "hvac"
SCOPE = "ivx-climate"
require recipes-ivx/ivx-climate-source.inc
PV = "0.2+git"
# r1: the system part says the rights it was built with, and the plugin asks for them: 0.3.3 was on a unit without that word.
PR = "r1"

EXTRA_OECMAKE += "'-DIVX_HVAC_VEHICLE=${IVX_CLIMATE_VEHICLE}'"

# What Nina reads of it is ivx-climate's, unchanged.
do_configure:prepend() {
    rm -rf ${S}/plugins/hvac/nina
    cp -r ${UNPACKDIR}/ivxclimate/nina ${S}/plugins/hvac/nina
}

# ivx-hmi's simple climate is removed (26 December 2026): this is the car's climate, and the only ivx-plugin-hvac.

# The car model's own cabin behind the climate: a folder on the build machine that tools/cabin_pack.py has made. It is a photograph with
# its maker's emblem, so it is in no repository, and an image with it goes to nobody else without the owner's word. Empty: a plain cabin
# is drawn.
IVX_CLIMATE_CABIN ??= ""
do_install[file-checksums] += "${@' '.join(d.getVar('IVX_CLIMATE_CABIN') + '/' + n + '.png:True' for n in d.getVar('IVX_CLIMATE_PIECES').split()) if d.getVar('IVX_CLIMATE_CABIN') else ''}"
IVX_CLIMATE_PIECES = "cabin front heat inner mirror wiper"
do_install:append() {
    if [ -n "${IVX_CLIMATE_CABIN}" ]; then
        for piece in ${IVX_CLIMATE_PIECES}; do
            install -D -m 0644 ${IVX_CLIMATE_CABIN}/$piece.png ${D}${datadir}/ivx/cars/cabin/$piece.png
        done
    fi
}
# Never in the plugin's package, which the marketplace has for everybody.
FILES:${SYSTEM} += "${datadir}/ivx/cars"
# ivx-hvac-now: Climate's state as Nina reads it, for a check in the guest (plugins/hvac/now).
FILES:${SYSTEM} += "${bindir}/ivx-hvac-now"
