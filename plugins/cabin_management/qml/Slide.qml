import QtQuick

// A line from 0 to 100 with a thumb where the thing stands. It is asked to go where the finger leaves it, not on the way there;
// until it is there, a ring says where it goes. What cannot be asked for is pale, but not what is there to be `shown` only.
Item {
    id: root
    property real value             // NaN: not known
    property real to: NaN
    property bool can: false
    property bool shown: false
    property real line: height / 2
    property real thick: 3
    property real thumb: 9
    property color accent: "#d97757"
    signal moved(real to)
    signal touched
    readonly property bool held: !isNaN(finger)
    property real finger: NaN
    readonly property real target: held ? finger : to
    readonly property real room: width - thumb
    opacity: can || shown ? 1 : 0.55
    Rectangle { x: root.thumb / 2; y: root.line - height / 2; width: root.room; height: root.thick; radius: height / 2; color: "#4a3a31" }
    Rectangle { x: root.thumb / 2; y: root.line - height / 2; visible: !isNaN(root.value); width: root.room * (root.value || 0) / 100; height: root.thick; radius: height / 2; color: root.accent }
    Rectangle { visible: !isNaN(root.value); x: root.room * (root.value || 0) / 100; y: root.line - height / 2; width: root.thumb; height: width; radius: width / 2; color: root.can ? "#e9ddd3" : root.accent }
    Rectangle {
        visible: !isNaN(root.target)
        x: root.room * (root.target || 0) / 100 - 3; y: root.line - height / 2
        width: root.thumb + 6; height: width; radius: width / 2; color: "transparent"; border { width: 2; color: "#ffd9a8" }
    }
    MouseArea {
        anchors.fill: parent
        enabled: root.can
        preventStealing: true
        function place(x) { const to = Math.round((x - root.thumb / 2) / root.room * 100); return to < 5 ? 0 : to > 95 ? 100 : to }
        onPressed: mouse => { root.finger = place(mouse.x); root.touched() }
        onPositionChanged: mouse => root.finger = place(mouse.x)
        onReleased: { const to = root.finger; root.finger = NaN; root.moved(to) }
        onCanceled: root.finger = NaN
    }
}
