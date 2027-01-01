#!/bin/sh
# packaging/climate.sh [IVX-CLIMATE]: lays what Nina reads of the climate into plugins/hvac/nina, as the image's recipe does
# (do_configure: ivx-climate's nina, unchanged), from the one commit that recipe pins (SRCREV_ivxclimate in
# yocto/recipes-ivx/ivx-climate-source.inc) and no other. IVX-CLIMATE: a checkout of ivx-dev/ivx-climate (default: beside this one).
# plugins/hvac/nina is ignored by git: nothing is left in git. Run it before packaging/package.sh for hvac.
set -eu
top=$(cd "$(dirname "$0")/.." && pwd -P)
climate=$(cd "${1:-$top/../ivx-climate}" && pwd -P)
commit=$(sed -n 's/^SRCREV_ivxclimate ??= "\([0-9a-f]\{40\}\)".*/\1/p' "$top/yocto/recipes-ivx/ivx-climate-source.inc")
[ -n "$commit" ] || { echo "no SRCREV_ivxclimate of 40 hex digits in yocto/recipes-ivx/ivx-climate-source.inc" >&2; exit 2; }
git -C "$climate" cat-file -e "$commit^{commit}" 2>/dev/null || { echo "$climate has no commit $commit: fetch it first" >&2; exit 2; }
git -C "$top" check-ignore -q plugins/hvac/nina || { echo "plugins/hvac/nina is not ignored by git" >&2; exit 2; }
rm -rf "$top/plugins/hvac/nina"
git -C "$climate" archive --prefix=plugins/hvac/ "$commit" nina | tar -x -C "$top"
echo "plugins/hvac/nina: ivx-climate $commit"
