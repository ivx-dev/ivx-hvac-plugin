# The car's climate, and its cabin: views and presenters

| Folder | What |
|---|---|
| `view/` | the Qt view, one library: `CollapsedView` and `ExpandedView`, the two presentations every plugin has; expanded is `SimpleView` below 860 pixels and `FullView` from there on; `TemperatureDial` and `FanDial` (the screens of the two rotary encoders: `turn(by)`, `press()`). It draws and asks; it keeps no state |
| `presenter/state.h` | the climate's state: settings, and layers over them (power, AC MAX, front defrost, SYNC, AUTO), by the specification `steps/state-spec.md` of the subject. Plain C++. `tests/state_test.cpp` walks it: `build/state_test`, or `build/state_test all` for every state |
| `presenter/session.h` | that state with a vehicle: what is asked follows from the state; a report that nobody asked for is a hand in the car and counts as a finger; what is refused or not done in 3 s is taken back, or named while a mode holds it; the start and the store. Plain C++; `build/session_test` |
| `presenter/presenter.h` | the same for the view: properties, and a function for each control. `*Is` says how a value stands: reported, on its way, not known. `notice`: what did not come about, in words |
| `vehicle/` | `link.h`: what a presenter has of the vehicle. `signals.h`: every signal of both plugins (VSS 6.0), 48. `kuksa.h`: through the KUKSA Databroker. `sim.h`: a simulated car, and `kuksa_car.h`: it behind a real Databroker; both for the build machine only |
| `cabin/` | the Cabin plugin's view: the card on Home (what stands open), and expanded the seats. It only shows, and knows nothing of Climate |
| `scene/` | the cabin's picture, shared with the Cabin plugin, and the seats' view. It knows neither plugin, everything in it is drawn new, and it only shows: `CarState` and `SeatState` are what the vehicle reports, and `CabinReport` puts it there. `Scene`: windows, roof, wipers, mirrors, ambient light, beams, indicators. `SeatView`: a seat's ten movements, heating, ventilation, memory, easy entry |
| `tools/cabin_pack.py` | cuts a car's own cabin photograph into the pieces that move in it (`PhotoScene`): `tools/cabin_pack.py PICTURE assets/cars/test`. Photograph and pieces are not in the repository; without them the view draws a plain cabin (`Scene`) |
| `view/shaders/` | the air. One shader draws every stream, between two curves |
| `view/qml/Autumn.qml` | every colour of the view, from Nina's own page |
| `host/` | the application on the build machine |
| `assets/cars/NAME/` | what belongs to one car model: `cabin.jpg`, 1280 wide. Not there: a plain cabin is drawn |
| `tests/` | a finger on the views |

The plugin's place on the car's screen (1280 by 400; tabs 62 high, Nina 370 wide; ivx-hmi `system-ui/LayoutManager.h`):

| | Beside Nina | Nina small | |
|---|---|---|---|
| the pane at the left, its container | 455 by 400 | 640 by 400 | expanded: simple |
| the pane over the middle | 910 by 400 | 1280 by 400 | expanded: full |
| a card opened under the tabs | 894 by 326, beside the pane 439 by 326 | | expanded: full, simple |
| a card on Home | 215 to 894 wide, 56 high | | collapsed |

Over the middle the shell has a sign in each upper corner: 100 by 60 stay free. In the host the window's side is drawn, or a
size chosen.

    export IVX_HMI=...                       # a checkout of ivx-hmi; none: ../ivx-hmi. Its vehicle/link is compiled in
    export DATABROKER=...                    # the KUKSA Databroker 0.7.1, for one test and --databroker
    ./build.sh && ./build/hvac-host          # --help: which view, fan, temperature, a picture into a file
    ./build/hvac-host --databroker $DATABROKER       # the same car, but through a real Databroker
    ./build/hvac-host --kuksa HOST:PORT      # a Databroker that runs, without tokens or TLS; nothing simulated
    ctest --test-dir build --output-on-failure
    ./shots.sh DIR                           # a picture of every view

Needs Qt 6.12, and gRPC with Protobuf. Shaders need a real graphics context: on the platform `offscreen` the air is not drawn.

The catalogue has one word for where the air goes; the words for more than one (`MIDDLE_DOWN` and so on) are ours, and the
vehicle must know them. The cushion's own angle, a seat's memory and its easy entry are not in VSS 6.0: not shown in a car.

Not there yet: the vehicle's own bounds and travels (`signals.h` and `state.h` have stand-ins), a token and TLS (the link has
both, the host does not use them), the vehicle's own automatic, and the plugins as the car installs them.
