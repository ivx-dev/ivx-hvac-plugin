# The car's climate: view and presenter

| Folder | What |
|---|---|
| `view/` | the Qt view, one library: `SimpleView` (the collapsed card), `FullView` (the expanded one), `TemperatureDial` and `FanDial` (the screens of the two rotary encoders: `turn(by)`, `press()`). It draws and asks; it keeps no state |
| `view/shaders/` | the air. One shader draws every stream, between two curves |
| `view/qml/Autumn.qml` | every colour of the view, from Nina's own page |
| `presenter/` | the climate's state and its rules |
| `host/` | the application on the build machine |
| `assets/cars/NAME/` | what belongs to one car model: `cabin.jpg`, 1280 wide. Not there: a plain cabin is drawn |
| `tests/` | a finger on the views |

    ./build.sh && ./build/hvac-host          # --help: which view, fan, temperature, a picture into a file
    ctest --test-dir build --output-on-failure
    ./shots.sh DIR                           # a picture of every view

Needs Qt 6.12. Shaders need a real graphics context: on the platform `offscreen` the air is not drawn.

Not there yet: the connection to KUKSA (now the presenter takes every request as done), the state machine (what a hand
on a control ends), the vehicle's own bounds, the plugin for the car.
