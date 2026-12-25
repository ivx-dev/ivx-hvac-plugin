# Climate (plugin 3, `system.hvac`)

The car's climate: a process that has the state and its rules, and the views for the card, the panel and the pane. It takes the
place of ivx-hmi's simple `plugins/hvac`: the same name, id, nodes, and for Nina the same messages. What it has of the vehicle, how
it is built and tested is in the repository's README.md.

| Written by hand | What |
|---|---|
| `system/hvac/package.art` | the model: Nina's part as it was, and below it the screen's. After a change: `scripts/generate` |
| `core/state.*`, `core/session.*` | the state machine, and it with a vehicle: plain C++, no Qt, no Theia |
| `core/climate.*` | both behind the plugin's own messages. The process runs it, and so does the host application |
| `apps/*/impl/` | the process and the view's node: they hand on |
| `qml/` | what a person sees; `Presenter.qml` is all that it knows of the process |
| `shaders/` | the air. `tools/shaders` makes `qml/air.*.qsb` of them, which are committed |
