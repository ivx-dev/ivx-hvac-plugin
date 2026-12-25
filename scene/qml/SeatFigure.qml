import QtQuick
import QtQuick.Shapes

// A seat from the side, 500 by 360, looking to the left. Its parts stand where `seat` says.
Item {
    id: root
    width: 500; height: 360
    required property SeatState seat
    property string moving          // the part that moves now: its name in SeatState
    readonly property color warm: Qt.rgba(0.85, 0.40, 0.20, of(seat.heating, 0) / 100 * 0.8)
    readonly property color cool: Qt.rgba(0.55, 0.74, 0.84, of(seat.ventilation, 0) / 100 * 0.9)
    readonly property real bulge: of(seat.lumbar, 0) / 100 * 17
    readonly property real at: (50 - of(seat.lumbarHeight, 50)) * 0.44     // lower or higher on the back
    function of(value, otherwise) { return isNaN(value) ? otherwise : value }
    function line(part) { return moving === part ? "#ffd9a8" : "#7a5f4e" }
    function thick(part) { return moving === part ? 2.6 : 1.2 }
    component Body: LinearGradient {
        GradientStop { position: 0; color: "#6b4c3b" }
        GradientStop { position: 0.5; color: "#35261f" }
        GradientStop { position: 1; color: "#17110e" }
    }

    Rectangle { x: 60; y: 338; width: 310; height: 5; radius: 2.5; color: root.moving === "slide" ? "#ffd9a8" : "#3d3029" }
    Repeater { model: 11; Rectangle { required property int index; x: 72 + index * 28; y: 347; width: 1.5; height: 5; color: "#5b4638" } }
    Item { // slides on its rail
        x: 52 - root.of(root.seat.slide, 50) * 0.7
        Shape {
            preferredRendererType: Shape.CurveRenderer
            ShapePath { // the scissors that lift it
                strokeColor: root.line("height"); strokeWidth: 7; fillColor: "transparent"; capStyle: ShapePath.RoundCap
                PathMove { x: 150; y: 330 } PathLine { x: 250; y: 300 - lift.up }
                PathMove { x: 250; y: 330 } PathLine { x: 150; y: 300 - lift.up }
            }
            ShapePath { strokeColor: "#7a5f4e"; strokeWidth: 1; fillColor: "#241a16"; PathSvg { path: "M132 328 H282 L288 337 H126 Z" } }
        }
        Item {
            id: lift
            readonly property real up: root.of(root.seat.height, 40) * 0.42
            y: -up
            transform: Rotation { origin.x: 268; origin.y: 292; angle: root.of(root.seat.inclination, 0) * 0.09 }
            // the backrest, about the hip
            Item {
                x: 268; y: 278
                rotation: 6 + root.of(root.seat.recline, 35) * 0.42
                transformOrigin: Item.TopLeft
                Shape { // the headrest on its two rods
                    y: -root.of(root.seat.headrest, 30) * 0.26
                    preferredRendererType: Shape.CurveRenderer
                    ShapePath { strokeColor: "#a08672"; strokeWidth: 3; fillColor: "transparent"; PathSvg { path: "M-4 -196 L-6 -168 M10 -196 L10 -168" } }
                    ShapePath {
                        strokeColor: root.line("headrest"); strokeWidth: root.thick("headrest")
                        fillGradient: Body { x1: -30; x2: 26; y1: -250; y2: -200 }
                        PathSvg { path: "M-24 -204 C-30 -224 -26 -246 -12 -252 C4 -257 20 -250 23 -236 C26 -220 22 -204 14 -198 C2 -192 -18 -194 -24 -204 Z" }
                    }
                }
                Shape {
                    preferredRendererType: Shape.CurveRenderer
                    ShapePath {
                        strokeColor: root.line("recline"); strokeWidth: root.thick("recline")
                        fillGradient: Body { x1: -40; x2: 34; y1: -120; y2: -60 }
                        startX: -30; startY: 4
                        PathCubic { control1X: -32; control1Y: -18; control2X: -26 - root.bulge; control2Y: -34 + root.at; x: -26 - root.bulge; y: -58 + root.at }
                        PathCubic { control1X: -26 - root.bulge; control1Y: -84 + root.at; control2X: -20; control2Y: -104 + root.at * 0.4; x: -26; y: -128 }
                        PathCubic { control1X: -32; control1Y: -152; control2X: -28; control2Y: -178; x: -10; y: -182 }
                        PathCubic { control1X: 8; control1Y: -186; control2X: 24; control2Y: -180; x: 27; y: -160 }
                        PathCubic { control1X: 34; control1Y: -110; control2X: 32; control2Y: -50; x: 26; y: 2 }
                        PathCubic { control1X: 20; control1Y: 26; control2X: -24; control2Y: 26; x: -30; y: 4 }
                    }
                    ShapePath { // its warmth, along the back
                        strokeColor: root.warm; strokeWidth: 9; fillColor: "transparent"; capStyle: ShapePath.RoundCap
                        startX: -20; startY: -18
                        PathCubic { control1X: -20 - root.bulge; control1Y: -40 + root.at; control2X: -18 - root.bulge; control2Y: -80 + root.at; x: -17; y: -110 }
                        PathCubic { control1X: -18; control1Y: -124; control2X: -20; control2Y: -140; x: -19; y: -158 }
                    }
                    ShapePath { // its air
                        strokeColor: root.cool; strokeWidth: 4; fillColor: "transparent"; strokeStyle: ShapePath.DashLine; dashPattern: [0.2, 2.2]; capStyle: ShapePath.RoundCap
                        PathSvg { path: "M4 -14 C6 -50 6 -110 2 -160" }
                    }
                    ShapePath { // the lumbar support
                        strokeColor: root.moving.startsWith("lumbar") ? "#ffd9a8" : "#93705a"; strokeWidth: root.moving.startsWith("lumbar") ? 5 : 1.6; fillColor: "transparent"; capStyle: ShapePath.RoundCap
                        startX: -8; startY: -30 + root.at
                        PathCubic { control1X: -12 - root.bulge; control1Y: -44 + root.at; control2X: -12 - root.bulge; control2Y: -72 + root.at; x: -8; y: -86 + root.at }
                    }
                }
            }
            Item { // the cushion, about its rear
                x: 262; y: 284
                rotation: root.of(root.seat.cushion, 0) * 0.11
                transformOrigin: Item.TopLeft
                Shape { // the thigh support, drawn out of the cushion
                    x: -4 - root.of(root.seat.depth, 0) * 0.26
                    preferredRendererType: Shape.CurveRenderer
                    ShapePath {
                        strokeColor: root.line("depth"); strokeWidth: root.thick("depth")
                        fillGradient: Body { x1: -170; x2: -140; y1: -30; y2: 22 }
                        PathSvg { path: "M-110 -26 C-128 -33 -156 -34 -166 -22 C-178 -8 -172 12 -150 16 L-110 18 Z" }
                    }
                }
                Shape {
                    preferredRendererType: Shape.CurveRenderer
                    ShapePath {
                        strokeColor: root.line(root.moving === "inclination" ? "inclination" : "cushion"); strokeWidth: root.thick(root.moving === "inclination" ? "inclination" : "cushion")
                        fillGradient: Body { x1: -120; x2: -90; y1: -34; y2: 26 }
                        PathSvg { path: "M12 -18 C22 -6 20 14 4 18 C-40 24 -110 22 -150 18 C-172 14 -178 -8 -166 -22 C-156 -34 -130 -34 -104 -28 C-70 -21 -20 -26 12 -18 Z" }
                    }
                    ShapePath { strokeColor: root.warm; strokeWidth: 9; fillColor: "transparent"; capStyle: ShapePath.RoundCap; PathSvg { path: "M-152 -20 C-134 -26 -112 -20 -92 -17 C-64 -13 -40 -15 -18 -14" } }
                    ShapePath { strokeColor: root.cool; strokeWidth: 4; fillColor: "transparent"; strokeStyle: ShapePath.DashLine; dashPattern: [0.2, 2.2]; capStyle: ShapePath.RoundCap; PathSvg { path: "M-150 -8 C-110 -4 -60 0 -8 -2" } }
                    ShapePath { strokeColor: "#93705a"; strokeWidth: 1; fillColor: "transparent"; PathSvg { path: "M-160 -2 C-120 6 -50 4 6 2" } }
                }
            }
            Rectangle { x: 256; y: 270; width: 24; height: 24; radius: 12; color: "#241a16"; border.color: "#93705a" }
        }
    }
}
