SUMMARY = "The cabin: seats, windows, roof, doors and locks. Process and view"
OWN = "cabin_management"
NODE = "cabin-management"
SCOPE = "ivx-cabin"
require recipes-ivx/ivx-climate-source.inc
PV = "0.1+git"

EXTRA_OECMAKE += "'-DIVX_CABIN_VEHICLE=${IVX_CLIMATE_VEHICLE}'"
