import QtQuick
import Climate
import CabinScene

// The host: the plugin's place on the car's screen, as wide as this window, and below it what to show. Draw the window's
// side to see the layout change. The strip is not part of the view.
//
// The car's screen is 1280 by 400: tabs 62 high, Nina 370 wide. So a plugin's place is 455 or 910 wide beside her, 640 or
// 1280 while she is small; 400 high in the pane at the left, 326 as a card opened under the tabs, where the margins leave 439 or 894 of the width.
Window {
    id: root
    property string view: "expanded"      // collapsed, expanded, rotary, or the Cabin plugin's: seats
    property url cabin
    property bool photo: false
    property string state: ""       // what the simulated car reports: "leftWindow=60 wiping=1 driver.recline=80"
    property int place: 400
    property int startFan: 3
    property int startDirections: 1
    property real startDegrees: 22
    property bool startPressed: false
    readonly property string shown: view !== "expanded" ? view : loader.item?.full ? "expanded, full" : "expanded, simple"
    width: 1280; height: 400 + strip.height
    minimumWidth: 400; maximumWidth: 1920
    minimumHeight: height; maximumHeight: height
    visible: true
    color: "black"
    title: "Climate"
    Component.onCompleted: {
        Presenter.setTemperature(null, startDegrees)
        Presenter.setFan(null, startFan)
        Presenter.setAir(null, startDirections)
        for (const one of state.split(" ").filter(s => s)) {
            const [name, value] = one.split("="), path = name.split(".")
            const of = path.length > 1 ? {driver: driverSeat, passenger: passengerSeat}[path[0]] : theCar
            const key = path[path.length - 1]
            of[key] = typeof of[key] === "boolean" ? value === "1" : key === "ambient" ? value : Number(value)
        }
    }
    Loader {
        id: loader
        width: root.width; height: root.view === "rotary" ? 400 : root.place
        sourceComponent: root.view === "expanded" ? expanded : root.view === "rotary" ? rotary : root.view === "seats" ? seats : collapsed
    }
    Component { id: expanded; ExpandedView { cabin: root.photo ? root.cabin : ""; car: theCar } }
    Component { id: seats; SeatView { driver: driverSeat; passenger: passengerSeat; driverRight: theCar.driverRight } }
    // A simulated car: what it reports moves as the real thing would. The keys of the strip below are hands on the car's own
    // switches, not controls of a view.
    CarState {
        id: theCar
        Behavior on leftWindow { SmoothedAnimation { velocity: 38 } }
        Behavior on rightWindow { SmoothedAnimation { velocity: 38 } }
        Behavior on sunroof { SmoothedAnimation { velocity: 38 } }
    }
    component Moved: SeatState {
        Behavior on slide { SmoothedAnimation { velocity: 30 } }
        Behavior on height { SmoothedAnimation { velocity: 30 } }
        Behavior on inclination { SmoothedAnimation { velocity: 30 } }
        Behavior on cushion { SmoothedAnimation { velocity: 30 } }
        Behavior on depth { SmoothedAnimation { velocity: 30 } }
        Behavior on cushionSides { SmoothedAnimation { velocity: 30 } }
        Behavior on recline { SmoothedAnimation { velocity: 30 } }
        Behavior on backSides { SmoothedAnimation { velocity: 30 } }
        Behavior on lumbarHeight { SmoothedAnimation { velocity: 30 } }
        Behavior on lumbar { SmoothedAnimation { velocity: 30 } }
    }
    function stand(seat, at) {
        ["slide", "height", "inclination", "cushion", "depth", "cushionSides", "recline", "backSides", "lumbarHeight", "lumbar"].forEach((part, i) => seat[part] = at[i])
    }
    Moved { id: driverSeat }
    Moved { id: passengerSeat; slide: 30; recline: 50 }
    Component {
        id: collapsed
        Rectangle { // a place on Home: two cards to a row
            color: Autumn.deep
            Rectangle {
                anchors.centerIn: parent
                width: (parent.width - 10) / 2; height: 56; radius: 14; color: Autumn.ground; border.color: Autumn.line
                CollapsedView { anchors.fill: parent; onOpened: root.view = "expanded" }
            }
        }
    }
    Component {
        id: rotary
        Rectangle {
            color: Autumn.deep
            Encoder { x: parent.width / 2 - width - 40; y: 2; TemperatureDial { Component.onCompleted: if (root.startPressed) press() } }
            Encoder { x: parent.width / 2 + 40; y: 2; FanDial { Component.onCompleted: if (root.startPressed) press() } }
        }
    }
    Rectangle {
        id: strip
        y: 400; width: parent.width; height: 198; color: "#1d1714"
        Row {
            x: 10; y: 10; spacing: 6
            Repeater {
                model: ["collapsed", "expanded", "rotary", "seats"]
                Pick { required property string modelData; text: modelData; on: root.view === modelData; onChosen: root.view = modelData }
            }
        }
        Row {
            x: 10; y: 52; spacing: 4
            Repeater {
                model: [439, 455, 640, 894, 910, 1280]
                Pick { required property int modelData; text: modelData; on: root.width === modelData; onChosen: root.width = modelData }
            }
            Item { width: 4; height: 1 }
            Repeater {
                model: [326, 400]
                Pick { required property int modelData; text: modelData + qsTr("h"); on: root.place === modelData; onChosen: root.place = modelData }
            }
        }
        Flow {
            x: 10; y: 94; width: parent.width - 20; height: 98; spacing: 4; clip: true
            readonly property var things: root.view === "seats" ? [
                ["position", () => driverSeat.slide > 50, v => driverSeat.slide = v ? 95 : 5],
                ["height", () => driverSeat.height > 50, v => driverSeat.height = v ? 95 : 5],
                ["seat angle", () => driverSeat.inclination > 50, v => driverSeat.inclination = v ? 95 : 5],
                ["cushion", () => driverSeat.cushion > 50, v => driverSeat.cushion = v ? 95 : 5],
                ["depth", () => driverSeat.depth > 50, v => driverSeat.depth = v ? 95 : 5],
                ["cushion sides", () => driverSeat.cushionSides > 50, v => driverSeat.cushionSides = v ? 95 : 5],
                ["backrest", () => driverSeat.recline > 50, v => driverSeat.recline = v ? 95 : 5],
                ["back sides", () => driverSeat.backSides > 50, v => driverSeat.backSides = v ? 95 : 5],
                ["lumbar up", () => driverSeat.lumbarHeight > 50, v => driverSeat.lumbarHeight = v ? 95 : 5],
                ["lumbar out", () => driverSeat.lumbar > 50, v => driverSeat.lumbar = v ? 95 : 5],
                ["heat", () => driverSeat.heating > 0, v => driverSeat.heating = v ? 100 : 0], ["air", () => driverSeat.ventilation > 0, v => driverSeat.ventilation = v ? 100 : 0],
                ["memory 1", () => driverSeat.memory === 1, v => { driverSeat.memory = v ? 1 : 0; if (v) root.stand(driverSeat, [60, 45, 40, 35, 50, 60, 30, 60, 55, 50]) }],
                ["easy entry", () => driverSeat.easyEntry, v => { driverSeat.easyEntry = v; root.stand(driverSeat, v ? [0, 0, 0, 0, 0, 0, 30, 0, 50, 0] : [50, 40, 30, 30, 30, 40, 35, 40, 50, 30]) }]
            ] : [
                ["window L", () => theCar.leftWindow > 0, v => theCar.leftWindow = v ? 70 : 0], ["window R", () => theCar.rightWindow > 0, v => theCar.rightWindow = v ? 100 : 0],
                ["roof", () => theCar.sunroof > 0, v => theCar.sunroof = v ? 100 : 0], ["roof tilt", () => theCar.sunroof < 0, v => theCar.sunroof = v ? -100 : 0],
                ["wipers", () => theCar.wiping, v => { theCar.wipe = 1.6; theCar.wiping = v }], ["mirrors in", () => theCar.leftMirrorFolded, v => theCar.leftMirrorFolded = theCar.rightMirrorFolded = v],
                ["mirror heat", () => theCar.mirrorHeating, v => theCar.mirrorHeating = v], ["light", () => theCar.ambientOn, v => theCar.ambientOn = v],
                ["low beam", () => theCar.lowBeam, v => theCar.lowBeam = v], ["high beam", () => theCar.highBeam, v => theCar.highBeam = v],
                ["< turn", () => theCar.leftIndicator, v => theCar.leftIndicator = v], ["turn >", () => theCar.rightIndicator, v => theCar.rightIndicator = v],
                ["driver right", () => theCar.driverRight, v => theCar.driverRight = v], ["old photo", () => root.photo, v => root.photo = v]
            ]
            Repeater {
                model: parent.things
                Pick { required property var modelData; text: modelData[0]; on: modelData[1](); onChosen: modelData[2](!on) }
            }
        }
        Text {
            anchors { right: parent.right; rightMargin: 12 }
            y: root.width < 640 ? 32 : 36
            visible: root.width >= 700
            text: root.shown + "  " + root.width + " × " + loader.height
            color: Autumn.second; font.pixelSize: 14
        }
    }
}
