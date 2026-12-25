SUMMARY = "The climate: process, view and Nina's part"
OWN = "hvac"
NODE = "hvac"
SCOPE = "ivx-climate"
require recipes-ivx/ivx-climate-source.inc
PV = "0.2+git"

EXTRA_OECMAKE += "'-DIVX_HVAC_VEHICLE=${IVX_CLIMATE_VEHICLE}'"

# What Nina reads of it is ivx-hmi's, unchanged.
do_configure:prepend() {
    rm -rf ${S}/plugins/hvac/nina
    cp -r ${UNPACKDIR}/hmi/plugins/hvac/nina ${S}/plugins/hvac/nina
}

# It stands in the place of ivx-hmi's simple climate, in the same folders: an image has one of the two.
RPROVIDES:${PN} = "ivx-plugin-hvac"
RREPLACES:${PN} = "ivx-plugin-hvac"
RCONFLICTS:${PN} = "ivx-plugin-hvac"
