import QtQuick
import QtTest
import Hvac.View
import ClimateHost
import CabinManagement.View as CabinPlugin

// A finger on the views: what it does to the plugin's state, and what the view then shows.
Item {
    id: root
    width: 1280; height: 400
    Component { id: full; FullView { width: 1280; height: 400 } }
    Component { id: simple; SimpleView { width: 455; height: 338 } }
    Component { id: expanded; ExpandedView { height: 400 } }
    Component { id: car; CarState {} }
    Component { id: seat; CabinPlugin.SeatState {} }
    Component { id: seats; CabinPlugin.SeatView { height: 400 } }
    Component { id: cabinNow; CabinPlugin.Cabin { model: Car.cabin } }
    Component { id: cabinCard; CabinPlugin.CollapsedView {} }
    Component { id: card; Card { model: Car.climate; width: 445; height: 56 } }
    Component { id: panel; Panel { model: Car.climate; closable: true; height: 326 } }
    Component { id: pane; Pane { model: Car.climate; closable: true; foldable: true; height: 400 } }
    Component { id: seatPanel; CabinPlugin.Panel { model: Car.cabin; closable: true; height: 326 } }
    Component { id: seatPane; CabinPlugin.Pane { model: Car.cabin; closable: true; foldable: true; height: 400 } }
    Component { id: collapsed; CollapsedView {} }
    Component { id: left; Encoder { TemperatureDial {} } }
    Component { id: right; Encoder { FanDial {} } }

    TestCase {
        name: "Views"
        when: windowShown
        function init() {
            Car.climate.available = true
            Presenter.model = Car.climate
            Car.reset()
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
            // with the signs of the shell over it
            rows.push({tag: "panel", view: panel, from: 439, to: 894, height: 326}, {tag: "panel 338", view: panel, from: 439, to: 1280, height: 338}, {tag: "pane", view: pane, from: 439, to: 1280, height: 400})
            return rows
        }
        function test_layout(data) {
            const view = createTemporaryObject(data.view, root, {height: data.height})
            for (let w = data.from; w <= data.to; w += 5) {
                view.width = w
                waitForRendering(view)  // the rows are laid out before a frame
                const boxes = all(view, i => (i instanceof Key || i instanceof Track || i instanceof Sign) && i.visible).map(i => ({i: i, r: i.mapToItem(view, Qt.rect(0, 0, i.width, i.height))}))
                verify(boxes.length > 5)
                for (const {i, r} of boxes)
                    verify(r.x >= 0 && r.y >= 0 && r.x + r.width <= w + 0.5 && r.y + r.height <= data.height + 0.5, `${w}: ${i.glyph ?? i.kind}${i.text} at ${r}`)
                for (let a = 0; a < boxes.length; ++a) for (let b = a + 1; b < boxes.length; ++b) {
                    const p = boxes[a].r, q = boxes[b].r
                    verify(p.x + p.width <= q.x + 0.5 || q.x + q.width <= p.x + 0.5 || p.y + p.height <= q.y + 0.5 || q.y + q.height <= p.y + 0.5,
                           `${w}: ${boxes[a].i.glyph}${boxes[a].i.text} ${p} on ${boxes[b].i.glyph ?? boxes[b].i.kind}${boxes[b].i.text} ${q}`)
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
        // opened as the full view, the shell gives it 338 of the height and any of its four widths; it reads there which view that is
        function test_says_which_view_data() { return [{tag: "Climate", of: panel}, {tag: "Cabin", of: seatPanel}, {tag: "Climate at the left", of: pane}, {tag: "Cabin at the left", of: seatPane}] }
        function test_says_which_view(data) {
            const view = createTemporaryObject(data.of, root, {height: 338})
            for (const [width, is] of [[455, "simple"], [480, "simple"], [640, "simple"], [910, "full"], [960, "full"], [1280, "full"], [480, "simple"]]) { view.width = width; compare(view.view, is, width) }
            view.destroy(); wait(0)
        }
        // moved to the left window by two fingers (ivx-hmi system-ui/README.md): 480 of the width beside an open Nina, 640 beside a small one,
        // the whole height, and the shell's two signs in its lower corners
        function test_climate_at_the_left() {
            const view = createTemporaryObject(pane, root)
            for (const width of [480, 640]) {
                view.width = width; waitForRendering(view)
                verify(all(view, i => i instanceof SimpleView).length === 1 && !all(view, i => i instanceof FullView).length, width)
                const seen = keys(view, k => k.visible)
                for (const glyph of ["plus", "minus", "power", "front", "rear"]) verify(seen.some(k => k.glyph === glyph), glyph)
                compare(all(view, i => i instanceof Track && i.visible).length, 1)
            }
            const [minus] = keys(view, k => k.glyph === "minus"); mouseClick(minus); compare(Presenter.left.temperature, 21.5)
            const [rear] = keys(view, k => k.glyph === "rear"), was = Presenter.rearDefrost; mouseClick(rear); tryVerify(() => Presenter.rearDefrost === !was)
        }
        Component { id: shown; QtObject {       // the cabin's model with what the shell says: which node of the menu
            property string view: "seats/driver"
            readonly property bool available: Car.cabin.available
            readonly property string link: Car.cabin.link
            property var state: Car.cabin.state
            function call(operation, values) { return Car.cabin.call(operation, values) }
            function askView(node) { view = node }
        } }
        // Cabin there: one seat, the driver's, the one the menu says, or the one that moved last; Doors and Charging are whole; no keys
        // of its own, for the shell's top bar has them, and no dials, which are the middle's
        function test_cabin_at_the_left() {
            const model = createTemporaryObject(shown, root), view = createTemporaryObject(seatPane, root, {model: model, width: 480})
            const inside = name => { const i = findChild(view, name), r = i.mapToItem(view, Qt.rect(0, 0, i.width, i.height)); return i.visible && r.x >= 0 && r.y >= 0 && r.x + r.width <= view.width && r.y + r.height <= view.height }
            const seat = () => [1, 2].filter(n => findChild(view, "seat" + n).visible).join()
            for (const width of [480, 640]) {
                view.width = width; waitForRendering(view)
                model.view = "seats/driver"; compare(seat(), "1"); model.view = "seats/passenger"; compare(seat(), "2")
                Car.set("driver.recline", 80); tryVerify(() => seat() === "1", 4000); Car.set("driver.recline", 40)
                verify(!findChild(view, "page doors").visible && inside("window1") && inside("window2") && inside("roof0"))
                mouseClick(findChild(view, "seat1")); verify(!all(view, i => i.text !== undefined && i.visible && /dial/.test(i.text)).length)
                model.view = "charging"; compare(seat(), ""); for (const n of ["percent", "charging", "fact0", "fact1", "fact2", "fact3", "fact4"]) verify(inside(n), n)
                model.view = "doors"; compare(seat(), ""); for (let part = 4; part <= 10; ++part) verify(inside("door" + part), part)
                for (const i of all(view, i => i.text !== undefined && i.visible && i.text !== "")) verify(i.contentWidth <= i.parent.width + 0.5 || i.parent.width === 0, i.text)
            }
            // a door that begins to move, by whomever: its page
            model.view = "seats/driver"; waitForRendering(view); compare(seat(), "1")
            const now = createTemporaryObject(cabinNow, root); now.move(CabinPlugin.Cabin.FrontLeftDoor, 100)
            tryCompare(model, "view", "doors"); compare(seat(), ""); tryVerify(() => now.body.frontLeftDoor, 4000)
        }
        // the shell takes or gives room under a finger, for a call: what it held stays as it was last, and nothing more is set
        function test_a_finger_while_the_room_changes() {
            const view = createTemporaryObject(panel, root, {width: 455, height: 338}); waitForRendering(view)
            const track = all(view, i => i instanceof Track)[0], at = track.mapToItem(view, track.width * 0.3, track.height / 2)
            mousePress(view, at.x, at.y); mouseMove(view, at.x + 40, at.y)
            const held = Presenter.left.temperature
            verify(held !== 22); view.width = 910; compare(view.view, "full"); wait(100)
            mouseMove(view, at.x + 120, at.y); mouseRelease(view, at.x + 120, at.y); wait(100)
            compare(Presenter.left.temperature, held); compare(Presenter.right.temperature, held)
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
            const shown = () => all(view, i => i instanceof CabinPlugin.SeatFigure).filter(i => i.visible)
            compare(shown().length, 2)
            driver.cushionSides = 90; compare(all(view, i => i instanceof CabinPlugin.SeatFront).filter(i => i.moving === "cushionSides").length, 1)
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
            // where the air goes, by icons that stand still
            const shown = () => all(view, i => i instanceof Glyph && i.visible && i.lit).map(i => i.objectName).join()
            view.width = 445; Presenter.setAir(Presenter.left, Presenter.Floor); Presenter.setAir(Presenter.right, Presenter.Face | Presenter.Screen)
            tryVerify(() => shown() === "0 toFloor,1 toScreen,1 toFace", 3000, shown())
            Presenter.setAir(null, 7)
            for (const w of [215, 300, 445, 894]) {
                view.width = w; waitForRendering(view, 100)
                const boxes = all(view, i => i.visible && (i.text !== undefined || i.objectName === "figure")).map(i => i.mapToItem(view, Qt.rect(0, 0, i.width, i.height)))
                compare(boxes.length, 4)
                for (let a = 0; a < boxes.length; ++a) for (let b = a + 1; b < boxes.length; ++b) verify(boxes[a].x + boxes[a].width <= boxes[b].x || boxes[b].x + boxes[b].width <= boxes[a].x, w)
            }
            compare(all(view, i => i instanceof AirClock || i instanceof AirStream).length, 0)
            Presenter.togglePower(); tryVerify(() => shown() === ""); Presenter.togglePower(); view.width = 445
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
            init(); tap("power"); verify(!p.power)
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
            mouseClick(plus); tryCompare(p.left, "temperature", 22.5, 1000); verify(p.notice === "The car refused: temperature"); compare(notice(), 1)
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
            const now = createTemporaryObject(cabinNow, root), state = now.car, driver = now.driver, passenger = now.passenger
            compare(state.leftWindow, 0); compare(state.unknown.length, 0); fuzzyCompare(driver.slide, 50, 0.5); verify(isNaN(driver.cushion))
            const card = createTemporaryObject(cabinCard, root, {car: state, driver: driver, passenger: passenger, body: Qt.binding(() => now.body)})
            compare(card.words, "All closed")
            Car.set("trunk", 100, true); tryVerify(() => now.body.trunk); compare(card.words, "Trunk open"); Car.set("trunk", 0, true); tryCompare(card, "words", "All closed")
            Car.set("leftWindow", 60, true); tryCompare(state, "leftWindow", 60, 4000); compare(card.words, "Front left window open")
            Car.set("rightRearWindow", 30, true); tryCompare(card, "words", "2 windows open"); Car.set("leftWindow", 0, true); tryCompare(card, "words", "Rear right window open")
            Car.set("rightRearWindow", NaN); tryCompare(card, "words", "Rear windows not known"); Car.set("rightRearWindow", 0, true); tryCompare(card, "words", "All closed"); Car.set("leftWindow", 60, true); tryCompare(state, "leftWindow", 60, 4000)
            Car.set("driver.recline", 80, true); tryVerify(() => Math.abs(driver.recline - 80) < 1, 4000)
            Car.set("driver.heatingCooling", -50); tryCompare(driver, "ventilation", 50); compare(driver.heating, 0)
            Car.set("ambient", "#3366ff"); tryVerify(() => Qt.colorEqual(state.ambient, "#3366ff"))
            Car.set("driverRight", 1); tryCompare(state, "rightWindow", 60, 4000); tryCompare(state, "leftWindow", 0, 4000); Car.set("driverRight", 0)
            tryCompare(state, "leftWindow", 60, 4000)
            Car.set("leftWindow", NaN); tryVerify(() => isNaN(state.leftWindow)); compare(card.words, "Not known"); verify(state.unknown.includes("leftWindow"))
            Car.ways = Car.Away; tryVerify(() => state.unknown.includes("wiping") && isNaN(driver.slide))
            for (const w of [215, 300, 445, 894]) { card.width = w; for (const t of all(card, i => i.text !== undefined)) verify(t.x > 0 && t.x + t.width < w, w) }
            card.destroy(); wait(0)
        }
        // windows, roof, doors, locks and seats by a finger
        function tap(view, name) { const item = findChild(view, name); verify(item, name); waitForRendering(view); mouseClick(item) }
        function test_the_cabin_is_moved() {
            const view = createTemporaryObject(seatPane, root, {width: 1280}), now = createTemporaryObject(cabinNow, root), P = CabinPlugin.Cabin
            function at(name) { const item = findChild(view, name); verify(item, name); return item }
            function draw(slide, part) { const x = slide.thumb / 2 + part * slide.room; mousePress(slide, x, slide.line); mouseRelease(slide, x, slide.line) }
            const window = at("window1")
            draw(window, 0.4); compare(now.request(P.LeftWindow).phase, P.Moving); compare(now.request(P.LeftWindow).to, 40)
            tryVerify(() => Math.abs(now.car.leftWindow - 40) < 1, 4000); tryVerify(() => now.request(P.LeftWindow).phase === 0)
            draw(window, 0.01); tryCompare(now.car, "leftWindow", 0, 4000)
            draw(at("window13"), 0.4); tryVerify(() => Math.abs(now.body.rearRightWindow - 40) < 1, 4000); compare(now.body.rearLeftWindow, 0); compare(now.car.rightWindow, 0)
            draw(at("window13"), 0.01); tryVerify(() => now.body.rearRightWindow === 0, 4000)
            view.width = 640; verify(!at("window12").visible && !at("window13").visible && at("window1").visible); view.width = 1280; verify(at("window12").visible)
            tap(view, "roof-100"); tap(view, "roof-100")     // the second time it is the stop
            compare(now.request(P.Roof).phase, 0); tap(view, "roof0"); tryVerify(() => now.request(P.Roof).phase === 0 && now.car.sunroof === 0, 5000)
            draw(at("place2"), 0.75); tryVerify(() => Math.abs(now.passenger.slide - 75) < 1, 6000); verify(Math.abs(now.driver.slide - 50) < 1)
            tap(view, "page doors")
            tap(view, "door4"); tryVerify(() => now.body.frontLeftDoor); tap(view, "door4"); tryVerify(() => now.body.frontLeftDoor === false)
            tap(view, "door10"); tryVerify(() => now.body.trunkLocked && now.body.rearRightLocked)
            tryVerify(() => now.request(P.Locks).phase === 0); tap(view, "door9"); wait(500); compare(now.body.trunk, false)      // it is locked
            tap(view, "door10"); tryVerify(() => now.body.trunkLocked === false); tryVerify(() => now.request(P.Locks).phase === 0)
            tap(view, "door9"); tryVerify(() => now.body.trunk); tap(view, "door8"); tryVerify(() => now.body.hood)
            Car.stand(3); tryVerify(() => !now.can(P.Trunk)); verify(at("why").visible); tap(view, "door9"); tap(view, "door10"); wait(500); verify(now.body.trunk); compare(now.body.trunkLocked, false)
            verify(now.can(P.LeftWindow)); Car.stand(1); tryVerify(() => now.can(P.Trunk)); verify(!at("why").visible)
            Car.ways = Car.Refuses; tap(view, "door5"); tryVerify(() => now.request(P.FrontRightDoor).phase === P.Refused); compare(now.body.frontRightDoor, false)
            Car.ways = Car.Away; tryVerify(() => !now.can(P.Hood)); tap(view, "door8"); compare(now.request(P.Hood).phase, 0)
        }
        // how it charges: only shown
        function test_the_cabin_charges() {
            const view = createTemporaryObject(seatPane, root, {width: 1280, page: "charging"}), now = createTemporaryObject(cabinNow, root)
            const words = i => findChild(view, "fact" + i).words, says = name => findChild(view, name).text
            const card = createTemporaryObject(cabinCard, root, {car: now.car, driver: now.driver, passenger: now.passenger, body: Qt.binding(() => now.body), charge: Qt.binding(() => now.charge)})
            tryVerify(() => now.charge.percent === 64); compare(says("percent"), "64 %"); compare(says("charging"), "Not plugged in"); compare([0, 1, 2, 3, 4].map(words).join(), "80 %,Off,Not plugged in,Closed,Closed")
            Car.set("chargePort", 1); tryCompare(card, "words", "Charge port open"); Car.set("chargeCable", 1); Car.set("chargeCableLocked", 1); tryCompare(card, "words", "All closed"); compare(words(2), "Locked")
            compare(says("charging"), "Not charging"); Car.set("chargeWanted", 0); tryVerify(() => says("charging") === "Charging is stopped")
            Car.set("charging", 1); Car.set("chargeLeft", 4790); tryVerify(() => says("charging") === "Charging, 80 % in 1 h 20 min"); compare(card.words, "Charging, 64 %")
            Car.set("chargeTimer", 2); tryVerify(() => /^Ready by [0-9][0-9]:[0-9][0-9]$/.test(words(1))); Car.set("chargeTime", "soon"); tryVerify(() => words(1) === "On")
            Car.set("fuelFlap", 1); tryVerify(() => words(4) === "Open"); compare(card.words, "Fuel flap open · Charging, 64 %")
            Car.set("charge", NaN); tryVerify(() => says("percent") === "62 %"); Car.set("chargeReal", NaN); tryVerify(() => says("percent") === "– %")
            for (const n of ["charging", "chargeLimit", "chargeTimer", "chargeCable", "chargePort", "fuelFlap"]) Car.set(n, NaN)
            tryVerify(() => says("charging") === "Not known whether it charges"); compare([0, 1, 2, 3, 4].map(words).join(), Array(5).fill("Not known").join())
            card.destroy(); wait(0)
        }
        // as the shell does it: it asks what is in `content` for `dials`, and calls `dial`
        function test_a_seat_by_the_dials() {
            const view = createTemporaryObject(seatPanel, root, {width: 1280}), now = createTemporaryObject(cabinNow, root), page = view.content
            verify(!page.dials); page.dial("left", 1); compare(now.request(CabinPlugin.Cabin.Slide, 1).phase, 0)     // the volume's
            tap(view, "seat1"); verify(page.dials)
            for (let i = 0; i < 6; ++i) page.dial("left", 1)
            for (let i = 0; i < 1; ++i) page.dial("right", -1)
            compare(now.request(CabinPlugin.Cabin.Slide, 1).to, 60); tryVerify(() => Math.abs(now.driver.slide - 60) < 1, 5000); verify(Math.abs(now.passenger.slide - 30) < 1)
            page.dial("left", 0); verify(!page.dials)
            tap(view, "seat2"); verify(page.dials); tap(view, "page doors"); verify(!page.dials)
            // at its end it goes no further
            tap(view, "page seats"); Car.set("driver.slide", 99, true); tryVerify(() => now.driver.slide > 98, 4000); tap(view, "seat1"); page.dial("left", 1); page.dial("left", 1); page.dial("left", 1)
            tryVerify(() => now.driver.slide === 100 && now.request(CabinPlugin.Cabin.Slide, 1).phase === 0, 4000)
            // a hand at the seat's own controls: it is shown
            Car.set("driver.recline", 80); tryVerify(() => Math.abs(now.driver.recline - 80) < 1, 6000)
        }
        function test_cabin_layout_data() {
            const rows = []
            for (const page of ["seats", "doors", "charging"]) rows.push({tag: "panel " + page, view: seatPanel, to: 1100, height: 326, page: page}, {tag: "panel 338 " + page, view: seatPanel, to: 1280, height: 338, page: page}, {tag: "pane " + page, view: seatPane, to: 1280, height: 400, page: page})
            return rows
        }
        function test_cabin_layout(data) {
            const view = createTemporaryObject(data.view, root, {height: data.height, page: data.page})
            for (let w = 439; w <= data.to; w += 7) {
                view.width = w
                waitForRendering(view)
                const boxes = all(view, i => i.visible && (i instanceof CabinPlugin.Sign || i instanceof CabinPlugin.Slide || /^(page|roof|door|fact|percent|charging)/.test(i.objectName))).map(i => ({i: i, r: i.mapToItem(view, Qt.rect(0, 0, i.width, i.height))}))
                verify(boxes.length > 8)
                for (const {i, r} of boxes) verify(r.x >= 0 && r.y >= 0 && r.x + r.width <= w + 0.5 && r.y + r.height <= data.height + 0.5, `${w}: ${i.objectName} at ${r}`)
                for (let a = 0; a < boxes.length; ++a) for (let b = a + 1; b < boxes.length; ++b) {
                    const p = boxes[a].r, q = boxes[b].r
                    verify(p.x + p.width <= q.x + 0.5 || q.x + q.width <= p.x + 0.5 || p.y + p.height <= q.y + 0.5 || q.y + q.height <= p.y + 0.5, `${w}: ${boxes[a].i.objectName} ${p} on ${boxes[b].i.objectName} ${q}`)
                }
            }
        }
        // what the shell shows of each plugin (ivx-hmi system-ui/PresentationHost.cpp)
        function test_presentations() {
            let heard = []
            for (const [view, signals] of [[card, ["expand"]], [panel, ["close"]], [pane, ["close", "fold"]], [seatPanel, ["close"]], [seatPane, ["close", "fold"]]]) {
                const one = createTemporaryObject(view, root, {width: 640})
                for (const name of signals) one[name].connect(() => heard.push(name))
                if (one.expandable === false) { mouseClick(one); compare(heard.length, 0); one.expandable = true; mouseClick(one) }
                for (const sign of all(one, i => i instanceof Sign || i instanceof CabinPlugin.Sign)) mouseClick(sign)
                compare(heard.sort().join(), signals.join())
                heard = []
                one.destroy(); wait(0)
            }
        }
        // the plugin's process is away: what was is shown as not known, and nothing can be asked
        function test_a_process_that_is_away() {
            const view = createTemporaryObject(expanded, root, {width: 1280}), p = Presenter
            compare(findChild(view, "standIn").visible, true)
            Car.climate.available = false
            compare(p.powerIs, Presenter.NotKnown); compare(p.left.airIs, Presenter.NotKnown); compare(p.notice, "Not answering. This may be old.")
            compare(all(view, i => i.text === "–").length, 2)
            p.togglePower()
            Car.climate.available = true
            verify(p.power); compare(p.powerIs, Presenter.Reported); compare(p.notice, "")
        }
        // a process that takes its time: of a finger that draws only its last place waits, and everything else stays in its order
        Component { id: slow; QtObject {
            property bool available: true
            property string link: "up"
            property var state: ({})
            property var asked: []
            property var answers: []
            function call(operation, one, answer) { asked.push(`${one.key} ${one.value} ${one.seat}`); answers.push(answer); return true }
        } }
        function test_requests_wait_in_their_order() {
            const p = Presenter, model = createTemporaryObject(slow, root)
            p.model = model
            p.setTemperature(null, 20); p.setTemperature(null, 21); p.setTemperature(null, 22); p.setTemperature(p.right, 23); p.togglePower(); p.stepFan(p.left, 1); p.stepFan(p.left, 1)
            compare(model.asked.join(), "1 20 0")
            while (model.answers.length) model.answers.shift()(true, {})
            compare(model.asked.join(), "1 20 0,1 22 0,1 23 2,7 0 0,4 1 1,4 1 1")
            p.togglePower(); compare(model.asked.length, 7); model.answers.shift()(false, {}); p.toggleSync(); compare(model.asked.length, 8)    // no answer came: it goes on
            p.model = Car.climate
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
