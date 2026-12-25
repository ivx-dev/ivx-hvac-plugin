#!/bin/sh
# Builds the host application under a memory bound. QT and CMAKE may be given.
cd "$(dirname "$0")" && exec systemd-run --user --scope -q -p MemoryMax=8G -- sh -c '
  cmake=${CMAKE:-/bigdata/work/hvac/tools/bin/cmake}
  $cmake -S . -B build -G Ninja ${IVX_HMI:+-DIVX_HMI=$IVX_HMI} ${DATABROKER:+-DDATABROKER=$DATABROKER} -DCMAKE_PREFIX_PATH=${QT:-/bigdata/work/qt6-host/install} && $cmake --build build -j3'
