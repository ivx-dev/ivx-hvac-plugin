import QtQuick

// The Cabin plugin's view of the seats: how each stands, and which part moves now. It only shows. Below two thirds of the
// screen it is one seat, the driver's or the one that moved last; from there on both.
Item {
    id: root
    required property SeatState driver
    required property SeatState passenger
    property bool driverRight: false
    readonly property bool both: width >= 860
    property bool passengerLast: false
    readonly property var parts: [["slide", qsTr("Position")], ["height", qsTr("Height")], ["inclination", qsTr("Seat angle")],
        ["cushion", qsTr("Cushion angle")], ["depth", qsTr("Cushion depth")], ["cushionSides", qsTr("Cushion sides")],
        ["recline", qsTr("Backrest")], ["backSides", qsTr("Backrest sides")],
        ["lumbarHeight", qsTr("Lumbar height")], ["lumbar", qsTr("Lumbar depth")], ["headrest", qsTr("Headrest")]]
    clip: true
    Rectangle {
        anchors.fill: parent
        gradient: Gradient { GradientStop { position: 0; color: "#33221a" } GradientStop { position: 1; color: "#14100e" } }
    }
    component Panel: Item {
        id: panel
        required property SeatState seat
        required property string name
        property bool turned: false         // it looks to the right
        property string moving
        signal moved
        height: root.height
        Timer { id: rest; interval: 1200; onTriggered: panel.moving = "" }
        function saw(part) { moving = part; rest.restart(); moved() }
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
        readonly property real list: root.both ? 160 : 0
        Item { // the seat, its back to the screen's side
            x: panel.turned ? 0 : panel.list
            width: parent.width - panel.list; height: root.both ? parent.height : parent.height - facts.height - 18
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
            scale: Math.min(1, parent.height / 400) * (root.both ? 0.78 : 0.66)
            x: (panel.turned ? middle : 1 - middle) * (panel.width - panel.list) + (panel.turned ? 0 : panel.list) - width / 2
            y: (root.both ? 10 : 6) - height * (1 - scale) / 2
            seat: panel.seat; moving: panel.moving
        }
        Text {
            x: root.both ? facts.x : panel.turned ? 24 : parent.width - width - 24
            y: root.both ? facts.y - 32 : 14
            text: panel.name + (panel.seat.easyEntry ? qsTr(" · easy entry") : panel.seat.memory ? (panel.seat.saving ? qsTr(" · saved as ") : qsTr(" · memory ")) + panel.seat.memory : ""); color: "#e9ddd3"; font { family: "Montserrat"; pixelSize: 18; weight: Font.Medium }
        }
        Grid { // before the seat; where there is one only, under it
            id: facts
            columns: root.both ? 1 : 3
            columnSpacing: 26; rowSpacing: root.both ? Math.max(5, (panel.height - 300) / 9) : 9
            readonly property real each: root.both ? panel.list - 24 : (panel.width - 48 - 2 * columnSpacing) / 3
            x: !root.both ? 24 : panel.turned ? panel.width - width - 18 : 18
            y: root.both ? (panel.height - height) / 2 + 14 : panel.height - height - 12
            Repeater {
                model: root.parts.filter(one => !isNaN(panel.seat[one[0]]))   // what this seat has
                Column {
                    id: part
                    required property var modelData
                    readonly property bool now: panel.moving === modelData[0]
                    width: facts.each; spacing: 5
                    Text { text: part.modelData[1]; color: part.now ? "#fff4e8" : "#c9b8aa"; font { family: "Montserrat"; pixelSize: 13 } }
                    Rectangle {
                        width: parent.width; height: 3; radius: 1.5; color: "#3d3029"
                        Rectangle {
                            x: panel.seat[part.modelData[0]] / 100 * (parent.width - width); anchors.verticalCenter: parent.verticalCenter
                            width: part.now ? 12 : 9; height: width; radius: width / 2; color: part.now ? "#ffd9a8" : "#d97757"
                        }
                    }
                }
            }
        }
    }
    Panel {
        x: root.both && root.driverRight ? root.width / 2 : 0
        width: root.both ? root.width / 2 : root.width
        visible: root.both || !root.passengerLast
        seat: root.driver; name: qsTr("Driver"); onMoved: root.passengerLast = false
        turned: !root.driverRight
    }
    Panel {
        x: root.both && !root.driverRight ? root.width / 2 : 0
        width: root.both ? root.width / 2 : root.width
        visible: root.both || root.passengerLast
        seat: root.passenger; name: qsTr("Passenger"); onMoved: root.passengerLast = true
        turned: root.driverRight
    }
}
