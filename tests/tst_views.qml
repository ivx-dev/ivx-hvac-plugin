import QtQuick
import QtTest
import Climate
import ClimateHost

// A finger on the views: what it does to the presenter's state, and what the view then shows.
Item {
    id: root
    width: 1280; height: 400
    Component { id: full; FullView { width: 1280; height: 400 } }
    Component { id: simple; SimpleView { width: 455; height: 338 } }
    Component { id: expanded; ExpandedView { height: 400 } }
    Component { id: collapsed; CollapsedView {} }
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
        function all(item, test, found = []) {
            for (const child of item.children) { if (test(child)) found.push(child); all(child, test, found) }
            return found
        }
        // every control is inside and none lies on another, at every width it is made for and both heights
        function test_layout_data() {
            const rows = []
            for (const [name, view, from, to] of [["simple", simple, 439, 860], ["full", full, 860, 1280]])
                for (const height of [326, 400]) rows.push({tag: name + " " + height, view: view, from: from, to: to, height: height})
            return rows
        }
        function test_layout(data) {
            const view = createTemporaryObject(data.view, root, {height: data.height})
            for (let w = data.from; w <= data.to; w += 5) {
                view.width = w
                waitForRendering(view)  // the rows are laid out before a frame
                const boxes = all(view, i => i instanceof Key || i instanceof Track).map(i => ({i: i, r: i.mapToItem(view, Qt.rect(0, 0, i.width, i.height))}))
                verify(boxes.length > 5)
                for (const {i, r} of boxes)
                    verify(r.x >= 0 && r.y >= 0 && r.x + r.width <= w + 0.5 && r.y + r.height <= data.height + 0.5, `${w}: ${i.glyph}${i.text} at ${r}`)
                for (let a = 0; a < boxes.length; ++a) for (let b = a + 1; b < boxes.length; ++b) {
                    const p = boxes[a].r, q = boxes[b].r
                    verify(p.x + p.width <= q.x + 0.5 || q.x + q.width <= p.x + 0.5 || p.y + p.height <= q.y + 0.5 || q.y + q.height <= p.y + 0.5,
                           `${w}: ${boxes[a].i.glyph}${boxes[a].i.text} on ${boxes[b].i.glyph}${boxes[b].i.text}`)
                }
                if (data.view === full) {
                    const left = findChild(view, "left"), right = findChild(view, "right")
                    fuzzyCompare(left.x, w - right.x - right.width, 0.01)
                    if (data.height === 400) verify(left.y >= 60 && right.y >= 60)  // the shell's signs
                }
            }
        }
        function test_modes_scroll_where_they_do_not_fit() {
            const view = createTemporaryObject(full, root)
            const modes = findChild(view, "modes")
            verify(!modes.scrolls)
            view.width = 640
            verify(modes.scrolls)
            mouseDrag(modes, 400, 30, -300, 0)
            tryVerify(() => modes.position > 50)
        }
        function test_expanded_by_its_width() {
            const view = createTemporaryObject(expanded, root)
            const is = type => all(view, i => i instanceof type).length === 1
            for (const [width, full] of [[439, false], [455, false], [640, false], [894, true], [910, true], [1280, true], [455, false], [910, true]]) {
                view.width = width
                compare(view.full, full)
                verify(is(full ? FullView : SimpleView) && !is(full ? SimpleView : FullView), width)
            }
        }
        function test_collapsed() {
            const view = createTemporaryObject(collapsed, root)
            Presenter.setTemperature(Presenter.right, 24.5)
            compare(all(view, i => i.text !== undefined).map(i => i.text).join(), "22.0°,24.5°")
            for (const w of [215, 300, 445, 894]) {
                view.width = w
                const [l, r] = all(view, i => i.text !== undefined)
                verify(l.x >= 0 && l.x + l.width < w / 2 && r.x > w / 2 && r.x + r.width <= w, w)
            }
            let opened = 0
            view.opened.connect(() => ++opened)
            mouseClick(view); compare(opened, 1)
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
            const track = all(view, i => i instanceof Track)[0]
            mousePress(track, 100, 20); mouseMove(track, track.width - 1, 20); mouseRelease(track, track.width - 1, 20)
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
