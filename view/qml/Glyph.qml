import QtQuick
import QtQuick.Shapes
import "Icons.js" as Icons

// An icon in a square of `size`.
Item {
    id: root
    property string name
    property color color: "white"
    property real size: 32
    property bool flipped: false
    readonly property var icon: Icons.icons[name] ?? {}
    implicitWidth: size
    implicitHeight: size
    Shape {
        width: 32; height: 32
        anchors.centerIn: parent
        scale: root.size / 32
        transform: Scale { origin.x: 16; xScale: root.flipped ? -1 : 1 }
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: "transparent"; strokeWidth: -1
            fillColor: root.color; fillRule: ShapePath.WindingFill
            PathSvg { path: root.icon.fill ?? "" }
        }
        ShapePath {
            strokeColor: root.icon.stroke ? root.color : "transparent"; strokeWidth: root.icon.width ?? 1
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap; joinStyle: ShapePath.RoundJoin
            PathSvg { path: root.icon.stroke ?? "" }
        }
    }
}
