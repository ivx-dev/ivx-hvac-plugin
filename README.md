# The car's climate: view and presenter

| Folder | What |
|---|---|
| `view/` | the Qt view, one library: `CollapsedView` and `ExpandedView`, the two presentations every plugin has; expanded is `SimpleView` below 860 pixels and `FullView` from there on; `TemperatureDial` and `FanDial` (the screens of the two rotary encoders: `turn(by)`, `press()`). It draws and asks; it keeps no state |
| `presenter/state.h` | the climate's state: settings, and layers over them (power, AC MAX, front defrost, SYNC, AUTO), by the specification `steps/state-spec.md` of the subject. Plain C++. `tests/state_test.cpp` walks it: `build/state_test`, or `build/state_test all` for every state |
| `scene/` | the cabin's picture, shared with the Cabin plugin, and the seats' view. It knows neither plugin, everything in it is drawn new, and it only shows: `CarState` and `SeatState` are what the vehicle reports. `Scene`: windows, roof, wipers, mirrors, ambient light, beams, indicators. `SeatView`: a seat's ten movements, heating, ventilation, memory, easy entry |
| `tools/cabin_pack.py` | cuts a car's own cabin photograph into the pieces that move in it (`PhotoScene`): `tools/cabin_pack.py PICTURE assets/cars/test`. Photograph and pieces are not in the repository; without them the view draws a plain cabin (`Scene`) |
| `view/shaders/` | the air. One shader draws every stream, between two curves |
| `view/qml/Autumn.qml` | every colour of the view, from Nina's own page |
| `presenter/` | the climate's state and its rules |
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

    ./build.sh && ./build/hvac-host          # --help: which view, fan, temperature, a picture into a file
    ctest --test-dir build --output-on-failure
    ./shots.sh DIR                           # a picture of every view

Needs Qt 6.12. Shaders need a real graphics context: on the platform `offscreen` the air is not drawn.

Not there yet: the connection to KUKSA (now the presenter takes every request as done), the state machine (what a hand
on a control ends), the vehicle's own bounds, the plugin for the car.
