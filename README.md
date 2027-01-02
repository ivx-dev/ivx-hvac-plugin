# The car's climate and its cabin: two plugins of IVX

| | id | What |
|---|---|---|
| [`plugins/hvac`](plugins/hvac/README.md) | 3, `system.hvac` | Climate. It takes the place of ivx-hmi's simple one: same name, nodes, and messages for Nina, and for her besides all that the screen sets |
| [`plugins/cabin_management`](plugins/cabin_management/README.md) | 25, `system.cabin_management` | Cabin: how the seats stand and what is open; windows, roof, doors, trunk, hood and locks to be moved, a seat back and forward; how it charges. Nina opens and closes the windows, the roof, the doors, the trunk and the hood |

Each is a plugin as ivx-hmi's `plugins/README.md` has it: a process with the state, which talks to the KUKSA Databroker, and a view in
IVI Core that shows that state and hands on what a finger asks.

**To put both into an image: [HANDOFF.md](HANDOFF.md).**

| Folder | What |
|---|---|
| `shared/` | what both have of the vehicle: `link.h`, `kuksa.*` (through ivx-hmi's `vehicle/link`), `cabin.h` (every signal of the cabin, VSS 6.0), `stand.*` (whether the car is parked, asked of State Management), `Told.h` (a change is told once). Each plugin has it as a link |
| `yocto/` | the layer for an image: a recipe for each plugin. The right to set something is a package of its own, `...-set`; without it everything is shown and nothing can be asked |
| `host/` | the application on the build machine: both views as they are, their services in the same process, and a simulated car (`sim.h`), also behind a real Databroker (`kuksa_car.*`) |
| `tests/` | see below. `tests/rig` are the tests that run in ivx-hmi's rig |
| `scripts/in-hmi` | puts both plugins into a checkout of ivx-hmi, uncommitted, to build and test them as the system does |
| `scripts/cabin-with-nina` | there: Nina herself opens and closes a window, the roof and the trunk, with State Management and a played car |
| `scripts/ci` | the tests of `ctest` on a bare Ubuntu, as GitHub runs them |
| `scripts/generate` | after a change of a `package.art`: what is made of it, with ivx-hmi's generator |
| `tools/cabin_pack.py` | cuts a car's own cabin photograph into the pieces that move in it (`PhotoScene`). Photograph and pieces are not in the repository: an image takes them of a folder on its build machine (`IVX_CLIMATE_CABIN` in the recipe), else Climate draws a plain cabin |
| `tools/shaders` | makes `plugins/hvac/qml/air.*.qsb` |

The plugin's place on the car's screen (1280 by 400; tabs 62 high, Nina 320 wide; ivx-hmi `system-ui/LayoutManager.h`):

| | Beside Nina | Nina small | |
|---|---|---|---|
| opened, the left window is free | 960 by 338 | 1280 by 338 | expanded: full |
| opened, navigation or a film on the left | 480 by 338 | 640 by 338 | expanded: simple |
| moved to the left by two fingers | 480 by 400 | 640 by 400 | expanded: simple; of Cabin one seat, or Doors, or Charging |
| a card on Home | 215 to 944 wide, 56 high | | collapsed |

Both plugins open as a full view, and two fingers to the left on it move it to the left window (`plugin.yaml`: a `pane` with `reach: full`, no `priority`: it takes that
place from nobody, and navigation, a film and the radio take it from it; `folded: stays`: swiped away it stays so until its tab); to the right it is whole again. `reach` needs an ivx-hmi that knows
it: an older one refuses the plugin. IVI Core decides how much room there is, and may change it while
the view is open. The root item says in `view` which one it shows, "simple" or "full". In the host the window's side is drawn, or a
size chosen.

The shell gives the car's two dials to an expanded view that asks for them. Cabin does when a finger touches a seat, until a press
or 10 s of rest: a turn moves that seat, 2 of 100 a notch. In the host F1 F2 F3 and F5 F6 F7 are the dials, as in the emulator.

    export IVX_HMI=...                       # a checkout of ivx-hmi, 48d541e or later; none: ../ivx-hmi
    export DATABROKER=...                    # the KUKSA Databroker 0.7.1, for one test and --databroker
    ./build.sh && ./build/hvac-host          # --help: which view, fan, temperature, a picture into a file
    ./build/hvac-host --view seats           # Cabin
    ./build/hvac-host --databroker $DATABROKER       # the same car, but through a real Databroker
    ./build/hvac-host --kuksa HOST:PORT      # a Databroker that runs, without tokens or TLS; nothing simulated
    ctest --test-dir build --output-on-failure

    scripts/in-hmi CHECKOUT && cd CHECKOUT   # a clone of ivx-hmi for this alone
    scripts/bazel test --lockfile_mode=off //tests/node-plugin:hvac_test //tests/node-plugin:hvac_own_test \
        //tests/node-plugin:cabin_management_test //tests/node-plugin:cabin_management_own_test \
        //vehicle:stand_test //tests/node-plugin:hvac_now_test

Needs Qt 6.12, nanopb, and gRPC with Protobuf. Shaders need a real graphics context: on the platform `offscreen` the air is not drawn.

| Test | What |
|---|---|
| `state`, `session` | the climate's state machine by its specification, and it with a vehicle that obeys, refuses, is silent or goes away. `build/state_test all` walks every state |
| `climate`, `cabin` | both services with the simulated car |
| `kuksa` | the same through a real Databroker |
| `scopes` | the rights in `yocto/` are those of the signals in the code, no more |
| `nina`, `shaders` | ivx-hmi's messages for Nina begin ours unchanged; Cabin's tools name each thing she opens as its service does, and a door of them brings its page; the committed shaders are those of `shaders/` |
| `views` | a finger and the dials on every view; at every width nothing lies on anything |

On every push and pull request GitHub runs all of these against one commit of ivx-hmi, both manifests, what Nina reads, and whether the generated files are as made ([the check](.github/workflows/check.yml); each run's summary names what did not run).

The catalogue has one word for where the air goes; the words for more than one (`MIDDLE_DOWN` and so on) are ours, and the
vehicle must know them. After a change of `plugins/cabin_management/nina/rules`, or of its messages: `plugins/build-rules cabin_management` in that checkout, and commit
`nina/rules/build`.

The cushion's own angle, a seat's memory and its easy entry are not in VSS 6.0: not shown in a car.

Not there yet: the vehicle's own bounds and travels (`plugins/hvac/core/state.h` and `shared/cabin.h` have stand-ins), the vehicle's own
automatic.

## Their packages

What the image's recipes make of them as `ivx-plugin-hvac` and `ivx-plugin-cabin-management` (the plugins' own places; not
`ivx-hvac-system` or `ivx-cabin-management-system`, which a bundle brings), made with the [ivx-sdk](https://github.com/ivx-dev/ivx-sdk)
that belongs to the car's software, and not signed: the fleet's release key signs them when they are published to its depot. One
`packaging/` serves both; SOURCE is the plugin's folder. ivx-hmi: `d744caa` or later (vehicle/link's search for Protobuf's files).

```sh
packaging/climate.sh /path/to/ivx-climate         # Nina's part of the climate, from the commit the recipe pins; nothing in git
packaging/package.sh SDK/environment-setup-corei7-64-agl-linux "$PWD/plugins/hvac" /path/to/ivx-hmi /path/to/build-hvac \
    hvac VERSION corei7_64 x86_64 "$(cat packaging/needs-hvac)" /path/to/out \
    "-DIVX_HVAC_VEHICLE=$(cat packaging/vehicle-hvac)" -DIVX_HVAC_NOW=OFF \
    --scope="$PWD/yocto/recipes-ivx/ivx-plugin-hvac/files/ivx-climate.scope"
packaging/package.sh SDK/environment-setup-corei7-64-agl-linux "$PWD/plugins/cabin_management" /path/to/ivx-hmi /path/to/build-cabin \
    cabin-management VERSION corei7_64 x86_64 "$(cat packaging/needs-cabin-management)" /path/to/out \
    "-DIVX_CABIN_VEHICLE=$(cat packaging/vehicle-cabin-management)" \
    --scope="$PWD/yocto/recipes-ivx/ivx-plugin-cabin-management/files/ivx-cabin.scope"
```

For the Raspberry Pi 4: `environment-setup-aarch64-agl-linux` and `aarch64 aarch64`. `VERSION` is the plugin's `plugin.yaml`'s.
`needs-*` is what the car must have, by the image's package names; `vehicle-*` is the recipes' `IVX_CLIMATE_VEHICLE` for each;
`--scope` gives each package its rights, the same word as the image's (`ivx-plugin-rights(hvac.…)`, `(cabin-management.…)`; not the
`-set` lists, which a car may be without). `-DIVX_HVAC_NOW=OFF`: `ivx-hvac-now` is `ivx-hvac-system`'s.
The units of today have an `ivx-hvac-system` without `ivx-plugin-rights(hvac.…)` and refuse the Climate package, as they should;
the next image brings it.
