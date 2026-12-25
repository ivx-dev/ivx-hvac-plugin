import QtQuick

// The Cabin plugin's card on Home: the two front seats, and between them what is not as usual: what stands open, and what the
// car does not say.
Item {
    id: root
    signal opened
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
        const left = car.leftWindow > 0, right = car.rightWindow > 0
        one(left && right, qsTr("Windows open"))
        one(left && !right, qsTr("Left window open"))
        one(right && !left, qsTr("Right window open"))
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
    readonly property bool bodyKnown: ["frontLeftDoor", "frontRightDoor", "rearLeftDoor", "rearRightDoor", "trunk", "hood"].every(name => body[name] !== undefined)
    readonly property string words: open.length ? open.join(" · ") : known ? bodyKnown ? qsTr("All closed") : qsTr("Windows and roof closed") : qsTr("Not known")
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
        text: root.words; color: root.open.length ? "#ffd9a8" : "#c9b8aa"
        font { family: "Montserrat"; pixelSize: root.width < 300 ? 14 : 16; weight: Font.Medium }
    }
    MouseArea { anchors.fill: parent; onClicked: root.opened() }
}
