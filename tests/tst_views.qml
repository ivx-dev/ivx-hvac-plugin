import QtQuick
import QtTest
import Climate
import ClimateHost

// A finger on the views: what it does to the presenter's state, and what the view then shows.
Item {
    id: root
    width: 1280; height: 400
    Component { id: full; FullView {} }
    Component { id: simple; SimpleView { width: 1280; height: 400 } }
    Component { id: left; Encoder { TemperatureDial {} } }
    Component { id: right; Encoder { FanDial {} } }

    TestCase {
        name: "Views"
        when: windowShown
        function init() {
            if (Presenter.sync) Presenter.toggleSync()
            Presenter.setTemperature(null, 22); Presenter.setFan(null, 3); Presenter.setAir(null, Presenter.Face)
        }
        function keys(item, test, found = []) {
            for (const child of item.children) {
                if (child instanceof Key && test(child)) found.push(child)
                keys(child, test, found)
            }
            return found
        }
        function test_mode_keys() {
            const view = createTemporaryObject(full, root)
            for (const [name, state] of [["recirculation", "recirculation"], ["rear", "rearDefrost"], ["front", "maxDefrost"], ["MAX", "maxCooling"]]) {
                const key = keys(view, k => k.glyph === name || k.small === name)[0]
                mouseClick(key); verify(Presenter[state], name); verify(key.active)
                mouseClick(key); verify(!Presenter[state], name); verify(!key.active)
            }
        }
        function test_one_side_only_and_sync() {
            const view = createTemporaryObject(full, root)
            const up = keys(view, k => k.glyph === "plus")
            mouseClick(up[0])
            compare(Presenter.left.temperature, 22.5); compare(Presenter.right.temperature, 22)
            mouseClick(keys(view, k => k.text === "SYNC")[0])
            compare(Presenter.right.temperature, 22.5)
            mouseClick(up[0]); compare(Presenter.right.temperature, 23)
        }
        function test_air_directions() {
            const view = createTemporaryObject(full, root)
            const face = keys(view, k => k.glyph === "face")[0], floor = keys(view, k => k.glyph === "floor")[0]
            mouseClick(floor); compare(Presenter.left.air, 3); compare(Presenter.right.air, 1)
            verify(face.active && floor.active)
            mouseClick(floor); mouseClick(face); compare(Presenter.left.air, 1)  // the last one stays
        }
        function test_maximum_puts_back() {
            Presenter.setTemperature(Presenter.left, 24); Presenter.setFan(Presenter.right, 2)
            Presenter.toggleMaxCooling()
            compare(Presenter.left.temperature, Presenter.minTemperature); compare(Presenter.right.fan, Presenter.maxFan)
            Presenter.toggleMaxDefrost(); compare(Presenter.left.air, Presenter.Screen); verify(!Presenter.maxCooling)
            Presenter.toggleMaxDefrost()
            compare(Presenter.left.temperature, 24); compare(Presenter.right.fan, 2); compare(Presenter.left.air, Presenter.Face)
        }
        function test_simple_slider() {
            const view = createTemporaryObject(simple, root)
            mousePress(view, 640, 159); mouseMove(view, 900, 159); mouseRelease(view, 900, 159)
            compare(Presenter.left.temperature, Presenter.maxTemperature); compare(Presenter.right.temperature, Presenter.maxTemperature)
        }
        function test_fan_bar() {
            const view = createTemporaryObject(full, root)
            const fans = keys(view, k => k.glyph === "fan")
            mouseClick(fans[1]); compare(Presenter.left.fan, 4); compare(Presenter.right.fan, 3)
            mouseClick(fans[0]); mouseClick(fans[0]); compare(Presenter.left.fan, 2)
        }
        function test_encoders() {
            const t = createTemporaryObject(left, root)
            mouseWheel(t, 198, 198, 0, 120); compare(Presenter.left.temperature, 22.5); compare(Presenter.right.temperature, 22)
            mouseClick(t, 198, 198); mouseWheel(t, 198, 198, 0, -120); compare(Presenter.right.temperature, 21.5)
            t.destroy(); wait(0)
            const f = createTemporaryObject(right, root)
            mouseWheel(f, 198, 198, 0, 120); compare(Presenter.left.fan, 4)
            mouseClick(f, 198, 198); mouseWheel(f, 198, 198, 0, 120); compare(Presenter.left.air, 3); compare(Presenter.left.fan, 4)
        }
        function test_nothing_moves_unseen() {
            const view = createTemporaryObject(full, root)
            const find = item => { for (const c of item.children) { if (c instanceof AirClock) return c; const f = find(c); if (f) return f } return null }
            const clock = find(view)
            tryVerify(() => clock.phase > 0)
            view.visible = false; wait(50)
            const at = clock.phase; wait(200); compare(clock.phase, at)
        }
    }
}
