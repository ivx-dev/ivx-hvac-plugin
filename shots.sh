#!/bin/sh
# Pictures of every view into the folder given: shots.sh DIR
cd "$(dirname "$0")" || exit 1
shot() { name=$1; shift; build/hvac-host "$@" --seconds 1.2 --grab "$out/$name.png" || exit 1; }
out=$1; mkdir -p "$out"
for h in 338 400; do
  for w in 455 640 910; do shot simple-$w-$h --view simple --width $w --height $h --fan 4 --degrees 23; done
  for w in 910 1100 1280; do shot full-$w-$h --view full --width $w --height $h --directions 7 --fan 5 --degrees 24; done
done
shot full-640 --view full --width 640 --directions 7 --fan 5
shot collapsed-910 --view collapsed --width 910 --fan 4
shot rotary --view rotary --fan 4 --degrees 25
shot rotary-pressed --view rotary --directions 7 --fan 4 --pressed
