import QtQuick

// The fan: a bar of steps that grow, between a small fan (less) and a large one (more). A tap on the bar sets the step.
Item {
    id: root
    property int value
    property int steps: 7
    property bool on: true
    property int how: 0
    signal chosen(int step)
    signal step(int by)
    implicitWidth: 236
    implicitHeight: 60
    Key { id: less; anchors.left: parent.left; width: 44; height: parent.height; lined: false; glyph: "fan"; glyphSize: 21; onPressed: root.step(-1) }
    Key { id: more; anchors.right: parent.right; width: 50; height: parent.height; lined: false; glyph: "fan"; glyphSize: 33; onPressed: root.step(1) }
    Item {
        id: bar
        opacity: [1, 0.55, 0.3][root.how]
        Behavior on opacity { NumberAnimation { duration: 180 } }
        anchors { left: less.right; right: more.left; leftMargin: 2; rightMargin: 4; top: parent.top; bottom: parent.bottom }
        Repeater {
            model: root.steps
            Rectangle {
                required property int index
                x: index * bar.width / root.steps; width: bar.width / root.steps - 3
                anchors.verticalCenter: parent.verticalCenter
                height: 3 + index * 7 / Math.max(1, root.steps - 1); radius: 1
                color: root.on && root.how !== 2 && index < root.value ? Autumn.step(index / Math.max(1, root.steps - 1)) : Autumn.rail
                Behavior on color { ColorAnimation { duration: 120 } }
            }
        }
        MouseArea {
            anchors.fill: parent
            preventStealing: true
            function send(x) {
                const step = Math.max(1, Math.min(root.steps, Math.floor(x * root.steps / width) + 1))
                if (step !== last) root.chosen(last = step)
            }
            property int last
            onPressed: m => { last = 0; send(m.x) }
            onPositionChanged: m => send(m.x)
        }
    }
}
