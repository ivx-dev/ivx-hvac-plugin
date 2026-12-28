import QtQuick

// The Cabin plugin's card on Home: the two front seats, and between them what is not as usual: what stands open, and what the
// car does not say.
Item {
    id: root
    signal opened
    property var scheme: null       // the System UI's colours on Home (Card.qml), or none: the plugin's own
    readonly property color calm: scheme ? scheme.text : "#c9b8aa"     // its words when all is as usual
    readonly property color heed: scheme ? scheme.warn : "#ffd9a8"      // something stands open
    required property CarState car
    required property SeatState driver
    required property SeatState passenger
    property var body: ({})         // Cabin.body
    property var charge: ({})       // Cabin.charge
    implicitWidth: 445
    implicitHeight: 56
    clip: true
    readonly property var open: {
        const all = [], one = (is, words) => { if (is) all.push(words) }
        const windows = [[car.leftWindow, qsTr("Front left window open")], [car.rightWindow, qsTr("Front right window open")],
            [body.rearLeftWindow, qsTr("Rear left window open")], [body.rearRightWindow, qsTr("Rear right window open")]].filter(is => is[0] > 0)
        one(windows.length === 1, windows[0]?.[1])
        one(windows.length > 1, windows.length === 4 ? qsTr("All windows open") : qsTr("%1 windows open").arg(windows.length))
        one(car.hasSunroof && car.sunroof > 0, qsTr("Roof open"))
        one(car.hasSunroof && car.sunroof < 0, qsTr("Roof tilted"))
        const doors = ["frontLeftDoor", "frontRightDoor", "rearLeftDoor", "rearRightDoor"].filter(name => body[name]).length
        one(doors === 1, qsTr("Door open"))
        one(doors > 1, qsTr("%1 doors open").arg(doors))
        one(body.trunk, qsTr("Trunk open"))
        one(body.hood, qsTr("Hood open"))
        one(charge.port && !charge.cable, qsTr("Charge port open"))       // with the cable in it, it has to be
        one(charge.fuelFlap, qsTr("Fuel flap open"))
        one(charge.charging, charge.percent === undefined ? qsTr("Charging") : qsTr("Charging, %1 %").arg(charge.percent))
        one(car.leftMirrorFolded || car.rightMirrorFolded, qsTr("Mirror folded"))
        return all
    }
    readonly property bool known: !isNaN(car.leftWindow) && !isNaN(car.rightWindow) && !(car.hasSunroof && isNaN(car.sunroof))
    readonly property bool rearKnown: body.rearLeftWindow !== undefined && body.rearRightWindow !== undefined
    readonly property bool bodyKnown: ["frontLeftDoor", "frontRightDoor", "rearLeftDoor", "rearRightDoor", "trunk", "hood"].every(name => body[name] !== undefined)
    readonly property string words: open.length ? open.join(" · ") : known ? !rearKnown ? qsTr("Rear windows not known") : bodyKnown ? qsTr("All closed") : qsTr("Windows and roof closed") : qsTr("Not known")
    component Small: Item {
        id: small
        property alias seat: figure.seat
        property bool turned
        width: root.width < 300 ? 52 : 74; height: root.height
        SeatFigure {
            id: figure
            anchors.centerIn: parent
            scale: (Math.min(root.height, 72) - 8) / height
            transform: Scale { origin.x: figure.width / 2; xScale: small.turned ? -1 : 1 }
        }
    }
    Small { x: 6; seat: root.car.driverRight ? root.passenger : root.driver; turned: true }
    Small { x: root.width - width - 6; seat: root.car.driverRight ? root.driver : root.passenger }
    Text {
        anchors.centerIn: parent
        width: root.width - 2 * (root.width < 300 ? 60 : 86)
        horizontalAlignment: Text.AlignHCenter; elide: Text.ElideRight
        wrapMode: Text.WordWrap; maximumLineCount: 2
        text: root.words; color: root.open.length ? root.heed : root.calm
        font { family: "Roboto Flex"; pixelSize: root.width < 300 ? 14 : 16; weight: Font.Medium }
    }
    MouseArea { anchors.fill: parent; onClicked: root.opened() }
}
