# Handoff: Climate and Cabin into the VM image (26 December 2026)

For the plugin integration team (theia builds the image; claudia, ivx and revisor take part). Written so that somebody who has read
nothing else can go on. Two plugins, one private repository, `ivx-dev/ivx-hvac-plugin`:

| | Climate | Cabin |
|---|---|---|
| name, id, package | `hvac`, 3, `system.hvac` | `cabin-management`, 25, `system.cabin_management` |
| recipe | `ivx-plugin-hvac` | `ivx-plugin-cabin-management` |
| from the bundle alone, never from the marketplace: what it may read, and the cabin's picture | `ivx-hvac-system` | `ivx-cabin-management-system` |
| right to set | `ivx-hvac-system-set` (10 signals) | `ivx-cabin-management-system-set` (28 signals) |
| reads | 28 signals | 76 signals |
| takes the place of | `ivx-plugin-hvac` of ivx-hmi | nothing |
| for Nina | ivx-hmi's messages and operations for `hvac`, unchanged, and after them all that the screen sets: air flow, recirculation, both defrosters, power, automatic, sync, maximum defrost. Her tools for these are not in ivx-hmi's `nina/` yet | `cabin_now`, `cabin_open`, `cabin_close`: the windows, the roof, and since 0.4.0 the doors, the trunk and the hood, all the way. The locks she only reads |

**State:** the code is on `main`, tested on the build machine and in ivx-hmi's rig. **Bitbake has built neither with this commit as far as I
know, and neither has run in a guest.** ivx-image began a build with an earlier commit and had "nothing against them" at ivx-hmi 9309b65.

## 1. Put them into the image

Needed: ivx-hmi `32259cb` or later (the tips for the layout; the plugins themselves were last tested in its rig at `48d541e`), meta-ivx `740966e` or later (class `ivx-plugin`), and access to the private repository.

1. Add the layer `yocto/` of this repository to `BBLAYERS`. It is `ivx-climate`, for the series `wrynose`; it needs `core`, `ivx`, `qt6-layer`.
2. In the local configuration (use this repository's `main`; `SRCREV_hmi` must be the image's own commit of ivx-hmi, or the package
   manager and IVI Core refuse the plugin):

        SRCREV_own:pn-ivx-plugin-hvac = "<main of ivx-hvac-plugin>"
        SRCREV_own:pn-ivx-plugin-cabin-management = "<the same>"
        SRCREV_hmi:pn-ivx-plugin-hvac = "<the image's ivx-hmi>"
        SRCREV_hmi:pn-ivx-plugin-cabin-management = "<the same>"
        # without access to the private repository: a clone on this machine
        # IVX_CLIMATE_GIT = "/path/to/ivx-hvac-plugin"
        # IVX_CLIMATE_PROTOCOL = "file"
        # Climate's picture of the cabin, see 2
        IVX_CLIMATE_CABIN = "/path/to/ivx-hvac-plugin/assets/cars/test"

3. Install `ivx-plugin-hvac`, `ivx-hvac-system-set`, `ivx-plugin-cabin-management`, `ivx-cabin-management-system-set`. Each plugin brings its
   `-system` package. ivx-hmi's recipe must not make its own `ivx-plugin-hvac`: no `climate` in its PACKAGECONFIG.
4. Leave out `ivx-plugin-hvac` and the package with the old climate's right to set (`ivx-hvac-set.scope`): with it there are two
   writers for the same signals, and the check refuses the image.
5. The tokens are made by the image's `mint-vehicle-tokens` of `/etc/ivx/vehicle/ivx-{climate,cabin}[-set].scope`. The processes look for
   the Databroker at `127.0.0.1:55555`; another place: `IVX_CLIMATE_VEHICLE` (`yocto/recipes-ivx/ivx-climate-source.inc`).

**Back again:** take out the four packages, put `ivx-plugin-hvac` and its set package in. Climate keeps what a person has set in
`/var/lib/ivx-plugin-state/hvac/climate`; the old plugin does not read it.

## 2. The picture

The owner looked at Climate with the photographed cabin on 25 December 2026: "this is the right image". It shows its maker's emblem, so it is
in no repository. `IVX_CLIMATE_CABIN` names the folder on the build machine, with `cabin`, `front`, `heat`, `inner`, `mirror` and
`wiper.png`; the recipe installs them in `/usr/share/ivx/cars/cabin`. Without it the build does not fail: Climate **draws a plain cabin**, and
that is not what the owner wants to see. An image with the picture stays on this machine and the rig; for anybody else the owner is asked.

