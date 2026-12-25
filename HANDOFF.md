# Handoff: Climate and Cabin into the VM image (25 December 2026)

For the plugin integration team (theia builds the image; claudia, ivx and revisor take part). Written so that somebody who has read
nothing else can go on. Two plugins, one private repository, `ivx-dev/ivx-hvac-plugin`:

| | Climate | Cabin |
|---|---|---|
| name, id, package | `hvac`, 3, `system.hvac` | `cabin-management`, 25, `system.cabin_management` |
| recipe | `ivx-plugin-climate` | `ivx-plugin-cabin-management` |
| right to set | `ivx-plugin-climate-set` (10 signals) | `ivx-plugin-cabin-management-set` (24 signals) |
| reads | 28 signals | 58 signals |
| takes the place of | `ivx-plugin-hvac` of ivx-hmi | nothing |
| for Nina | ivx-hmi's messages and operations for `hvac`, unchanged | nothing yet |

**State:** the code is on `main`, tested on the build machine and in ivx-hmi's rig. **Bitbake has built neither with this commit as far as I
know, and neither has run in a guest.** ivx-image began a build with an earlier commit and had "nothing against them" at ivx-hmi 9309b65.

## 1. Put them into the image

Needed: ivx-hmi `9309b65` or later, meta-ivx `740966e` or later (class `ivx-plugin`), and access to the private repository.

1. Add the layer `yocto/` of this repository to `BBLAYERS`. It is `ivx-climate`, for the series `wrynose`; it needs `core`, `ivx`, `qt6-layer`.
2. In the local configuration (use this repository's `main`; `SRCREV_hmi` must be the image's own commit of ivx-hmi, or the package
   manager and IVI Core refuse the plugin):

        SRCREV_own:pn-ivx-plugin-climate = "<main of ivx-hvac-plugin>"
        SRCREV_own:pn-ivx-plugin-cabin-management = "<the same>"
        SRCREV_hmi:pn-ivx-plugin-climate = "<the image's ivx-hmi>"
        SRCREV_hmi:pn-ivx-plugin-cabin-management = "<the same>"
        # without access to the private repository: a clone on this machine
        # IVX_CLIMATE_GIT = "/path/to/ivx-hvac-plugin"
        # IVX_CLIMATE_PROTOCOL = "file"
        # Climate's picture of the cabin, see 2
        IVX_CLIMATE_CABIN = "/path/to/ivx-hvac-plugin/assets/cars/test"

3. Install `ivx-plugin-climate`, `ivx-plugin-climate-set`, `ivx-plugin-cabin-management`, `ivx-plugin-cabin-management-set`.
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

I do not know whether the guest's car has the seats, doors, trunk, hood, windows and roof. **That is the first thing to look at.**

## 4. What must hold

By the owner, 25 December 2026: "while the car is moving doors, trunk, locks can not change from ivx, only from physical actuators."
The rule is in ivx-hmi's `vehicle/link/Conditions.h`; Cabin tells the library how the car is and shows the same rule. The hood, and a
car that stands but is not parked, are held to it by ivx-controller, not by the owner's word. A seat has no condition.

Whatever can trap a hand is shut by its one-shot switch only, never by writing a position or "not open"; `tests/cabin_test.cpp` holds that.

## 5. Try it in the guest

1. Both cards are on Home, and both views open in the pane, under the tabs and over the middle. Over the middle, Climate shows the photographed cabin and not the drawn one.
2. Climate: temperature, fan and air of both sides, AC, AC MAX, front and rear defrost, recirculation, AUTO, SYNC. A value changed at the car's
   side is shown within a second. Restart the process: what was set is there again.
3. Cabin, parked: windows, roof (tilt, close, open, stop), each door, trunk, hood, lock and unlock.
4. Cabin, driving: door, trunk, hood and lock keys are grey, with the reason; opened at the car's side they are still shown. Windows, roof and
   seats go on. Then ready but not parked, and State Management stopped: as the table in section 3 says.
5. A seat: touch it over the middle, turn either dial (emulator F1 F3, F5 F7): 2 of 100 a notch. A press (F2, F6) or 10 s of rest lets go, and the
   left dial is the volume again. In the pane there are no dials, only touch.
6. Nina with the new Climate, claudia's list on s-94d243f6: "fan to 40" is answered with 43, as the car has it (seven steps); a temperature
   goes in halves; the passenger's fan can be set now; the rear is refused.
7. Memory: the image bounds each process at 64 MB, since neither asks for more. Measured in the rig, in tests of up to half a minute: at most
   13 MB for Climate and 24 MB for Cabin. The rig's own bound is 1 GB, so the image's bound itself is not tried.

## 6. Tested, and not

Tested at ivx-hmi `12cca4a`: nine local tests (state machine, both services, a real Databroker, rights, shaders, Nina's messages, a finger on every
view); in the rig with the real processes, IVI Core and Databroker the general test and one of our own for each plugin; the asking of the real State
Management. `check_addresses.py`: 0 problems.

Not tested: the recipes and the CMake build, any guest, the board, a car. Nina with this Climate (`scripts/with-nina`). The shell's own dials (the
function is called as the shell does). `home_test`, which may still expect the old climate's texts. The picture in an installed Climate: the rig
finds its folder, but its window shows the simple view, which has no picture. `nina-plugin-check`. State Management and a door in one run.

One stall is not explained: right after a rebuild, at a load of about 28, IVI Core once gave no answer to `show hvac` within 10 s, in both
climate tests. Not seen again.

## 7. Open, in order

| What | Who |
|---|---|
| build the two recipes, look at the guest's car (3), run 5 | theia, claudia |
| a fault in a recipe or a plugin | hvac, on s-94d243f6 (Climate) or s-51b22004 (Cabin) |
| **The lint is not clean:** both views choose between simple and full by their width (full from 860), as the owner decided; the base now wants `Simple.qml` and `Full.qml`, chosen by `model.room`. The choice is in `ExpandedView.qml` of Climate and `SeatView.qml` of Cabin | hvac |
| charging in Cabin: its limit, times, start and cable lock only shown, the two flaps opened when parked (the owner by way of ivx-controller, s-239a6e49). Not begun | hvac, when the owner says so |
| lock and unlock while standing but not parked: ivx-controller has asked | the owner |
| tools for Nina in Cabin | revisor, claudia; said on s-51b22004 first |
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
