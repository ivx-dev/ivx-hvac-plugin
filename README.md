# The car's climate: view and presenter

| Folder | What |
|---|---|
| `view/` | the Qt view, one library: `CollapsedView` (on Home), `SimpleView`, `FullView`, `TemperatureDial` and `FanDial` (the screens of the two rotary encoders: `turn(by)`, `press()`). It draws and asks; it keeps no state |
| `view/shaders/` | the air. One shader draws every stream, between two curves |
| `view/qml/Autumn.qml` | every colour of the view, from Nina's own page |
| `presenter/` | the climate's state and its rules |
| `host/` | the application on the build machine |
| `assets/cars/NAME/` | what belongs to one car model: `cabin.jpg`, 1280 wide. Not there: a plain cabin is drawn |
| `tests/` | a finger on the views |

The plugin's place on the car's screen (1280 by 400; tabs 62 high, Nina 370 wide; ivx-hmi `system-ui/LayoutManager.h`):

| | Beside Nina | Nina small | View |
|---|---|---|---|
| a card on Home | about 445 by 56 | | collapsed |
| the pane, half | 455 | 640 | simple |
| all of it | 910 | 1280 | full; at 910 also simple |

400 high in the pane at the left, 338 as a card opened under the tabs. In the host the window's side is drawn, or a size chosen.

    ./build.sh && ./build/hvac-host          # --help: which view, fan, temperature, a picture into a file
    ctest --test-dir build --output-on-failure
    ./shots.sh DIR                           # a picture of every view

Needs Qt 6.12. Shaders need a real graphics context: on the platform `offscreen` the air is not drawn.

Not there yet: the connection to KUKSA (now the presenter takes every request as done), the state machine (what a hand
on a control ends), the vehicle's own bounds, the plugin for the car.
