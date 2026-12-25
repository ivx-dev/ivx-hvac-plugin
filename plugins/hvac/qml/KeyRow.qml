import QtQuick

// Keys in a row, in the middle while they fit. Where they do not, the row is drawn sideways with a finger, and it fades
// out at the side where more of them are.
Item {
    id: root
    default property alias keys: row.data
    property real margin: 16
    property real closest: 20
    readonly property bool scrolls: flick.contentWidth > flick.width + 1
    property alias position: flick.contentX
    property color ground
    implicitHeight: 64
    readonly property real bare: { let sum = 0; for (const key of row.children) sum += key.width; return sum }
    Flickable {
        id: flick
        anchors.fill: parent
        clip: true
        contentWidth: row.width + 2 * root.margin
        contentHeight: height
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.OvershootBounds
        interactive: root.scrolls
        Row {
            id: row
            x: Math.max(root.margin, (flick.width - width) / 2)
            // as wide apart as there is room; closer than this a finger meets two
            spacing: Math.max(root.closest, Math.min(52, (root.width - 2 * root.margin - root.bare) / Math.max(1, children.length - 1)))
        }
    }
    component Fade: Rectangle {
        property color from
        property color to
        width: 56; height: root.height
        Behavior on opacity { NumberAnimation { duration: 150 } }
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: from }
            GradientStop { position: 1; color: to }
        }
    }
    readonly property color none: Qt.rgba(ground.r, ground.g, ground.b, 0)
    Fade { from: root.ground; to: root.none; opacity: root.scrolls && !flick.atXBeginning ? 1 : 0 }
    Fade { anchors.right: parent.right; from: root.none; to: root.ground; opacity: root.scrolls && !flick.atXEnd ? 1 : 0 }
}
