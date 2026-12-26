# Climate (plugin 3, `system.hvac`)

The car's climate: a process that has the state and its rules, and the views for the card and the full view. It takes the
place of ivx-hmi's simple `plugins/hvac`: the same name, id, nodes, and for Nina the same messages, with more after them: she sets all that the screen does. What it has of the vehicle, how
it is built and tested is in the repository's README.md.

| Written by hand | What |
|---|---|
| `system/hvac/package.art` | the model: Nina's part (ivx-hmi's, and after it air flow and the cabin's switches), and below it the screen's. After a change: `scripts/generate` |
| `core/state.*`, `core/session.*` | the state machine, and it with a vehicle: plain C++, no Qt, no Theia |
| `core/climate.*` | both behind the plugin's own messages. The process runs it, and so does the host application |
| `apps/*/impl/` | the process and the view's node: they hand on |
| `now/` | `ivx-hvac-now`, installed in `/usr/bin`: the state as Nina reads it (`HvacControl.Now`), one line of JSON, for a check in a guest. It calls nothing else |
| `qml/` | what a person sees; `Presenter.qml` is all that it knows of the process |
| `shaders/` | the air. `tools/shaders` makes `qml/air.*.qsb` of them, which are committed |
