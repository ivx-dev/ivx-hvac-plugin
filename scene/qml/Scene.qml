import QtQuick
import QtQuick.Shapes

// The cabin seen from between the front seats, 800 by 400: nobody's car. What stands on, open or folded is what `car` reports.
Item {
    id: root
    width: 800; height: 400
    clip: true
    required property CarState car
    property color ground: "#0d0a08"
    // Where the air leaves, for the left zone (four points of either edge, vent first); the right zone's are mirrored in 800.
    readonly property var screenAir: [{from: [330, 170, 300, 150, 262, 112, 236, 74], to: [394, 170, 394, 146, 392, 110, 388, 70]}]
    readonly property var faceAir: [{from: [322, 236, 306, 262, 270, 296, 214, 330], to: [388, 236, 388, 264, 384, 300, 376, 338]},
                                    {from: [96, 214, 78, 218, 56, 240, 40, 282], to: [128, 226, 122, 254, 112, 292, 100, 330]}]
    readonly property var floorAir: [{from: [164, 272, 156, 298, 134, 328, 100, 356], to: [292, 272, 294, 300, 300, 330, 310, 358]}]
    readonly property bool blink: blinker.lit

    Timer { // the lamps' rhythm; the vehicle says only that they signal
        id: blinker
        property bool lit: false
        interval: 380; repeat: true
        running: root.visible && (root.car.leftIndicator || root.car.rightIndicator)
        onTriggered: lit = !lit
        onRunningChanged: lit = running
    }

    component Glow: ShapePath { // a line of light: the same curve wide and faint, then narrow and bright
        property real power: 0
        property color light: root.car.ambient
        strokeColor: Qt.rgba(light.r, light.g, light.b, power)
        fillColor: "transparent"
        capStyle: ShapePath.RoundCap
    }

    // Outside, ahead: evening, a road
    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: "transparent"
            fillGradient: LinearGradient { y1: 56; y2: 178
                GradientStop { position: 0; color: "#241b18" }
                GradientStop { position: 0.45; color: "#4f372d" }
                GradientStop { position: 0.6; color: "#a86a4c" }
                GradientStop { position: 0.63; color: "#33241c" }
                GradientStop { position: 1; color: "#1a1310" } }
            PathSvg { path: "M222 58 C340 50 460 50 578 58 L682 172 C500 156 300 156 118 172 Z" }
        }
        ShapePath { // hills
            strokeColor: "transparent"; fillColor: "#2c1f19"
            PathSvg { path: "M160 133 C210 120 250 124 292 129 C340 134 360 130 400 131 C450 132 490 121 540 124 C590 126 610 130 640 133 L640 140 L160 140 Z" }
        }
        ShapePath { // the road
            strokeColor: "transparent"
            fillGradient: LinearGradient { y1: 132; y2: 168
                GradientStop { position: 0; color: "#3a2a22" } GradientStop { position: 1; color: "#15100d" } }
            PathSvg { path: "M394 132 L406 132 L560 170 L240 170 Z" }
        }
        ShapePath { strokeColor: "#80c9b8aa"; strokeWidth: 1.4; strokeStyle: ShapePath.DashLine; dashPattern: [5, 5]; fillColor: "transparent"; startX: 400; startY: 134; PathLine { x: 400; y: 164 } }
    }
    component Beam: Shape {
        property bool on
        property alias path: svg.path
        property real strength: 0.5
        property real far: 134
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        opacity: on ? 1 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: 250 } }
        ShapePath {
            strokeColor: "transparent"
            fillGradient: LinearGradient { y1: far; y2: 172
                GradientStop { position: 0; color: "#00fff0d8" }
                GradientStop { position: 0.4; color: Qt.rgba(1, 0.93, 0.82, strength) }
                GradientStop { position: 1; color: Qt.rgba(1, 0.93, 0.82, strength * 0.35) } }
            PathSvg { id: svg }
        }
    }
    Beam { on: root.car.lowBeam || root.car.highBeam; far: 146; path: "M318 149 C340 145 372 145 386 148 L398 172 L236 172 Z M414 148 C428 145 460 145 482 149 L564 172 L402 172 Z" }
    Beam { on: root.car.highBeam; strength: 0.62; far: 130; path: "M286 137 C320 130 372 130 397 133 L398 172 L176 172 Z M403 133 C428 130 480 130 514 137 L624 172 L402 172 Z" }

    // The wipers, at the foot of the windscreen
    Item {
        id: wipers
        property real angle: 0
        anchors.fill: parent
        SequentialAnimation on angle {
            running: root.visible && root.car.wiping
            loops: Animation.Infinite
            NumberAnimation { to: 1; duration: root.car.wipe * 500; easing.type: Easing.InOutSine }
            NumberAnimation { to: 0; duration: root.car.wipe * 500; easing.type: Easing.InOutSine }
        }
        NumberAnimation on angle { running: !root.car.wiping; to: 0; duration: 500; easing.type: Easing.OutSine }
        Wiper { x: 262; y: 164; angle: wipers.angle; moving: root.car.wiping; length: 172 }
        Wiper { x: 438; y: 163; angle: wipers.angle; moving: root.car.wiping; length: 160 }
    }

    SideWindow { width: 400; height: 400; open: root.car.leftWindow; folded: root.car.leftMirrorFolded; heating: root.car.mirrorHeating; signalling: root.car.leftIndicator && root.blink }
    SideWindow {
        x: 400; width: 400; height: 400; transform: Scale { origin.x: 200; xScale: -1 }
        open: root.car.rightWindow; folded: root.car.rightMirrorFolded; heating: root.car.mirrorHeating; signalling: root.car.rightIndicator && root.blink
    }

    // The roof, with its glass
    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: "transparent"
            fillGradient: LinearGradient { y1: 0; y2: 60
                GradientStop { position: 0; color: "#120d0b" } GradientStop { position: 1; color: "#2a1f1a" } }
            PathSvg { path: "M0 0 H800 V34 L614 60 L578 58 C460 50 340 50 222 58 L186 60 L0 34 Z" }
        }
        ShapePath { // the pillars
            strokeColor: "#3c3029"; strokeWidth: 1
            fillGradient: LinearGradient { x1: 100; x2: 222
                GradientStop { position: 0; color: "#130e0c" } GradientStop { position: 1; color: "#33261f" } }
            PathSvg { path: "M222 58 L118 172 L100 168 L186 60 Z" }
        }
        ShapePath {
            strokeColor: "#3c3029"; strokeWidth: 1
            fillGradient: LinearGradient { x1: 700; x2: 578
                GradientStop { position: 0; color: "#130e0c" } GradientStop { position: 1; color: "#33261f" } }
            PathSvg { path: "M578 58 L682 172 L700 168 L614 60 Z" }
        }
    }
    Item {
        id: roof
        visible: root.car.hasSunroof
        readonly property bool known: !isNaN(root.car.sunroof)
        readonly property real slid: known ? Math.max(0, root.car.sunroof) / 100 : 0
        readonly property real tilted: known ? Math.max(0, -root.car.sunroof) / 100 : 0
        // The opening narrows ahead. Its front edge is below, at y 40; the panel slides back, up and out of the picture.
        function edge(y) { return 262 + (y - 4) * 0.62 }
        readonly property real front: 40 - 36 * slid - 9 * tilted
        anchors.fill: parent
        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer
            ShapePath { // the sky
                strokeColor: !roof.known ? "#8c7d71" : roof.slid + roof.tilted > 0.01 ? "#d97757" : "#4d3d33"
                strokeWidth: roof.slid + roof.tilted > 0.01 ? 2.2 : 1.4
                strokeStyle: roof.known ? ShapePath.SolidLine : ShapePath.DashLine
                fillGradient: LinearGradient { y1: 4; y2: 40
                    GradientStop { position: 0; color: roof.known ? "#5a4038" : "transparent" } GradientStop { position: 1; color: roof.known ? "#94634b" : "transparent" } }
                PathPolyline { path: [Qt.point(roof.edge(4), 4), Qt.point(800 - roof.edge(4), 4), Qt.point(800 - roof.edge(40), 40), Qt.point(roof.edge(40), 40), Qt.point(roof.edge(4), 4)] }
            }
            ShapePath { // the panel
                strokeColor: roof.slid + roof.tilted > 0.01 ? "#ffd9a8" : "transparent"; strokeWidth: 1.6
                fillGradient: LinearGradient { x1: 270; y1: 0; x2: 520; y2: 60
                    GradientStop { position: 0; color: roof.known ? "#f0181210" : "transparent" }
                    GradientStop { position: 0.45; color: roof.known ? "#e6241b17" : "transparent" }
                    GradientStop { position: 0.5; color: roof.known ? "#d0503d33" : "transparent" }
                    GradientStop { position: 0.6; color: roof.known ? "#e6241b17" : "transparent" }
                    GradientStop { position: 1; color: roof.known ? "#f0181210" : "transparent" } }
                PathPolyline { path: [Qt.point(roof.edge(4), 4), Qt.point(800 - roof.edge(4), 4),
                    Qt.point(800 - roof.edge(roof.front) + 7 * roof.tilted, roof.front), Qt.point(roof.edge(roof.front) - 7 * roof.tilted, roof.front), Qt.point(roof.edge(4), 4)] }
            }
        }
    }
    Rectangle { x: 397; y: 48; width: 6; height: 18; color: "#1a1310" }
    Rectangle { // the inner mirror
        x: 354; y: 62; width: 92; height: 25; radius: 10; border { width: 1.4; color: "#5b4638" }
        gradient: Gradient {
            GradientStop { position: 0; color: "#2f2520" } GradientStop { position: 0.55; color: "#6d5346" }
            GradientStop { position: 0.62; color: "#2a1f1a" } GradientStop { position: 1; color: "#1a1310" } }
    }

    // The doors
    component Door: Shape {
        width: 400; height: 400
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: "transparent"
            fillGradient: LinearGradient { x1: 0; y1: 180; x2: 120; y2: 330
                GradientStop { position: 0; color: "#2b201b" } GradientStop { position: 0.5; color: "#1b1411" } GradientStop { position: 1; color: "#0d0a08" } }
            PathSvg { path: "M0 190 L100 168 L118 172 L104 206 C96 250 112 300 150 340 L150 400 L0 400 Z" }
        }
        ShapePath { // the arm rest and the handle
            strokeColor: "#3c3029"; strokeWidth: 1.2; fillColor: "#241a16"
            PathSvg { path: "M0 252 C40 238 72 236 96 244 C100 262 98 268 92 272 C60 270 28 280 0 296 Z" }
        }
        ShapePath { strokeColor: "#806351"; strokeWidth: 2.4; fillColor: "transparent"; capStyle: ShapePath.RoundCap; PathSvg { path: "M30 222 C44 217 58 214 72 213" } }
        ShapePath { strokeColor: "#4d3d33"; strokeWidth: 1.4; fillColor: "transparent"; PathSvg { path: "M0 192 L100 170" } }
        Glow { strokeWidth: 16; power: 0.10 * root.lit; PathSvg { path: "M0 206 C40 196 76 188 102 184" } }
        Glow { strokeWidth: 7; power: 0.25 * root.lit; PathSvg { path: "M0 206 C40 196 76 188 102 184" } }
        Glow { strokeWidth: 2; power: root.lit; PathSvg { path: "M0 206 C40 196 76 188 102 184" } }
    }
    property real lit: car.ambientOn ? 0.25 + 0.75 * car.ambientLevel : 0
    Behavior on lit { NumberAnimation { duration: 500 } }
    Door {}
    Door { x: 400; transform: Scale { origin.x: 200; xScale: -1 } }

    // The dashboard
    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        ShapePath { // its top, light from the windscreen
            strokeColor: "transparent"
            fillGradient: LinearGradient { y1: 156; y2: 204
                GradientStop { position: 0; color: "#46352b" } GradientStop { position: 0.5; color: "#2a1f1a" } GradientStop { position: 1; color: "#1c1512" } }
            PathSvg { path: "M118 172 C300 156 500 156 682 172 L696 206 C560 190 240 190 104 206 Z" }
        }
        ShapePath { // its front
            strokeColor: "transparent"
            fillGradient: LinearGradient { y1: 194; y2: 276
                GradientStop { position: 0; color: "#33261f" } GradientStop { position: 0.45; color: "#1e1613" } GradientStop { position: 1; color: "#0d0a08" } }
            PathSvg { path: "M104 206 C240 190 560 190 696 206 C702 232 700 250 692 268 C600 258 500 256 470 258 L330 258 C300 256 200 258 108 268 C100 250 98 232 104 206 Z" }
        }
        ShapePath { strokeColor: "#6b5546"; strokeWidth: 1; fillColor: "transparent"; PathSvg { path: "M104 206 C240 190 560 190 696 206" } }
        ShapePath { // the console
            strokeColor: "#33271f"; strokeWidth: 1
            fillGradient: LinearGradient { y1: 256; y2: 400
                GradientStop { position: 0; color: "#241a16" } GradientStop { position: 1; color: "#0d0a08" } }
            PathSvg { path: "M330 256 H470 L458 288 L480 400 H320 L342 288 Z" }
        }
        ShapePath { strokeColor: "#3c3029"; strokeWidth: 1; fillColor: "#100c0a"; PathSvg { path: "M356 296 H444 L456 372 H344 Z" } }
        Glow { strokeWidth: 20; power: 0.09 * root.lit; PathSvg { path: "M106 252 C200 242 300 241 330 242 H470 C500 241 600 242 694 252" } }
        Glow { strokeWidth: 8; power: 0.22 * root.lit; PathSvg { path: "M106 252 C200 242 300 241 330 242 H470 C500 241 600 242 694 252" } }
        Glow { strokeWidth: 2; power: root.lit; PathSvg { path: "M106 252 C200 242 300 241 330 242 H470 C500 241 600 242 694 252" } }
        Glow { strokeWidth: 12; power: 0.10 * root.lit; PathSvg { path: "M342 290 L322 398 M458 290 L478 398" } }
        Glow { strokeWidth: 1.6; power: 0.8 * root.lit; PathSvg { path: "M342 290 L322 398 M458 290 L478 398" } }
    }
    Rectangle { x: 330; y: 190; width: 140; height: 36; radius: 6; color: "#0a0706"; border.color: "#5b4638" }
    component Vent: Rectangle {
        height: 13; radius: 5; color: "#080605"; border.color: "#6b5546"
        Rectangle { x: 6; y: 4; width: parent.width - 12; height: 1; color: "#5b4638" }
        Rectangle { x: 6; y: 8; width: parent.width - 12; height: 1; color: "#5b4638" }
    }
    Vent { x: 328; y: 229; width: 68 }
    Vent { x: 404; y: 229; width: 68 }
    Vent { x: 108; y: 212; width: 44; rotation: -5 }
    Vent { x: 648; y: 212; width: 44; rotation: 5 }
    Rectangle { x: 376; y: 306; width: 48; height: 9; radius: 4.5; color: "#1e1613"; border.color: "#5b4638" }

    // The driver's place
    Item {
        x: root.car.driverRight ? 462 : 158; y: 156; width: 180; height: 190
        Rectangle { x: 32; y: 14; width: 116; height: 44; radius: 16; color: "#0a0706"; border.color: "#4d3d33" }
        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer
            ShapePath { strokeColor: "#120d0b"; strokeWidth: 13; fillColor: "transparent"; PathAngleArc { centerX: 90; centerY: 88; radiusX: 66; radiusY: 64; startAngle: 0; sweepAngle: 360 } }
            ShapePath { strokeColor: "#3f3028"; strokeWidth: 9; fillColor: "transparent"; PathAngleArc { centerX: 90; centerY: 88; radiusX: 66; radiusY: 64; startAngle: 0; sweepAngle: 360 } }
            ShapePath { strokeColor: "#8c6b57"; strokeWidth: 1.4; fillColor: "transparent"; capStyle: ShapePath.RoundCap; PathAngleArc { centerX: 90; centerY: 88; radiusX: 68; radiusY: 66; startAngle: 205; sweepAngle: 130 } }
            ShapePath {
                strokeColor: "#4d3d33"; strokeWidth: 1; fillColor: "#241a16"
                PathSvg { path: "M28 84 C44 78 56 72 68 70 H112 C124 72 136 78 152 84 L152 94 C138 96 126 100 116 108 L98 118 L97 150 H83 L82 118 L64 108 C54 100 42 96 28 94 Z" }
            }
        }
        Rectangle { x: 69; y: 71; width: 42; height: 38; radius: 17; color: "#2f231d"; border.color: "#5b4638" }
    }
    // At its ends the picture goes over into the ground
    component Fade: Rectangle {
        property bool turned: false
        width: 84; height: root.height
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: turned ? 1 : 0; color: root.ground }
            GradientStop { position: turned ? 0.75 : 0.25; color: Qt.rgba(root.ground.r, root.ground.g, root.ground.b, 0.85) }
            GradientStop { position: turned ? 0 : 1; color: Qt.rgba(root.ground.r, root.ground.g, root.ground.b, 0) }
        }
    }
    Fade { x: -1 }
    Fade { x: 717; turned: true }
    Rectangle {
        y: 290; width: 800; height: 111
        gradient: Gradient {
            GradientStop { position: 0; color: Qt.rgba(root.ground.r, root.ground.g, root.ground.b, 0) }
            GradientStop { position: 0.75; color: root.ground } }
    }
}
