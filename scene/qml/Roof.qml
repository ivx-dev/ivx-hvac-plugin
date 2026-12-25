import QtQuick
import QtQuick.Shapes

// The glass in the roof, seen from the front seats: its front edge is below, its rear edge above and wider. The panel slides
// back over the roof; tilted, only its rear edge stands up. `open`: -100 tilted, 0 closed, 100 open; NaN: not known, then
// only the outline is drawn, dashed.
Item {
    id: root
    property real open: 0
    property real front: width * 0.42       // half as wide at the front as this
    property color sky: "#a8765c"
    property color frame: "#4d3d33"
    readonly property bool known: !isNaN(open)
    readonly property real slid: known ? Math.max(0, Math.min(1, open / 100)) : 0
    readonly property real tilted: known ? Math.max(0, Math.min(1, -open / 100)) : 0
    readonly property bool moved: slid + tilted > 0.01
    // the glass that is still there, from its rear edge to its front edge
    readonly property real rearEdge: height * 0.2 * tilted
    readonly property real frontEdge: height * (1 - 0.94 * slid)
    function half(y) { return width / 2 + (front - width / 2) * y / height }
    function across(y1, y2) { return [Qt.point(width / 2 - half(y1), y1), Qt.point(width / 2 + half(y1), y1), Qt.point(width / 2 + half(y2), y2), Qt.point(width / 2 - half(y2), y2), Qt.point(width / 2 - half(y1), y1)] }
    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        ShapePath { // the sky
            strokeColor: "transparent"
            fillGradient: LinearGradient { y1: 0; y2: root.height
                GradientStop { position: 0; color: root.known ? Qt.darker(root.sky, 1.5) : "transparent" } GradientStop { position: 1; color: root.known ? root.sky : "transparent" } }
            PathPolyline { path: root.across(0, root.height) }
        }
        ShapePath { // the glass, dark, with a light over it
            strokeColor: "transparent"
            fillGradient: LinearGradient { x1: root.width * 0.2; y1: 0; x2: root.width * 0.72; y2: root.height * 1.6
                GradientStop { position: 0; color: root.known ? "#ee17110e" : "transparent" }
                GradientStop { position: 0.44; color: root.known ? "#e0211813" : "transparent" }
                GradientStop { position: 0.5; color: root.known ? "#c44a382f" : "transparent" }
                GradientStop { position: 0.58; color: root.known ? "#d02c211b" : "transparent" }
                GradientStop { position: 0.64; color: root.known ? "#e0211813" : "transparent" }
                GradientStop { position: 1; color: root.known ? "#ee17110e" : "transparent" } }
            PathPolyline { path: root.across(root.rearEdge, root.frontEdge) }
        }
        ShapePath { // the edge that has moved
            readonly property real y0: root.slid > 0 ? root.frontEdge : root.rearEdge
            strokeColor: root.moved ? "#d8ffe6d2" : "transparent"; strokeWidth: 1.8; fillColor: "transparent"
            startX: root.width / 2 - root.half(y0) + 1; startY: y0
            PathLine { x: root.width / 2 + root.half(root.slid > 0 ? root.frontEdge : root.rearEdge) - 1; y: root.slid > 0 ? root.frontEdge : root.rearEdge }
        }
        ShapePath { // the frame
            strokeColor: root.known ? root.frame : "#8c7d71"; strokeWidth: 1.6; fillColor: "transparent"; joinStyle: ShapePath.RoundJoin
            strokeStyle: root.known ? ShapePath.SolidLine : ShapePath.DashLine
            PathPolyline { path: root.across(0, root.height) }
        }
    }
}
