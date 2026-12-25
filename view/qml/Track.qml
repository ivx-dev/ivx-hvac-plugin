import QtQuick

// A slider on a coloured track.
Rectangle {
    id: root
    property real from
    property real to
    property real step: 1
    property real value
    property string glyph
    property string label
    property list<color> colors: ["#5b6470", "#d5dbe2"]
    property int ticks: 0
    signal moved(real value)
    readonly property real part: Math.max(0, Math.min(1, (value - from) / (to - from)))
    implicitHeight: 64
    radius: 16
    color: "#26ffffff"
    Glyph { id: icon; name: root.glyph; size: 28; anchors { left: parent.left; leftMargin: 16; verticalCenter: parent.verticalCenter } }
    Rectangle {
        id: bar
        anchors { left: icon.right; leftMargin: 16; right: number.left; rightMargin: 12; verticalCenter: parent.verticalCenter }
        height: 26
        radius: 13
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: root.colors[0] }
            GradientStop { position: 1; color: root.colors[1] }
        }
        Repeater {
            model: root.ticks
            Rectangle {
                required property int index
                x: 13 + (bar.width - 26) * (index + 1) / (root.ticks + 1); width: 2; height: bar.height; color: "#60101820"
            }
        }
        Rectangle { // what lies above the value is dimmed
            x: thumb.x + 13; width: bar.width - x; height: bar.height; color: "#b0202830"
            topRightRadius: 13; bottomRightRadius: 13
        }
        Rectangle { id: thumb; x: root.part * (bar.width - width); y: -3; width: 32; height: 32; radius: 11; color: "white" }
        MouseArea {
            anchors { fill: parent; margins: -14 }
            preventStealing: true
            function send(x) {
                const part = Math.max(0, Math.min(1, (x - 14 - 16) / (bar.width - 32)))
                root.moved(Math.round((root.from + part * (root.to - root.from)) / root.step) * root.step)
            }
            onPressed: mouse => send(mouse.x)
            onPositionChanged: mouse => send(mouse.x)
        }
    }
    Text {
        id: number
        anchors { right: parent.right; rightMargin: 14; verticalCenter: parent.verticalCenter }
        width: 48; horizontalAlignment: Text.AlignRight
        text: root.label; color: "white"; font.pixelSize: 20
    }
}