## 3. What the guest has to have

| What | Else |
|---|---|
| KUKSA Databroker with the signals of the four `.scope` files in its catalogue, and the four combined words of `AirDistribution` (meta-ivx-emu `a6f56f8` has them) | what is missing is "not known" |
| a simulated car that **reports** these signals | the views show nothing but "not known" |
| the same car **carries out** what is asked: position, `IsOpen`, `IsLocked`, and the switches (`ONE_SHOT_CLOSE`, `INACTIVE`; the roof also `ONE_SHOT_OPEN`, `TILT_UP`, `TILT_DOWN`) | "Refused" at once, or "Not done" after 3 s (doors 10 s) |
| Theia's State Management, and something that tells it whether the car is parked | no door, trunk, hood or lock can be asked for, and no window or roof opened |
| OpenGL (ES) for the air and the picture | both are shaders; on the software renderer they are missing |

**New with charging: Cabin reads twelve signals more** (`Vehicle.Powertrain.TractionBattery.StateOfCharge.{Displayed,Current}`, `.Charging.*`,
and `Vehicle.Powertrain.FuelSystem.IsFuelPortFlapOpen`; `tests/rig/signals.json` has them all). A car that does not say them shows "Not known".

**New with the rear windows: Cabin reads and sets four signals more** (`Vehicle.Cabin.Door.Row2.{DriverSide,PassengerSide}.Window.{Position,Switch}`), so
its two scope files are to be taken anew. The view has them from 860 px of width on; the narrow one leaves them out, by the owner's word.

**Cabin 0.4.8:** Nina opens and closes a window partway (`to_percent` of `CabinOpen` and `CabinClose`); no signal is new. Less open than it is goes by
the one-shot switch, never by a position. A seat is never moved by voice: the owner's rule.

**New with the child lock (Cabin 0.4.6): Cabin reads two signals more** (`Vehicle.Cabin.Door.Row2.{DriverSide,PassengerSide}.IsChildLockActive`): `ivx-cabin.scope` is to be
taken anew, and the car has to say them. Until then they are "not known", and Nina opens a rear door as if it had no child lock.

**New with the layout (IVX-HMI 20.11c):** both plugins open as a full view (`plugin.yaml`: `full` with `head: false`, `edge: true`), and since Climate 0.3.3 and Cabin 0.4.4
have a `pane` too, with `reach: full`: a swipe to the left brings it there. **These need an ivx-hmi with `reach` (`ivi-core/README.md`); an older IVI Core refuses both plugins, "unknown key".** IVI Core gives them their room, and each says in the property `view` of its root item what it shows, "simple" or "full"; the shell's line `layout` in the
journal has it. Climate's full view needs 320 of height, the shell gives it 338; with the bench's arrows (`IVX_POINTER=1`) it is 287, and there
the driver's fan keys lie on the power key.

**The card of Climate stands still:** beside each temperature a figure with three arrows, and those lit are where the air goes.

By its sources (meta-ivx-emu main, `flexgw-start.json`) the guest's car has the seats, doors, trunk, hood, all four windows and the roof; not tried in a guest.

## 4. What must hold

By the owner, 25 December 2026: "while the car is moving doors, trunk, locks can not change from ivx, only from physical actuators."
The rule is in ivx-hmi's `vehicle/link/Conditions.h`; Cabin tells the library how the car is and shows the same rule. A car that stands but
is not parked counts as moving, for all of it (the owner to ivx-controller, the same day). A seat has no condition.

Whatever can trap a hand is shut by its one-shot switch only, never by writing a position or "not open"; `tests/cabin_test.cpp` holds that.

## 5. Try it in the guest

1. Both cards are on Home, and both views open in the middle, under the tabs: full where the left is free or has the radio, simple beside navigation or a film.
   In the full view Climate shows the photographed cabin and not the drawn one.
2. Climate: temperature, fan and air of both sides, AC, AC MAX, front and rear defrost, recirculation, AUTO, SYNC. A value changed at the car's
   side is shown within a second. Restart the process: what was set is there again.
3. Cabin, parked: windows, roof (tilt, close, open, stop), each door, trunk, hood, lock and unlock.
4. Cabin, driving: door, trunk, hood and lock keys are grey, with the reason; opened at the car's side they are still shown. Windows, roof and
   seats go on. Then ready but not parked, and State Management stopped: as the table in section 3 says.
5. A seat: touch it, turn either dial (emulator F1 F3, F5 F7): 2 of 100 a notch. A press (F2, F6) or 10 s of rest lets go, and the
   left dial is the volume again.
