import QtQuick

// A rotary encoder of the car, as the host shows it: a ring to turn (wheel, or drag round it), a round screen to press.
Item {
    id: root
    default property alias screen: hole.data
    readonly property var face: hole.children[0]
    width: 396; height: 396
    property real angle: 0
    function turn(by) { angle += by * 12; face.turn(by) }
    Rectangle {
        anchors.fill: parent; radius: 198
        border.width: 1; border.color: "#5b4a3f"
        gradient: Gradient { GradientStop { position: 0; color: "#473a32" } GradientStop { position: 1; color: "#171210" } }
    }
    Repeater { // the ring's grip
        model: 60
        Rectangle {
            required property int index
            x: 197; y: 4; width: 2; height: 13; radius: 1; color: "#70000000"
            transform: Rotation { origin.x: 1; origin.y: 194; angle: index * 6 + root.angle }
        }
    }
    Rectangle { anchors.centerIn: parent; width: 356; height: 356; radius: 178; color: "black" }
    MouseArea {
        anchors.fill: parent
        property real last
        property real sum
        property bool turned
        function at(m) { return Math.atan2(m.y - 198, m.x - 198) * 180 / Math.PI }
        onPressed: m => { last = at(m); sum = 0; turned = false }
        onPositionChanged: m => {
            const now = at(m)
            sum += (now - last + 540) % 360 - 180
            last = now
            while (Math.abs(sum) >= 12) { const by = Math.sign(sum); sum -= by * 12; turned = true; root.turn(by) }
        }
        onReleased: m => { if (!turned && Math.hypot(m.x - 198, m.y - 198) < 175) root.face.press() }
        onWheel: w => { if (w.angleDelta.y) root.turn(Math.sign(w.angleDelta.y)) }
    }
    Item { id: hole; anchors.centerIn: parent; width: 350; height: 350 }
}
