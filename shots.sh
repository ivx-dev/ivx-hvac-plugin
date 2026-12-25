#!/bin/sh
# Pictures of every view into the folder given: shots.sh DIR
cd "$(dirname "$0")" || exit 1
shot() { name=$1; shift; build/hvac-host "$@" --seconds 1.2 --grab "$out/$name.png" || exit 1; }
out=$1; mkdir -p "$out"
shot full-all --view full --directions 7 --fan 5
shot full-cold --view full --directions 5 --fan 7 --degrees 18
shot full-warm --view full --directions 3 --fan 2 --degrees 27
shot simple --view simple --fan 4 --degrees 20
shot rotary --view rotary --fan 4 --degrees 25
shot rotary-pressed --view rotary --directions 7 --fan 4 --pressed
