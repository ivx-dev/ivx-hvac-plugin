#!/bin/sh
# Pictures of every view into the folder given: shots.sh DIR
cd "$(dirname "$0")" || exit 1
shot() { name=$1; shift; build/hvac-host "$@" --seconds 1.2 --grab "$out/$name.png" || exit 1; }
out=$1; mkdir -p "$out"
for h in 326 400; do
  for w in 439 640 894 1100 1280; do shot expanded-$w-$h --view expanded --width $w --height $h --directions 7 --fan 5 --degrees 24; done
done
for w in 440 910 1280; do shot collapsed-$w --view collapsed --width $w --fan 4; done
shot cabin-all --directions 1 --fan 3 --state "leftWindow=50 rightWindow=100 sunroof=100 wiping=1 ambientOn=1 highBeam=1 leftIndicator=1 rightMirrorFolded=1"
shot cabin-unknown --width 910 --state "leftWindow=NaN sunroof=NaN driverRight=1"
for w in 455 910 1280; do shot seats-$w --view seats --width $w --state "driver.recline=80 driver.heatingCooling=100 passenger.heatingCooling=-100"; done
shot rotary --view rotary --fan 4 --degrees 25
shot rotary-pressed --view rotary --directions 7 --fan 4 --pressed
