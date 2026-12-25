import QtQuick
import QtQuick.Shapes
import "Icons.js" as Icons

// An icon, as large as fits a square of `size`.
Item {
    id: root
    property string name
    property color color: "white"
    property real size: 28
    property bool flipped: false
    readonly property var icon: Icons.icons[name === "down" ? "up" : name] ?? [1, 1, ""]
    implicitWidth: size
    implicitHeight: size
    Shape {
        width: root.icon[0]; height: root.icon[1]
        anchors.centerIn: parent
        scale: root.size / Math.max(width, height)
        transform: Scale {
            origin.x: root.icon[0] / 2; origin.y: root.icon[1] / 2
            xScale: root.flipped ? -1 : 1; yScale: root.name === "down" ? -1 : 1
        }
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: "transparent"; strokeWidth: -1
            fillColor: root.color; fillRule: ShapePath.OddEvenFill
            PathSvg { path: root.icon[2] }
        }
    }
}
