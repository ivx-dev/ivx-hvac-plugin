import QtQuick

// The temperature as a thin line from cold to warm, with a thumb to draw.
Item {
    id: root
    property real from
    property real to
    property real step: 1
    property real value
    signal moved(real value)
    readonly property real part: Math.max(0, Math.min(1, (value - from) / (to - from)))
    implicitHeight: 44
    Rectangle {
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width; height: 6; radius: 3
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: Autumn.glow(0) }
            GradientStop { position: 0.5; color: Autumn.accent }
            GradientStop { position: 1; color: Autumn.air(1) }
        }
    }
    Rectangle { x: root.part * (root.width - width); anchors.verticalCenter: parent.verticalCenter; width: 24; height: 24; radius: 12; color: Autumn.lit; border { width: 3; color: Autumn.air(root.part) } }
    MouseArea {
        anchors.fill: parent
        preventStealing: true
        function send(x) {
            const part = Math.max(0, Math.min(1, (x - 12) / (width - 24)))
            root.moved(Math.round((root.from + part * (root.to - root.from)) / root.step) * root.step)
        }
        onPressed: mouse => send(mouse.x)
        onPositionChanged: mouse => send(mouse.x)
    }
}
