import QtQuick
import QtQuick.Shapes

// The left window in the scene's coordinates; the right one is this one mirrored. What is outside is seen through it, the
// mirror too. The glass goes down as `open` (0 to 100) says; NaN: not known, then only the outline is drawn, dashed.
Item {
    id: root
    property real open: 0
    property bool folded: false
    property bool heating: false
    property bool signalling: false     // the lamp in the mirror, lit now
    readonly property bool known: !isNaN(open)
    readonly property real part: known ? Math.max(0, Math.min(1, open / 100)) : 0
    // the opening: front top, front bottom, rear bottom, rear top
    readonly property point a: Qt.point(186, 60)
    readonly property point b: Qt.point(100, 168)
    readonly property point c: Qt.point(0, 190)
    readonly property point d: Qt.point(0, 34)
    function between(p, q, t) { return Qt.point(p.x + (q.x - p.x) * t, p.y + (q.y - p.y) * t) }
    readonly property point front: between(a, b, part)
    readonly property point rear: between(d, c, part)

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        ShapePath { // outside
            strokeColor: "transparent"
            fillGradient: LinearGradient { y1: 30; y2: 190
                GradientStop { position: 0; color: "#2b211d" }
                GradientStop { position: 0.62; color: "#7a5140" }
                GradientStop { position: 0.72; color: "#3a2a22" }
                GradientStop { position: 1; color: "#1c1512" } }
            PathPolyline { path: [root.a, root.b, root.c, root.d, root.a] }
        }
    }
    Item { // the mirror, turned about its foot at the door
        id: mirror
        x: 34; y: 118; width: 62; height: 46
        transform: Scale { origin.x: 60; xScale: root.folded ? 0.34 : 1; Behavior on xScale { NumberAnimation { duration: 900; easing.type: Easing.InOutQuad } } }
        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeColor: "#5b4638"; strokeWidth: 1; fillColor: "#120d0b"
                PathSvg { path: "M12 4 C28 0 48 1 56 6 C61 12 60 28 56 34 L62 46 L46 40 C32 42 14 40 6 34 C0 26 2 10 12 4 Z" }
            }
            ShapePath {
                strokeColor: root.heating ? "#e08a4e" : "#806351"; strokeWidth: root.heating ? 1.8 : 0.8
                fillGradient: LinearGradient { y1: 6; y2: 36
                    GradientStop { position: 0; color: "#4a3c36" }
                    GradientStop { position: 0.55; color: root.heating ? "#c98a63" : "#a58a7a" }
                    GradientStop { position: 0.62; color: "#4b382e" }
                    GradientStop { position: 1; color: "#251b16" } }
                PathSvg { path: "M14 8 C28 4 46 5 52 9 C55 14 55 26 51 31 C40 36 18 35 10 31 C6 25 7 13 14 8 Z" }
            }
        }
        Rectangle { x: 6; y: 36; width: 34; height: 3; radius: 1.5; color: "#ffab3d"; opacity: root.signalling ? 1 : 0 }
    }
    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        ShapePath { // the glass
            strokeColor: "transparent"
            fillGradient: LinearGradient { x1: 0; y1: 40; x2: 150; y2: 190
                GradientStop { position: 0; color: root.known ? "#5a120d0b" : "transparent" }
                GradientStop { position: 0.38; color: root.known ? "#4a1a1310" : "transparent" }
                GradientStop { position: 0.4; color: root.known ? "#30ffe6d2" : "transparent" }
                GradientStop { position: 0.52; color: root.known ? "#1cffe6d2" : "transparent" }
                GradientStop { position: 0.54; color: root.known ? "#4a1a1310" : "transparent" }
                GradientStop { position: 1; color: root.known ? "#60120d0b" : "transparent" } }
            PathPolyline { path: [root.front, root.b, root.c, root.rear, root.front] }
        }
        ShapePath { // its upper edge, once it is down
            strokeColor: root.part > 0.01 && root.part < 0.99 ? "#ffd9a8" : "transparent"; strokeWidth: 2.4; fillColor: "transparent"
            startX: root.rear.x; startY: root.rear.y
            PathLine { x: root.front.x; y: root.front.y }
        }
        ShapePath { // the frame; lit where the window is open
            strokeColor: !root.known ? "#8c7d71" : root.part > 0.01 ? "#d97757" : "#4d3d33"
            strokeWidth: root.part > 0.01 ? 2.2 : 1.4; fillColor: "transparent"
            strokeStyle: root.known ? ShapePath.SolidLine : ShapePath.DashLine
            PathPolyline { path: [root.d, root.a, root.b, root.c] }
        }
    }
}
