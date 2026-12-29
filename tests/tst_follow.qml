import QtQuick
import QtTest
import CabinManagement.View

// The full page asks for the menu's node of what begins to move, whoever moves it; the card on Home asks for nothing.
Item {
    id: root
    width: 1280; height: 400
    component Host: QtObject {
        property bool available: true
        property var state: ({})
        property string view: "seats/driver"
        property var asked: []
        function askView(path) { asked.push(path) }
        function call(name, values) {}
    }
    Component { id: host; Host {} }
    Component { id: cabin; Cabin { follows: true } }
    Component { id: pane; Pane { width: 480 } }
    Component { id: panel; Panel { width: 1280 } }

    TestCase {
        name: "Follow"
        when: windowShown
        function moving(part, seat = 0) { return {requests: {[`${seat}.${part}`]: {phase: Cabin.Moving, to: 100}}} }
        function test_the_menu_follows_data() {
            return [
                {tag: "a door", view: "seats/driver", part: Cabin.FrontLeftDoor, seat: 0, asked: ["doors"]},
                {tag: "the locks", view: "charging", part: Cabin.Locks, seat: 0, asked: ["doors"]},
                {tag: "the passenger's seat", view: "doors", part: Cabin.Slide, seat: 2, asked: ["seats/passenger"]},
                {tag: "the driver's seat", view: "doors", part: Cabin.Slide, seat: 1, asked: ["seats/driver"]},
                {tag: "a window", view: "seats/driver", part: Cabin.LeftWindow, seat: 0, asked: []},
                {tag: "its page is up", view: "doors", part: Cabin.Trunk, seat: 0, asked: []}
            ]
        }
        function test_the_menu_follows(data) {
            failOnWarning(/TypeError|ReferenceError/)
            const model = createTemporaryObject(host, root, {view: data.view}), now = createTemporaryObject(cabin, root, {model: model})
            model.state = moving(data.part, data.seat); compare(model.asked, data.asked)
            model.state = moving(data.part, data.seat); compare(model.asked, data.asked)     // still moving: asked once
            model.state = {}; model.state = moving(data.part, data.seat); compare(model.asked, data.asked.concat(data.asked))
        }
        function test_the_page_asks_too() {
            for (const place of [panel, pane]) {     // in the middle, and in the left window
                const model = createTemporaryObject(host, root), page = createTemporaryObject(place, root, {model: model})
                verify(page); model.state = moving(Cabin.FrontLeftDoor); compare(model.asked, ["doors"])
            }
        }
        function test_the_card_asks_nothing() {
            const model = createTemporaryObject(host, root), now = createTemporaryObject(cabin, root, {model: model, follows: false})
            model.state = moving(Cabin.FrontLeftDoor); compare(model.asked, []); compare(now.phases["0." + Cabin.FrontLeftDoor], Cabin.Moving)
        }
    }
}
