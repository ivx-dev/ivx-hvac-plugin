import QtQuick
import QtQuick.Shapes

// The car from above, its front to the left: the doors, the hood and the trunk, each with a key that opens or closes it, and in
// its middle the locks of all. A key says how it stands; what is on its way has a bright edge.
Item {
    id: root
    property Cabin cabin
    readonly property var body: cabin ? cabin.body : ({})
    readonly property bool low: height < 290
    readonly property real side: Math.min(150, Math.max(92, width * 0.2))
    readonly property real middle: Math.min(520, width - 2 * side - 32)
    readonly property var locks: ["frontLeftLocked", "frontRightLocked", "rearLeftLocked", "rearRightLocked", "trunkLocked"].map(name => body[name]).filter(is => is !== undefined)
    readonly property bool locked: locks.length > 0 && locks.every(is => is)
    readonly property bool unlocked: locks.length > 0 && locks.every(is => !is)

    component Key: Rectangle {
        id: key
        property string name
        property int part
        property var open               // undefined: not known
        property bool shut: false       // it is locked
        property string words: open === undefined ? qsTr("Not known") : open ? qsTr("Open") : shut ? qsTr("Locked") : qsTr("Closed")
        property real next: open ? 0 : 100
        readonly property var now: root.cabin ? root.cabin.request(part) : ({phase: 0})
        readonly property bool can: (root.cabin?.can(part) ?? false) && !(shut && !open)
        objectName: "door" + part
        height: 44; radius: 10
        color: touch.pressed ? "#d97757" : open ? "#5a3a2c" : "#2b211c"
        border { width: now.phase === 1 ? 2 : 1; color: now.phase === 1 ? "#ffd9a8" : open ? "#d97757" : "#4d3d33" }
        Column {
            anchors.centerIn: parent
            opacity: key.can ? 1 : 0.5
            Text { anchors.horizontalCenter: parent.horizontalCenter; text: key.name; color: "#e9ddd3"; font { family: "Roboto Flex"; pixelSize: 14; weight: Font.Medium } }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: key.now.phase === 1 ? "…" : key.now.phase === 2 ? qsTr("Refused") : key.now.phase === 3 ? qsTr("Not done") : key.words
                color: key.open || key.now.phase > 1 ? "#ffd9a8" : "#c9b8aa"; font { family: "Roboto Flex"; pixelSize: 12 }
            }
        }
        MouseArea { id: touch; anchors.fill: parent; enabled: key.can && key.now.phase !== 1; onClicked: root.cabin.move(key.part, key.next) }
    }

    Item { // the car, 300 by 130
        id: car
        width: 300; height: 130
        anchors.centerIn: parent
        scale: Math.min(root.middle / width, (root.height - 2 * 44 - 36) / height)
        component Leaf: Rectangle { // a door, hung at its front edge
            property var open
            property bool near
            property real turn: open ? 58 : 0
            Behavior on turn { NumberAnimation { duration: 500; easing.type: Easing.InOutQuad } }
            width: 54; height: 5; radius: 2.5; color: open ? "#ffd9a8" : open === undefined ? "#4d3d33" : "#a8765c"
            y: near ? 119 : 6
            transform: Rotation { origin.x: 0; origin.y: 2.5; angle: (near ? 1 : -1) * turn }
        }
        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer
            ShapePath { // the body
                strokeColor: "#7a5f4e"; strokeWidth: 1.5
                fillGradient: LinearGradient { y2: 130; GradientStop { position: 0; color: "#4a362b" } GradientStop { position: 0.5; color: "#5d4537" } GradientStop { position: 1; color: "#33251e" } }
                PathSvg { path: "M34 10 C12 18 4 40 4 65 C4 90 12 112 34 120 L262 122 C286 120 296 100 296 65 C296 30 286 10 262 8 Z" }
            }
            ShapePath { // the glass
                strokeColor: "transparent"; fillColor: "#17110e"
                PathSvg { path: "M96 24 C84 45 84 85 96 106 L122 98 C114 80 114 50 122 32 Z M232 30 C240 50 240 80 232 100 L254 106 C264 85 264 45 254 24 Z M108 18 L246 18 L230 27 L128 27 Z M108 112 L246 112 L230 103 L128 103 Z" }
            }
        }
        Rectangle { // the hood
            x: root.body.hood ? 4 : 18; y: 28; width: 66; height: 74; radius: 16
            color: root.body.hood ? "#c98a66" : "transparent"; border { width: 1.5; color: root.body.hood ? "#ffd9a8" : "#7a5f4e" }
            Behavior on x { NumberAnimation { duration: 500 } }
        }
        Rectangle { // the trunk
            x: root.body.trunk ? 278 : 262; y: 28; width: 26; height: 74; radius: 10
            color: root.body.trunk ? "#c98a66" : "transparent"; border { width: 1.5; color: root.body.trunk ? "#ffd9a8" : "#7a5f4e" }
            Behavior on x { NumberAnimation { duration: 500 } }
        }
        Leaf { x: 112; open: root.body.frontRightDoor }
        Leaf { x: 174; open: root.body.rearRightDoor }
        Leaf { x: 112; near: true; open: root.body.frontLeftDoor }
        Leaf { x: 174; near: true; open: root.body.rearLeftDoor }
    }
    Text { // why nothing can be asked
        objectName: "why"
        visible: !!root.cabin && root.cabin.here && root.cabin.motion !== Cabin.Parked
        x: hood.x; y: hood.y + hood.height + 8; width: hood.width
        horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; color: "#ffd9a8"; font { family: "Roboto Flex"; pixelSize: 12 }
        text: root.cabin?.motion === Cabin.Drives ? qsTr("Only shown while the car moves") : root.cabin?.motion === Cabin.Ready ? qsTr("Only shown until the car is parked") : qsTr("Only shown: not known whether the car is parked")
    }
    readonly property real half: Math.min(190, (middle - 12) / 2)
    Key { x: root.width / 2 - width - 6; y: 0; width: root.half; name: qsTr("Front right"); part: Cabin.FrontRightDoor; open: root.body.frontRightDoor; shut: root.body.frontRightLocked ?? false }
    Key { x: root.width / 2 + 6; y: 0; width: root.half; name: qsTr("Rear right"); part: Cabin.RearRightDoor; open: root.body.rearRightDoor; shut: root.body.rearRightLocked ?? false }
    Key { x: root.width / 2 - width - 6; y: root.height - height; width: root.half; name: qsTr("Front left"); part: Cabin.FrontLeftDoor; open: root.body.frontLeftDoor; shut: root.body.frontLeftLocked ?? false }
    Key { x: root.width / 2 + 6; y: root.height - height; width: root.half; name: qsTr("Rear left"); part: Cabin.RearLeftDoor; open: root.body.rearLeftDoor; shut: root.body.rearLeftLocked ?? false }
    Key { id: hood; x: root.width / 2 - root.middle / 2 - 8 - width; anchors.verticalCenter: parent.verticalCenter; width: root.side; name: qsTr("Hood"); part: Cabin.Hood; open: root.body.hood }
    Key { x: root.width / 2 + root.middle / 2 + 8; anchors.verticalCenter: parent.verticalCenter; width: root.side; name: qsTr("Trunk"); part: Cabin.Trunk; open: root.body.trunk; shut: root.body.trunkLocked ?? false }
    Key { // the locks: of what is partly locked, the first press locks the rest
        x: car.x + car.width / 2 + 26 * car.scale - width / 2; anchors.verticalCenter: parent.verticalCenter; width: 92
        name: root.locked ? qsTr("Unlock") : qsTr("Lock"); part: Cabin.Locks; next: root.locked ? 0 : 100
        words: root.locked ? qsTr("Locked") : root.unlocked ? qsTr("Unlocked") : root.locks.length ? qsTr("Partly") : qsTr("Not known")
    }
}
