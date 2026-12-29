import QtQuick

// The Cabin plugin's view: how each front seat stands and which part moves now; or, on the other pages, the doors, or how it charges. Under all the
// windows and the roof. Of a seat only its place is set from here, back and forward: along its line, or with the car's dials, which
// the seat has from when it is touched until a press or a rest. Below two thirds of the
// screen it is one seat, the driver's or the one that moved last; from there on both.
Item {
    id: root
    required property SeatState driver
    required property SeatState passenger
    property bool driverRight: false
    property bool standIn: false
    property Cabin cabin: null      // whose windows and roof; none: the seats alone
    readonly property real strip: cabin ? 56 : 0
    property string page: "seats"   // or doors, or charging
    // With the top bar's menu (IVX-HMI-BAR) the shell says the page, a node of the menu (model.view): seats, seats/driver,
    // seats/passenger, doors, charging; its own keys are then not drawn. Without one (its own host) its keys choose.
    property bool menu: false
    property string told: ""
    onToldChanged: follow()
    onMenuChanged: follow()
    Component.onCompleted: follow()
    function follow() {
        if (!menu || !told) return
        const top = told.split("/")[0]
        page = top === "doors" || top === "charging" ? top : "seats"
        if (top === "seats" && told !== "seats") passengerLast = told === "seats/passenger"
    }
    readonly property bool seats: page === "seats"
    readonly property bool doors: page === "doors"
    property bool footed: false     // signs are over the two lower corners
    readonly property bool both: width >= 860
    property bool passengerLast: false
    readonly property var parts: [["height", qsTr("Height")], ["inclination", qsTr("Seat angle")],
        ["cushion", qsTr("Cushion angle")], ["depth", qsTr("Cushion depth")], ["cushionSides", qsTr("Cushion sides")],
        ["recline", qsTr("Backrest")], ["backSides", qsTr("Backrest sides")],
        ["lumbarHeight", qsTr("Lumbar height")], ["lumbar", qsTr("Lumbar depth")], ["headrest", qsTr("Headrest")]]
    property int chosen: 0          // whose seat has the dials: Cabin's number of it
    property bool turns: true       // the shell gives the car's dials to what is in the middle, not to the left window
    readonly property bool dials: turns && chosen > 0 && seats && visible && (cabin?.can(Cabin.Slide, chosen) ?? false)
    function choose(who) { chosen = who; dialsRest.restart() }
    function dial(by) {             // a notch, or 0: a press
        if (!dials || by === 0) { chosen = 0; return }
        dialsRest.restart()
        const now = cabin.request(Cabin.Slide, chosen), at = now.phase === Cabin.Moving ? now.to : (chosen === 1 ? driver : passenger).slide
        cabin.move(Cabin.Slide, Math.max(0, Math.min(100, Math.round(at) + 2 * by)), chosen)
    }
    onPageChanged: chosen = 0
    Timer { id: dialsRest; interval: 10000; onTriggered: root.chosen = 0 }
    clip: true
    Rectangle {
        anchors.fill: parent
        gradient: Gradient { GradientStop { position: 0; color: "#33221a" } GradientStop { position: 1; color: "#14100e" } }
    }
    component Seat: Item {
        id: panel
        required property SeatState seat
        required property string name
        required property int who           // Cabin's number of the seat
        property bool turned: false         // it looks to the right
        property string moving
        signal moved
        height: root.height - root.strip
        Timer { id: rest; interval: 1200; onTriggered: panel.moving = "" }
        function saw(part) { if (seat.still) return; moving = part; rest.restart(); moved() }
        Connections {
            target: panel.seat
            function onSlideChanged() { panel.saw("slide") }
            function onHeightChanged() { panel.saw("height") }
            function onInclinationChanged() { panel.saw("inclination") }
            function onCushionChanged() { panel.saw("cushion") }
            function onDepthChanged() { panel.saw("depth") }
            function onCushionSidesChanged() { panel.saw("cushionSides") }
            function onReclineChanged() { panel.saw("recline") }
            function onBackSidesChanged() { panel.saw("backSides") }
            function onLumbarHeightChanged() { panel.saw("lumbarHeight") }
            function onLumbarChanged() { panel.saw("lumbar") }
            function onHeadrestChanged() { panel.saw("headrest") }
        }
        readonly property real above: root.cabin && !root.both ? 36 : 0       // under the pages' keys
        readonly property real list: root.both ? Math.min(290, width * 0.53) : 0
        Item { // the seat, its back to the screen's side
            x: panel.turned ? 0 : panel.list; y: panel.above
            width: parent.width - panel.list; height: root.both ? parent.height : place.y - 2 - panel.above
            SeatFigure {
                id: figure
                anchors.centerIn: parent
                scale: Math.min(parent.width / width, (parent.height - 12) / height)
                seat: panel.seat; moving: panel.moving
                transform: Scale { origin.x: figure.width / 2; xScale: panel.turned ? -1 : 1 }
            }
        }
        SeatFront { // in the room before the backrest
            readonly property real middle: root.both ? 0.62 : 0.76
            scale: root.both ? Math.min(1, parent.height / 400) * 0.78 : Math.min(0.66, (place.y - 10 - panel.above) / height)
            x: (panel.turned ? middle : 1 - middle) * (panel.width - panel.list) + (panel.turned ? 0 : panel.list) - width / 2
            y: panel.above + (root.both ? 10 : 6) - height * (1 - scale) / 2
            seat: panel.seat; moving: panel.moving
        }
        Text {
            readonly property real middle: (panel.turned ? 0.62 : 0.38) * (panel.width - panel.list) + (panel.turned ? 0 : panel.list)
            x: root.both ? middle - width / 2 : panel.turned ? 24 : parent.width - width - 24
            y: root.both ? panel.height * 0.41 : 14
            visible: root.both || !root.cabin
            text: panel.name + (panel.seat.easyEntry ? qsTr(" · easy entry") : panel.seat.memory ? (panel.seat.saving ? qsTr(" · saved as ") : qsTr(" · memory ")) + panel.seat.memory : ""); color: "#e9ddd3"; font { family: "Roboto Flex"; pixelSize: 18; weight: Font.Medium }
        }
        MouseArea { // a finger on the seat gives it the dials
            objectName: "seat" + panel.who
            enabled: root.cabin
            x: panel.turned ? 0 : panel.list; y: panel.above; width: panel.width - panel.list; height: (root.both ? panel.height : place.y) - y
            onClicked: root.choose(root.chosen === panel.who ? 0 : panel.who)
        }
        Item { // its place, back and forward
            id: place
            readonly property var request: root.cabin ? root.cabin.request(Cabin.Slide, panel.who) : ({phase: 0})
            readonly property bool chosen: root.dials && root.chosen === panel.who
            x: facts.x; y: facts.y - height - 6
            width: 2 * facts.each + facts.columnSpacing + (root.both ? 0 : facts.each + facts.columnSpacing); height: 46
            Text {
                width: parent.width; elide: Text.ElideRight
                text: qsTr("Position") + (place.request.phase === 2 ? qsTr(": refused") : place.request.phase === 3 ? qsTr(": it stopped") : place.chosen ? qsTr(" · turn the dial") : "")
                color: place.chosen || panel.moving === "slide" || place.request.phase > 1 ? "#fff4e8" : "#c9b8aa"; font { family: "Roboto Flex"; pixelSize: 13; weight: Font.Medium }
            }
            Slide {
                objectName: "place" + panel.who
                anchors { fill: parent; topMargin: 12 }
                line: 19; thick: 6; thumb: 20
                value: panel.seat.slide; to: place.request.phase === 1 ? place.request.to : NaN
                can: root.cabin?.can(Cabin.Slide, panel.who) ?? false
                onTouched: root.choose(panel.who)
                onMoved: to => root.cabin.move(Cabin.Slide, to, panel.who)
            }
            Rectangle { visible: place.chosen; anchors { fill: parent; margins: -4; topMargin: -3; bottomMargin: -2 } radius: 10; color: "transparent"; border { width: 1.5; color: "#d97757" } }
        }
        Grid { // before the seat; where there is one only, under it
            id: facts
            columns: root.both ? 2 : 3
            columnSpacing: root.both ? 18 : 26; rowSpacing: root.both ? Math.min(22, (panel.height - 238) / 4) : 9
            readonly property real each: root.both ? (panel.list - 24 - columnSpacing) / 2 : (panel.width - 48 - 2 * columnSpacing) / 3
            x: !root.both ? 24 : panel.turned ? panel.width - width - 18 : 18
            y: root.both ? 110 + Math.max(0, panel.height - 114 - height) / 2 : panel.height - height - 12
            Repeater {
                model: root.parts.filter(one => !isNaN(panel.seat[one[0]]))   // what this seat has
                Column {
                    id: part
                    required property var modelData
                    readonly property bool now: panel.moving === modelData[0]
                    width: facts.each; spacing: 5
                    Text { text: part.modelData[1]; color: part.now ? "#fff4e8" : "#c9b8aa"; font { family: "Roboto Flex"; pixelSize: 13 } }
                    Slide { width: parent.width; height: 3; thumb: part.now ? 13 : 9; accent: part.now ? "#ffd9a8" : "#d97757"; value: panel.seat[part.modelData[0]]; shown: true }
                }
            }
        }
    }
    Seat {
        x: root.both && root.driverRight ? root.width / 2 : 0
        width: root.both ? root.width / 2 : root.width
        visible: root.seats && (root.both || !root.passengerLast)
        seat: root.driver; name: qsTr("Driver"); who: 1; onMoved: root.passengerLast = false
        turned: !root.driverRight
    }
    Seat {
        x: root.both && !root.driverRight ? root.width / 2 : 0
        width: root.both ? root.width / 2 : root.width
        visible: root.seats && (root.both || root.passengerLast)
        seat: root.passenger; name: qsTr("Passenger"); who: 2; onMoved: root.passengerLast = true
        turned: root.driverRight
    }
    Doors {
        visible: root.doors
        cabin: root.cabin
        anchors { fill: parent; topMargin: 42; bottomMargin: root.strip + 6; leftMargin: 10; rightMargin: 10 }
    }
    Charging {
        visible: root.page === "charging"
        charge: root.cabin?.charge ?? ({})
        anchors { fill: parent; topMargin: 42; bottomMargin: root.strip + 6; leftMargin: 16; rightMargin: 16 }
    }
    Row { // the pages; where there is one seat only, each has its own
        id: pages
        visible: root.cabin && !root.menu
        anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: 5 }
        spacing: 4
        Repeater {
            model: root.both ? [["seats", qsTr("Seats")], ["doors", qsTr("Doors")], ["charging", qsTr("Charging")]] : [["driver", qsTr("Driver")], ["passenger", qsTr("Passenger")], ["doors", qsTr("Doors")], ["charging", qsTr("Charging")]]
            Rectangle {
                id: page
                required property var modelData
                readonly property bool on: modelData[0] === "doors" || modelData[0] === "charging" ? root.page === modelData[0] : root.seats && (root.both || root.passengerLast === (modelData[0] === "passenger"))
                objectName: "page " + modelData[0]
                width: root.both ? 96 : 84; height: 30; radius: 15; color: on ? "#5a3a2c" : "#2b211c"; border.color: on ? "#d97757" : "#4d3d33"
                Text { anchors.centerIn: parent; text: page.modelData[1]; color: page.on ? "#fff4e8" : "#c9b8aa"; font { family: "Roboto Flex"; pixelSize: 13; weight: Font.Medium } }
                MouseArea { anchors { fill: parent; margins: -5 } onClicked: { const to = page.modelData[0]; root.page = to === "doors" || to === "charging" ? to : "seats"; if (!root.both && root.seats) root.passengerLast = page.modelData[0] === "passenger" } }
            }
        }
    }
    Openings {
        visible: root.cabin
        cabin: root.cabin
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: root.footed ? 46 : 16; rightMargin: root.footed ? 46 : 16 }
        height: root.strip
    }
    Text { // whose cabin it is
        objectName: "standIn"
        visible: root.standIn && root.seats
        x: root.both ? (parent.width - width) / 2 : 24
        anchors { top: pages.bottom; topMargin: root.both ? 2 : 8 }
        text: qsTr("Stand-in: not this car"); color: "#c9b8aa"; font { family: "Roboto Flex"; pixelSize: 12 }
    }
}
