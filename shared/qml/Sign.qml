import QtQuick
import QtQuick.Shapes

// The shell's own signs, a cross and an arrow to the edge, for a view that has the whole room to itself.
Item {
    id: sign
    property string kind: "close"
    signal pressed
    width: 38; height: 38
    Rectangle { anchors { fill: parent; margins: 3 } radius: 16; color: touch.pressed ? "#d97757" : "#61000000" }
    Shape {
        anchors.centerIn: parent; width: 16; height: 16
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: "#e9ddd3"; strokeWidth: 2; fillColor: "transparent"; capStyle: ShapePath.RoundCap; joinStyle: ShapePath.RoundJoin
            PathSvg { path: sign.kind === "close" ? "M2 2 L14 14 M14 2 L2 14" : "M12 2 L5 8 L12 14 M1 1 V15" }
        }
    }
    MouseArea { id: touch; anchors.fill: parent; onClicked: sign.pressed() }
}
