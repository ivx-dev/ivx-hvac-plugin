import QtQuick
import Hvac.View
import CabinManagement.View as CabinPlugin

// The host: the plugin's place on the car's screen, as wide as this window, and below it what to show. Draw the window's
// side to see the layout change. The strip is not part of the view.
//
// The car's screen is 1280 by 400: tabs 62 high, Nina 370 wide. So a plugin's place is 455 or 910 wide beside her, 640 or
// 1280 while she is small; 400 high in the pane at the left, 326 as a card opened under the tabs, where the margins leave 439 or 894 of the width.
Window {
    id: root
    property string view: "expanded"      // collapsed, expanded, rotary, or the Cabin plugin's: seats
    property url cabin
    property bool photo: true
    property string state: ""       // what the simulated car reports: "leftWindow=60 wiping=1 driver.recline=80"
    property int place: 400
    property string seatsPage
    property string page: "seats"     // of the Cabin plugin: seats, doors or charging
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
        Presenter.model = Car.climate
        Presenter.setTemperature(null, startDegrees)
        Presenter.setFan(null, startFan)
        Presenter.setAir(null, startDirections)
        for (const one of state.split(" ").filter(s => s)) {
            const [name, value] = one.split("=")
            Car.set(name, name === "ambient" ? value : Number(value), true)
        }
    }
    // The car's dials as the emulator has them: F1 to F3 the left one, F5 to F7 the right one, for a view that asks for them.
    component Notch: Shortcut { property string which; property int by; onActivated: if (loader.item?.dials) loader.item.dial(which, by) }
    Notch { sequence: "F1"; which: "left"; by: -1 }
    Notch { sequence: "F2"; which: "left" }
    Notch { sequence: "F3"; which: "left"; by: 1 }
    Notch { sequence: "F5"; which: "right"; by: -1 }
    Notch { sequence: "F6"; which: "right" }
    Notch { sequence: "F7"; which: "right"; by: 1 }
    Loader {
        id: loader
        width: root.width; height: root.view === "rotary" ? 400 : root.place
        sourceComponent: ({expanded: expanded, rotary: rotary, seats: seats})[root.view] ?? collapsed
    }
    Component { id: expanded; ExpandedView { cabin: root.photo ? root.cabin : ""; car: seen } }
    Component { id: seats; CabinPlugin.Panel { model: Car.cabin; page: root.page; onPageChanged: root.seatsPage = page; Component.onCompleted: root.seatsPage = page } }
    // What the car reports. The keys of the strip below are hands on the car's own switches, not controls of a view.
    CabinPlugin.Cabin { id: cabinNow; model: Car.cabin }
    readonly property var theCar: cabinNow.car
    readonly property var driverSeat: cabinNow.driver
    readonly property var passengerSeat: cabinNow.passenger
    LiveCar { id: seen; report: Presenter.car }
    Component {
        id: collapsed
        Rectangle { // a place on Home: two cards to a row
            color: Autumn.deep
            component Place: Item { width: (parent.width - 10) / 2; height: 56 }
            Row {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width; spacing: 10
                Place { Card { anchors.fill: parent; model: Car.climate; expandable: true; onExpand: root.view = "expanded" } }
                Place { CabinPlugin.Card { anchors.fill: parent; model: Car.cabin; expandable: true; onExpand: root.view = "seats" } }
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
            readonly property var charge: Car.cabin.state.charge ?? ({})
            readonly property var things: root.view === "seats" && root.seatsPage === "charging" ? [
                ["cable", () => !!charge.cable, v => { Car.set("chargePort", v); Car.set("chargeCable", v); Car.set("chargeCableLocked", v) }],
                ["charging", () => !!charge.charging, v => { Car.set("charging", v); Car.set("chargeLeft", v ? 4800 : 0) }],
                ["timer", () => charge.timer === 3, v => Car.set("chargeTimer", v ? 2 : 0)], ["fuel flap", () => !!charge.fuelFlap, v => Car.set("fuelFlap", v)],
                ["not known", () => charge.percent === undefined, v => { for (const n of ["charge", "chargeReal", "charging", "chargeLimit", "chargeCable", "chargePort", "chargeTimer", "fuelFlap"]) Car.set(n, v ? NaN : n === "charge" ? 64 : n === "chargeReal" ? 62 : n === "chargeLimit" ? 80 : 0) }]
            ] : root.view === "seats" ? [
                ["rear window L", () => (cabinNow.body.rearLeftWindow ?? 0) > 0, v => Car.set("leftRearWindow", v ? 70 : 0)], ["rear window R", () => (cabinNow.body.rearRightWindow ?? 0) > 0, v => Car.set("rightRearWindow", v ? 100 : 0)],
                ["position", () => driverSeat.slide > 50, v => Car.set("driver.slide", v ? 95 : 5)],
                ["height", () => driverSeat.height > 50, v => Car.set("driver.height", v ? 95 : 5)],
                ["seat angle", () => driverSeat.inclination > 50, v => Car.set("driver.inclination", v ? 95 : 5)],
                ["depth", () => driverSeat.depth > 50, v => Car.set("driver.depth", v ? 95 : 5)],
                ["cushion sides", () => driverSeat.cushionSides > 50, v => Car.set("driver.cushionSides", v ? 95 : 5)],
                ["backrest", () => driverSeat.recline > 50, v => Car.set("driver.recline", v ? 95 : 5)],
                ["back sides", () => driverSeat.backSides > 50, v => Car.set("driver.backSides", v ? 95 : 5)],
                ["lumbar up", () => driverSeat.lumbarHeight > 50, v => Car.set("driver.lumbarHeight", v ? 95 : 5)],
                ["lumbar out", () => driverSeat.lumbar > 50, v => Car.set("driver.lumbar", v ? 95 : 5)],
                ["headrest", () => driverSeat.headrest > 50, v => Car.set("driver.headrest", v ? 95 : 5)],
                ["heat", () => driverSeat.heating > 0, v => Car.set("driver.heatingCooling", v ? 100 : 0)], ["air", () => driverSeat.ventilation > 0, v => Car.set("driver.heatingCooling", v ? -100 : 0)]
            ] : [
                ["window L", () => theCar.leftWindow > 0, v => Car.set("leftWindow", v ? 70 : 0)], ["window R", () => theCar.rightWindow > 0, v => Car.set("rightWindow", v ? 100 : 0)],
                ["roof", () => theCar.sunroof > 0, v => Car.set("sunroof", v ? 100 : 0)], ["roof tilt", () => theCar.sunroof < 0, v => Car.set("sunroof", v ? -100 : 0)],
                ["wipers", () => theCar.wiping, v => Car.set("wiping", v)], ["mirrors in", () => theCar.leftMirrorFolded, v => { Car.set("leftMirrorFolded", v); Car.set("rightMirrorFolded", v) }],
                ["mirror heat", () => theCar.mirrorHeating, v => Car.set("mirrorHeating", v)], ["light", () => theCar.ambientOn, v => Car.set("ambientOn", v)],
                ["low beam", () => theCar.lowBeam, v => Car.set("lowBeam", v)], ["high beam", () => theCar.highBeam, v => Car.set("highBeam", v)],
                ["< turn", () => theCar.leftIndicator, v => Car.set("leftIndicator", v)], ["turn >", () => theCar.rightIndicator, v => Car.set("rightIndicator", v)],
                ["driving", () => (Car.cabin.state.motion ?? 0) === 3, v => Car.stand(v ? 3 : 1)], ["driver right", () => theCar.driverRight, v => Car.set("driverRight", v)], ["photo", () => root.photo, v => root.photo = v], ["plugin away", () => !Car.climate.available, v => Car.climate.available = !v],
                // a hand on the car's own knobs
                ["knob: warmer", () => false, () => Car.turn("Station.Row1.Driver.Temperature", Car.says("Station.Row1.Driver.Temperature") + 1)],
                ["knob: fan off", () => false, () => { Car.turn("Station.Row1.Driver.FanSpeed", 0); Car.turn("Station.Row1.Passenger.FanSpeed", 0) }],
                ["car refuses", () => Car.ways === Car.Refuses, v => Car.ways = v ? Car.Refuses : Car.Obeys],
                ["car is silent", () => Car.ways === Car.Silent, v => Car.ways = v ? Car.Silent : Car.Obeys],
                ["car is away", () => Car.ways === Car.Away, v => Car.ways = v ? Car.Away : Car.Obeys]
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
