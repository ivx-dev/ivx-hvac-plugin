import QtQuick
import QtTest
import Climate
import ClimateHost
import CabinScene
import Cabin as CabinPlugin

// A finger on the views: what it does to the presenter's state, and what the view then shows.
Item {
    id: root
    width: 1280; height: 400
    Component { id: full; FullView { width: 1280; height: 400 } }
    Component { id: simple; SimpleView { width: 455; height: 338 } }
    Component { id: expanded; ExpandedView { height: 400 } }
    Component { id: car; CarState {} }
    Component { id: seat; SeatState {} }
    Component { id: seats; SeatView { height: 400 } }
    Component { id: live; LiveCar {} }
    Component { id: liveSeat; LiveSeat {} }
    Component { id: cabinCard; CabinPlugin.CollapsedView {} }
    Component { id: collapsed; CollapsedView {} }
    Component { id: left; Encoder { TemperatureDial {} } }
    Component { id: right; Encoder { FanDial {} } }

    TestCase {
        name: "Views"
        when: windowShown
        function init() {
            Car.reset(); Presenter.reset()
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
        // the glass stands where the car says; what it does not say is not drawn as closed
        function test_scene_follows_the_car() {
            const state = createTemporaryObject(car, root), view = createTemporaryObject(full, root, {car: state})
            const [left, right] = all(view, i => i instanceof SideWindow)
            compare(left.front, left.a); state.leftWindow = 50
            compare(left.front.y, (left.a.y + left.b.y) / 2); compare(right.front, right.a)
            state.leftWindow = 100; compare(left.front, left.b)
            state.rightWindow = NaN; verify(!right.known && left.known); compare(right.part, 0)
            const wiper = all(view, i => i instanceof Wiper)[0]
            compare(wiper.angle, 0); state.wiping = true; tryVerify(() => wiper.angle > 0.5)
            state.wiping = false; tryCompare(wiper, "angle", 0, 2000)
            state.wiping = true; tryVerify(() => wiper.angle > 0.2); view.visible = false; wait(50)
            const at = wiper.angle; wait(200); compare(wiper.angle, at)     // nothing moves unseen
            view.destroy(); wait(0)
        }
        function test_roof() {
            const state = createTemporaryObject(car, root), view = createTemporaryObject(full, root, {car: state})
            const roof = all(view, i => i instanceof Roof).filter(i => i.visible)[0]
            verify(!roof.moved); compare(roof.frontEdge, roof.height)
            state.sunroof = 50; verify(roof.frontEdge < roof.height && roof.rearEdge === 0)
            state.sunroof = -100; compare(roof.frontEdge, roof.height); verify(roof.rearEdge > 0)     // tilted is not half open
            state.sunroof = NaN; verify(!roof.known && !roof.moved)
            state.hasSunroof = false; verify(!roof.visible)
            view.destroy(); wait(0)
        }
        function test_seats() {
            const driver = createTemporaryObject(seat, root), passenger = createTemporaryObject(seat, root)
            const view = createTemporaryObject(seats, root, {driver: driver, passenger: passenger, width: 1280})
            const shown = () => all(view, i => i instanceof SeatFigure).filter(i => i.visible)
            compare(shown().length, 2)
            driver.cushionSides = 90; compare(all(view, i => i instanceof SeatFront).filter(i => i.moving === "cushionSides").length, 1)
            view.width = 455; compare(shown().length, 1); compare(shown()[0].seat, driver)
            passenger.recline = 80; compare(shown()[0].seat, passenger); compare(shown()[0].moving, "recline")
            tryCompare(shown()[0], "moving", "", 2000)
            view.destroy(); wait(0)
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
        // the rules themselves: tests/state_test.cpp. Here: that a finger on each control is the event it should be
        function test_combinations() {
            const view = createTemporaryObject(full, root), p = Presenter
            const key = name => keys(view, k => k.glyph === name || k.text === name && !k.small || k.small === name)
            const plus = key("plus"), fans = key("fan"), tap = (k, n = 0) => mouseClick(key(k)[n])
            mouseClick(plus[1]); compare(p.right.temperature, 22.5)
            tap("MAX"); compare(p.left.temperature, 16); compare(p.right.fan, 7); verify(p.recirculation)
            mouseClick(plus[0]); verify(!p.maxCooling); compare(p.left.temperature, 22.5); compare(p.left.fan, 3)
            tap("front"); verify(p.maxDefrost); compare(p.left.air, p.Screen)
            tap("recirculation"); verify(!p.recirculation && p.maxDefrost)      // refused
            tap("front"); compare(p.left.air, p.Face); compare(p.left.fan, 3)
            tap("AUTO"); verify(p.automatic)
            mouseClick(fans[1]); verify(!p.automatic && p.power)
            p.reset(); tap("power"); verify(!p.power)
            mouseClick(fans[1]); verify(p.power); compare(p.left.fan, 3)        // the first press only wakes it
            mouseClick(fans[1]); compare(p.left.fan, 4)
            tap("SYNC"); mouseClick(plus[1]); verify(!p.sync); compare(p.right.temperature, 22.5); compare(p.left.temperature, 22)
        }
        // what is asked is on its way until the car reports it; what it refuses is taken back, and said
        function test_asked_and_refused() {
            const view = createTemporaryObject(expanded, root, {width: 1280}), p = Presenter
            const plus = keys(view, k => k.glyph === "plus")[0], notice = () => all(view, i => i.text === p.notice && p.notice !== "").length
            mouseClick(plus); compare(p.left.temperatureIs, Presenter.OnItsWay); compare(p.left.temperature, 22.5)
            tryCompare(p.left, "temperatureIs", Presenter.Reported, 1000); compare(p.left.temperature, 22.5); compare(p.notice, "")
            Car.ways = Car.Refuses
            mouseClick(plus); tryCompare(p.left, "temperature", 22.5, 1000); verify(p.notice.includes("temperature")); compare(notice(), 1)
            tryCompare(p, "notice", "", 5000)
            Car.ways = Car.Silent
            mouseClick(keys(view, k => k.glyph === "front")[0])
            tryVerify(() => p.maxDefrost && p.notice.startsWith("Front defrost is not complete"), 8000)
        }
        function test_a_hand_in_the_car() {
            const p = Presenter
            p.toggleMaxCooling(); tryCompare(p.left, "temperatureIs", Presenter.Reported, 1000)
            Car.turn("Station.Row1.Driver.Temperature", 20); tryCompare(p, "maxCooling", false, 1000)
            compare(p.left.temperature, 20); compare(p.left.fan, 3)
        }
        function test_a_car_that_is_away() {
            const view = createTemporaryObject(expanded, root, {width: 1280}), p = Presenter
            Car.ways = Car.Away
            tryCompare(p, "powerIs", Presenter.NotKnown, 1000); compare(p.notice, "The car does not answer")
            compare(all(view, i => i.text === "–").length, 2)
            p.togglePower(); verify(p.power)
            Car.ways = Car.Obeys; tryCompare(p, "powerIs", Presenter.Reported, 1000); compare(p.notice, ""); compare(p.left.temperature, 22)
        }
        function test_the_cabin_as_reported() {
            const state = createTemporaryObject(live, root), driver = createTemporaryObject(liveSeat, root), passenger = createTemporaryObject(liveSeat, root)
            verify(isNaN(state.leftWindow))
            CabinReport.car = state; CabinReport.driver = driver; CabinReport.passenger = passenger
            compare(state.leftWindow, 0); compare(state.unknown.length, 0); fuzzyCompare(driver.slide, 50, 0.5); verify(isNaN(driver.cushion))
            const card = createTemporaryObject(cabinCard, root, {car: state, driver: driver, passenger: passenger})
            compare(card.words, "All closed")
            Car.set("leftWindow", 60, true); tryCompare(state, "leftWindow", 60, 4000); compare(card.words, "Left window open")
            Car.set("driver.recline", 80, true); tryVerify(() => Math.abs(driver.recline - 80) < 1, 4000)
            Car.set("driver.heatingCooling", -50); tryCompare(driver, "ventilation", 50); compare(driver.heating, 0)
            CabinReport.driverRight = true; tryCompare(state, "rightWindow", 60, 4000); compare(state.leftWindow, 0); CabinReport.driverRight = false
            tryCompare(state, "leftWindow", 60, 4000)
            Car.set("leftWindow", NaN); tryVerify(() => isNaN(state.leftWindow)); compare(card.words, "Not known"); verify(state.unknown.includes("leftWindow"))
            Car.ways = Car.Away; tryVerify(() => state.unknown.includes("wiping") && isNaN(driver.slide))
            for (const w of [215, 300, 445, 894]) { card.width = w; for (const t of all(card, i => i.text !== undefined)) verify(t.x > 0 && t.x + t.width < w, w) }
            card.destroy(); wait(0)
            CabinReport.car = null; CabinReport.driver = null; CabinReport.passenger = null
        }
        function test_both_keep_their_difference() {
            const view = createTemporaryObject(simple, root)
            Presenter.setTemperature(Presenter.right, 25)
            mouseClick(keys(view, k => k.glyph === "plus")[0])
            compare(Presenter.left.temperature, 22.5); compare(Presenter.right.temperature, 25.5)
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
