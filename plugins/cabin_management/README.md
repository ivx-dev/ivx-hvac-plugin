# Cabin (plugin 25, `system.cabin_management`)

How the two front seats stand and what is open, as the vehicle reports it, and a way to move it: the front windows, the roof, the
doors, trunk and hood, and their locks. A seat goes back and forward from here, along its line or with the car's dials once it is
touched; the rest of it has controls at the seat and is only shown. So are wipers, mirrors, lamps and seat heating.

A window, a door, the trunk or the hood is shut by its one-shot switch and never by writing a place, because the car's protection
against a trapped hand works on the switch; the roof goes by its switch both ways. A locked door or trunk is not opened. No other condition is built in: the vehicle and its tokens have the last word.

| Written by hand | What |
|---|---|
| `system/cabin_management/package.art` | the model. After a change: `scripts/generate` |
| `core/service.*` | what is asked to move, until it is there, refused, or stands still: plain C++, for the process and the host application |
| `apps/*/impl/` | the process and the view's node: they hand on |
| `qml/` | what a person sees; `Cabin.qml` is all that it knows of the process |

What it has of the vehicle and how it is built is in the repository's README.md.