6. Cabin, Charging: level, limit, timer, cable, both flaps, as the car says them; nothing there can be set.
7. Nina: "close my window", "open the roof", "close all the windows", "close the front windows" (one call, and each window's own end in the answer), "open the rear left window", "open the window halfway" (she does
   nothing and says that she can only open it all the way), "is the trunk open?". Parked: "open the door" (the driver's), "open the trunk", "close all the doors"; the page
   Doors comes up by itself, with a Nina and an ivx-hmi that have `attention`. Then the trunk locked, driving, ready, and State Management silent: she says which it is and nothing moves.
8. Nina with the new Climate, claudia's list on s-94d243f6: "fan to 40" is answered with 43, as the car has it (seven steps); a temperature
   goes in halves; the passenger's fan can be set now; the rear is refused.
9. Memory: the image bounds each process at 64 MB, since neither asks for more. Measured in the rig, in tests of up to half a minute: at most
   13 MB for Climate and 24 MB for Cabin. The rig's own bound is 1 GB, so the image's bound itself is not tried.

## 6. Tested, and not

Tested at ivx-hmi `48d541e`: nine local tests (state machine, both services, a real Databroker, rights, shaders, Nina's messages, a finger on every
view); in the rig with the real processes, IVI Core and Databroker the general test and one of our own for each plugin; the asking of the real State
Management. With the real Nina (nina-car's main, her language model and the car played): the general checks for both plugins, `nina-check` for Cabin,
and `scripts/cabin-with-nina`: with State Management itself she opens and closes the roof and a window, and says each refusal. The lint is clean for both.

Since 0.4.0 (29 December 2026) `scripts/cabin-with-nina` has the trunk too, and has not been run with it.

Not tested: the recipes and the CMake build, any guest, the board, a car. What Nina's own model makes of the words. Nina's deeds with this Climate: ivx-hmi's own test of
them (`own/hvac_nina.cpp`) looks for a text of the old view and ends there. The shell's own dials (the
function is called as the shell does). `home_test`, which may still expect the old climate's texts. The picture in an installed Climate: the rig
finds its folder, but its window shows the simple view, which has no picture. State Management and a door in one run.

One stall is not explained: right after a rebuild, at a load of about 28, IVI Core once gave no answer to `show hvac` within 10 s, in both
climate tests. Not seen again.

## 7. Open, in order

| What | Who |
|---|---|
| build the two recipes, look at the guest's car (3), run 5 | theia, claudia |
| a fault in a recipe or a plugin | hvac, on s-94d243f6 (Climate) or s-51b22004 (Cabin) |
| Both views choose between simple and full by their width (full from 860), as the owner decided; the base offers `model.room` for it. The choice is in `ExpandedView.qml` of Climate and `SeatView.qml` of Cabin | hvac |
| Nina in Cabin: the count of her words on an image; the window of the seat that asks (now the driver's) | claudia; revisor |
| ivx-hmi's `own/hvac_nina.cpp` for this Climate's view | hvac |
| "Stand-in: not this car's air" lies over the roof while the car is a simulated one; it goes with `IVX_VEHICLE_KIND=vehicle` | the owner, whether it may move |
| real travels and bounds (`plugins/hvac/core/state.h`, `shared/cabin.h`), the vehicle's own automatic, whether `INACTIVE` stops a one-shot movement | with a real car |
| the smart seat adjustment | the seat team, next release |

## 8. Commands and traps

    ./build.sh && ctest --test-dir build --output-on-failure     # README.md: IVX_HMI, DATABROKER; under 8 GB, -j3
    ./build/hvac-host --view expanded                            # both views without a guest; --help
    scripts/in-hmi CHECKOUT                                      # into a clone of ivx-hmi for this alone, then its rig (README.md)
    scripts/generate CHECKOUT                                    # after a change of a package.art

- `scripts/in-hmi` replaces `plugins/hvac` in the checkout: use a throw-away clone, and commit nothing of it. ivx-hmi is public.
- A changed signal: `build/scopes yocto/recipes-ivx tests/rig write` makes the rights anew, else the test `scopes` fails.
- Do not take `ca15ca0` (shuts by position) nor `c8a80f6` or `12bca5a` (every door refused on the current base).
- `SRCREV_own` is a name that the Navigation recipe has too: set it for each recipe.

## 9. Not to be touched or told

The repository is private: nothing of it goes into a public repository, a page or another service. The car maker's name is written nowhere,
in no commit message either. The picture is never committed. The owner's own guest and the provisioned images are not touched.
