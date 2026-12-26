import QtQuick

// The windows and the roof: where they stand, and where they are to go. A window goes where the finger leaves it; the roof has
// three places, and the key of the one that it goes to stops it. What cannot be asked for is pale. The rear windows are
// only in the full view, the owner's word.
Item {
    id: root
    property Cabin cabin
    readonly property bool rear: width >= 760
    readonly property real gap: width < 600 ? 14 : 24
    readonly property real side: (width - roof.width - 2 * gap) / 2        // of the roof: a front window and a rear one
    readonly property real each: rear ? (side - gap) / 2 : side
    function about(name, value, now) {
        if (now.phase === 2) return qsTr("%1: refused").arg(name)
        if (now.phase === 3) return qsTr("%1: it stopped").arg(name)
        return isNaN(value) ? qsTr("%1: not known").arg(name) : name
    }
    component Words: Text { y: 5; color: "#c9b8aa"; font { family: "Roboto Flex"; pixelSize: 13 } elide: Text.ElideRight }

    component Window: Item {
        id: window
        property string name
        property int part
        property real value         // NaN: not known
        property real seen: value   // it glides between two reports
        Behavior on seen { enabled: !isNaN(window.value) && !isNaN(window.seen); SmoothedAnimation { velocity: 45 } }
        readonly property var now: root.cabin ? root.cabin.request(part) : ({phase: 0})
        readonly property bool can: root.cabin?.can(part) ?? false
        readonly property bool known: !isNaN(value)
        width: root.each; height: root.height
        Words {
            width: parent.width; color: window.now.phase > 1 ? "#ffd9a8" : "#c9b8aa"
            text: root.about(window.name, window.value, window.now) + (window.now.phase > 1 || !window.known ? "" : window.value < 0.5 ? qsTr(" · closed") : ` · ${Math.round(window.value)} %`)
        }
        Slide {
            objectName: "window" + window.part
            anchors { fill: parent; topMargin: 14 }
            line: height / 2 + 4; thick: 6; thumb: 20
            value: window.seen; to: window.now.phase === 1 ? window.now.to : NaN; can: window.can
            onMoved: to => root.cabin.move(window.part, to)
        }
    }
    readonly property var car: cabin ? cabin.car : null
    readonly property var body: cabin ? cabin.body : ({})
    readonly property real other: width - side
    Window { name: root.rear ? qsTr("Front left") : qsTr("Left"); part: Cabin.LeftWindow; value: root.car ? root.car.leftWindow : NaN }
    Window { visible: root.rear; x: root.side - width; name: qsTr("Rear left"); part: Cabin.RearLeftWindow; value: root.body.rearLeftWindow ?? NaN }
    Window { x: root.other; name: root.rear ? qsTr("Front right") : qsTr("Right"); part: Cabin.RightWindow; value: root.car ? root.car.rightWindow : NaN }
    Window { visible: root.rear; x: root.width - width; name: qsTr("Rear right"); part: Cabin.RearRightWindow; value: root.body.rearRightWindow ?? NaN }
    Item {
        id: roof
        readonly property var now: root.cabin ? root.cabin.request(Cabin.Roof) : ({phase: 0})
        readonly property real value: root.car ? root.car.sunroof : NaN
        anchors.horizontalCenter: parent.horizontalCenter
        width: root.width < 600 ? 168 : 270; height: root.height
        Words { width: parent.width; horizontalAlignment: Text.AlignHCenter; color: roof.now.phase > 1 ? "#ffd9a8" : "#c9b8aa"; text: root.about(qsTr("Roof"), roof.value, roof.now) }
        Row {
            y: 22; spacing: 4
            Repeater {
                model: [[-100, qsTr("Tilt")], [0, qsTr("Close")], [100, qsTr("Open")]]
                Rectangle {
                    id: key
                    required property var modelData
                    readonly property bool going: roof.now.phase === 1 && roof.now.to === modelData[0]
                    readonly property bool here: roof.now.phase !== 1 && Math.abs(roof.value - modelData[0]) < 1
                    readonly property bool can: (root.cabin?.can(Cabin.Roof) ?? false) && !(modelData[0] < 0 && roof.value > 1)     // an open roof is closed first
                    objectName: "roof" + modelData[0]
                    width: (roof.width - 8) / 3; height: 30; radius: 8
                    color: touch.pressed ? "#d97757" : here ? "#5a3a2c" : "#2b211c"
                    border { width: key.going ? 2 : 1; color: key.going ? "#ffd9a8" : here ? "#d97757" : "#4d3d33" }
                    opacity: can ? 1 : 0.4
                    Text { anchors.centerIn: parent; text: key.going ? qsTr("Stop") : key.modelData[1]; color: "#e9ddd3"; font { family: "Roboto Flex"; pixelSize: 14; weight: Font.Medium } }
                    MouseArea {
                        id: touch
                        anchors { fill: parent; topMargin: -6; bottomMargin: -4 }
                        enabled: key.can
                        onClicked: key.going ? root.cabin.stop(Cabin.Roof) : root.cabin.move(Cabin.Roof, key.modelData[0])
                    }
                }
            }
        }
    }
}
