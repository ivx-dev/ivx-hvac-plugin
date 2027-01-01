# What both recipes share: the sources, and a plugin built alone against ivx-hmi's (CMakeLists.txt of each plugin).
#   OWN: its folder below plugins/. NODE: its name on the device. SCOPE: the names of its rights, files/${SCOPE}*.scope
HOMEPAGE = "https://github.com/ivx-dev/ivx-hvac-plugin"
LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://LICENSE;md5=86d3f3a95c324c9479bd8986968f4327"

# The repository is private: a build that has no access to it names a clone of its own.
IVX_CLIMATE_GIT ??= "github.com/ivx-dev/ivx-hvac-plugin.git"
IVX_CLIMATE_PROTOCOL ??= "https"
# SRCREV_own and SRCREV_hmi are the image's. That of hmi is the image's own commit of ivx-hmi, its lock's: IVI Core refuses a view of
# another interface.
SRC_URI = "git://${IVX_CLIMATE_GIT};protocol=${IVX_CLIMATE_PROTOCOL};branch=main;name=own;destsuffix=own \
           git://github.com/ivx-dev/ivx-hmi.git;protocol=https;branch=main;name=hmi;destsuffix=hmi \
           git://github.com/ivx-dev/ivx-climate.git;protocol=https;branch=main;name=ivxclimate;destsuffix=ivxclimate \
           file://${SCOPE}.scope file://${SCOPE}-set.scope"
# Both are in the version: the package has parts of ivx-hmi's (what Nina reads of the climate, the common code), and two contents
# never have one version.
SRCREV_FORMAT = "own_hmi_ivxclimate"
# What Nina has of the climate (its messages and nina/) is ivx-climate's, public; since 26 December 2026 no longer ivx-hmi's.
# Not SRCREV_climate: ivx's build-image gives that name to this repository's own commit.
SRCREV_ivxclimate ??= "6cf4ea4a93af4939ac78bbab5bf7b138782838bb"
S = "${UNPACKDIR}/own"
OECMAKE_SOURCEPATH = "${S}/plugins/${OWN}"

# ivx-plugin (meta-ivx 740966e or later): the package runs with the base that it was built against and with no other.
inherit qt6-cmake pkgconfig python3native ivx-plugin

DEPENDS = "qtbase qtbase-native qtdeclarative qtdeclarative-native theia-node artheia-native nanopb-generator-native \
           protobuf-native nanopb-runtime grpc grpc-native protobuf"

IVX_CLIMATE_VEHICLE ??= "IVX_VEHICLE_BROKER=127.0.0.1:55555;IVX_VEHICLE_BROKER_CA=/etc/kuksa-val/CA.pem;IVX_VEHICLE_BROKER_NAME=localhost;\
IVX_VEHICLE_BROKER_TOKEN=/etc/ivx/vehicle/${SCOPE}.token;IVX_VEHICLE_BROKER_ACTUATE=/etc/ivx/vehicle/${SCOPE}-set.token"
EXTRA_OECMAKE += "-DIVX_HMI=${UNPACKDIR}/hmi"

do_install:append() {
    install -D -m 0644 -t ${D}${sysconfdir}/ivx/vehicle ${UNPACKDIR}/${SCOPE}.scope ${UNPACKDIR}/${SCOPE}-set.scope
}

# The plugin's package comes from the marketplace too, so it has files in the plugin's own places alone. What it may read of the vehicle is
# ivx-NODE-system: a bundle brings it, never the marketplace, and a car without it refuses the plugin.
# The right to set something is a package of its own: an image for a real vehicle leaves it out until its gate, and then everything is
# shown and nothing can be asked.
SYSTEM = "ivx-${NODE}-system"
PACKAGES = "${PN}-dbg ${SYSTEM}-set ${SYSTEM} ${PN}"
SUMMARY:${SYSTEM} = "What the bundle brings for the plugin ${NODE}: what it may read of the vehicle"
FILES:${SYSTEM} = "${sysconfdir}/ivx/vehicle/${SCOPE}.scope"
SUMMARY:${SYSTEM}-set = "What the plugin ${NODE} may set in the vehicle"
FILES:${SYSTEM}-set = "${sysconfdir}/ivx/vehicle/${SCOPE}-set.scope"
RDEPENDS:${SYSTEM}-set = "${SYSTEM}"
FILES:${PN} = "${datadir}/ivx/plugins/${NODE} ${libexecdir}/ivx/${NODE} ${nonarch_libdir}/tmpfiles.d/ivx-plugin-${NODE}.conf \
               ${nonarch_libdir}/theia/tree.d/ivx-${NODE}.json"
RDEPENDS:${PN} = "ivx-system-ui ${SYSTEM}"
# The view is in the plugin's folder, not below libdir (ivx-hmi ivi-core/README.md).
INSANE_SKIP:${PN} += "libdir"
INSANE_SKIP:${PN}-dbg += "libdir"
# The other source tree is outside of S, and its folder must not be in what is built.
DEBUG_PREFIX_MAP:append = " -ffile-prefix-map=${UNPACKDIR}/hmi=${TARGET_DBGSRC_DIR}/hmi"
