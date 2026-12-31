# Cabin (plugin 25, `system.cabin_management`)

How the two front seats stand and what is open, as the vehicle reports it, and a way to move it: the four windows (the rear ones only in the full view), the roof, the
doors, trunk and hood, and their locks. A seat goes back and forward from here, along its line or with the car's dials once it is
touched; the rest of it has controls at the seat and is only shown. So are wipers, mirrors, lamps and seat heating, and on a page of its own
how the car charges, with its cable and the two flaps.

Nina reads, opens and closes the windows, the roof, the doors, the trunk and the hood (`CabinOpeningControl`, `nina/`), all the way or a window partway ("a bit", "10%"), when a
person asks, by the same rules as a finger; all windows, the front or the rear ones in one deed too, and all four doors to close, each by its own rules and with its own end in the answer. Whether a door or the trunk is locked she only reads; locks and charging are not hers to
move, and a seat never is: it presses on a person who may then not be able to say stop (the owner, 31 December 2026). Each of her deeds is settled by what the car reports, and a finger or a hand at the car's own switch overtakes it. When it is not to be
she is told why: the car moves, is not parked, or nobody says whether it is; it is locked; its child lock is on; the car did not do it. Her deed on a door, the
trunk or the hood brings the page Doors onto the screen (`attention` in `plugin.yaml`; an older Nina leaves it out).

A window, a door, the trunk or the hood is shut by its one-shot switch and never by writing a place, because the car's protection
against a trapped hand works on the switch; the roof goes by its switch both ways.

While the car moves, doors, trunk and locks can be changed by the car's own controls only and are read-only here: the owner's rule. The
hood is held to it as well, and so is a car that stands ready to drive, or of which it is not known; and while it is not known, no window
and no roof is opened. The table is the system's (ivx-hmi `vehicle/link/Conditions.h`), and Theia's State Management says how the car is
(`shared/stand.h`). A seat has no such condition. A locked door or trunk is not opened; where the car does not say whether it is locked, Nina leaves it shut. A door that was being shut is opened only after a second look at its locks. A rear door whose child lock is on is not opened by Nina, whom a child can ask;
a finger on the page opens it, and where the car does not say that lock it does not count. The vehicle and its tokens have the last word.

| Written by hand | What |
|---|---|
| `system/cabin_management/package.art` | the model. After a change: `scripts/generate` |
| `core/service.*` | what is asked to move, until it is there, refused, or stands still: plain C++, for the process and the host application |
| `apps/*/impl/` | the process and the view's node: they hand on |
| `nina/` | her tools, prompt and rules; `rules/build` is made of them |
| `qml/` | what a person sees; `Cabin.qml` is all that it knows of the process |

What it has of the vehicle and how it is built is in the repository's README.md.
