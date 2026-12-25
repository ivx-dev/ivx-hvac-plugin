import QtQuick
import QtQuick.Shapes

// One wiper, its foot at 0,0. The windscreen leans away, so its circle is seen flat.
Item {
    id: root
    property real angle: 0      // 0 at rest, to 1
    property real length: 170
    property bool moving: false
    transform: Scale { yScale: 0.56 }
    Shape {
        opacity: root.moving ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: 500 } }
        preferredRendererType: Shape.CurveRenderer
        ShapePath { // what it keeps clear
            strokeColor: "transparent"; fillColor: "#12ffe6d2"
            PathAngleArc { centerX: 0; centerY: 0; radiusX: root.length; radiusY: root.length; startAngle: -4; sweepAngle: -112 }
            PathAngleArc { centerX: 0; centerY: 0; radiusX: root.length * 0.28; radiusY: root.length * 0.28; startAngle: -116; sweepAngle: 112; moveToStart: false }
        }
    }
    Item {
        rotation: -4 - 112 * root.angle
        transformOrigin: Item.TopLeft
        Rectangle { y: -2; width: root.length * 0.7; height: 4; radius: 2; color: "#0a0706"; border { width: 0.6; color: "#6b5546" } antialiasing: true }
        Rectangle { x: root.length * 0.28; y: -5.5; width: root.length * 0.72; height: 5; radius: 2; color: "#070504"; border { width: 0.8; color: root.moving ? "#c9a58a" : "#5b4638" } antialiasing: true }
    }
    Rectangle { x: -6; y: -7; width: 12; height: 14; radius: 6; color: "#1a1310"; border.color: "#5b4638" }
}
