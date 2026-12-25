import QtQuick
import QtQuick.Effects
import QtQuick.Shapes

// A car's own cabin as a photograph, 1280 by 481, and in it what `car` reports: wipers, mirrors, side windows, lamps, light.
// `pack` is the folder that tools/cabin_pack.py makes. The places are those of the first photograph; it shows no roof,
// so the glass in the roof is drawn above it, in `above` more pixels.
Item {
    id: root
    width: 1280; height: 481
    required property CarState car
    property url pack
    property color ground: "#0d0a08"
    readonly property real above: car.hasSunroof ? 58 : 0
    readonly property bool ready: cabin.status === Image.Ready
    function piece(name) { return pack.toString() ? pack + "/" + name + ".png" : "" }

    Timer { // the lamps' rhythm; the vehicle says only that they signal
        id: blinker
        property bool lit: false
        interval: 380; repeat: true
        running: root.visible && (root.car.leftIndicator || root.car.rightIndicator)
        onTriggered: lit = !lit
        onRunningChanged: lit = running
    }
    component Piece: Image { smooth: true; mipmap: true; asynchronous: false }

    // --- the photograph with what moves in it, all in the photograph's own grey
    Item {
        id: picture
        anchors.fill: parent
        visible: false
        layer.enabled: true
        Piece { id: cabin; anchors.fill: parent; source: root.piece("cabin") }

        Item { // the headlamps' light, seen low in the windscreen
            id: beams
            anchors.fill: parent
            visible: opacity > 0
            opacity: root.car.lowBeam || root.car.highBeam ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: 300 } }
            layer.enabled: visible
            layer.effect: MultiEffect { autoPaddingEnabled: false; blurEnabled: true; blur: 1; blurMax: 32; }
            component Pool: Shape {
                id: pool
                property real rx: 150
                property real ry: 30
                property real power: 0.6
                width: 2 * rx; height: 2 * ry
                ShapePath {
                    strokeColor: "transparent"
                    fillGradient: RadialGradient { centerX: pool.rx; centerY: pool.rx; centerRadius: pool.rx; focalX: pool.rx; focalY: pool.rx
                        GradientStop { position: 0; color: Qt.rgba(1, 1, 1, pool.power) } GradientStop { position: 1; color: "#00ffffff" } }
                    PathAngleArc { centerX: pool.rx; centerY: pool.rx; radiusX: pool.rx; radiusY: pool.rx; startAngle: 0; sweepAngle: 360 }
                }
                transform: Scale { yScale: pool.ry / pool.rx }
            }
            Pool { x: 380; y: 104; rx: 175; ry: 24; power: 0.42 }
            Pool { x: 590; y: 104; rx: 175; ry: 24; power: 0.42 }
            Item {
                opacity: root.car.highBeam ? 1 : 0
                Behavior on opacity { NumberAnimation { duration: 300 } }
                Pool { x: 390; y: 66; rx: 210; ry: 56; power: 0.36 }
                Pool { x: 480; y: 66; rx: 210; ry: 56; power: 0.36 }
            }
        }
        Item { // the wipers, behind all that stands before the glass
            id: wipers
            property real angle: 0
            opacity: root.car.unknown.includes("wiping") ? 0.35 : 1
            anchors.fill: parent
            SequentialAnimation on angle {
                running: root.visible && root.ready && root.car.wiping
                loops: Animation.Infinite
                NumberAnimation { to: 1; duration: root.car.wipe * 500; easing.type: Easing.InOutSine }
                NumberAnimation { to: 0; duration: root.car.wipe * 500; easing.type: Easing.InOutSine }
            }
            NumberAnimation on angle { running: !root.car.wiping; to: 0; duration: 500; easing.type: Easing.OutSine }
            component PhotoWiper: Item { // the windscreen leans away: its circle is seen flat
                property real turn
                property alias size: arm.scale
                transform: Scale { yScale: 0.56 }
                Piece {
                    id: arm
                    source: root.piece("wiper")
                    width: 267; height: 22.7
                    x: -9.3; y: -13.3
                    transformOrigin: Item.TopLeft
                    transform: Rotation { origin.x: 9.3; origin.y: 13.3; angle: 1 - 112 * wipers.angle }
                }
            }
            PhotoWiper { x: 470; y: 133; size: 0.92 }
            PhotoWiper { x: 668; y: 135; size: 0.88 }
        }
        Piece { anchors.fill: parent; source: root.piece("front") }
        Piece { source: root.piece("inner"); x: 552; y: 3; width: 176; height: width * 112 / 300 }

        // The right side; the left one is this one turned round
        component Side: Item {
            id: side
            property real open
            property bool folded
            property bool heating
            property bool mirrorKnown: true
            readonly property bool known: !isNaN(open)
            readonly property real part: known ? Math.max(0, Math.min(1, open / 100)) : 0
            width: 1284; height: 481
            Shape { // air where the glass has gone down, and the glass's edge
                anchors.fill: parent
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    readonly property real y0: 22 + 132 * side.part
                    strokeColor: "transparent"
                    fillGradient: LinearGradient { x1: 1040; x2: 1118
                        GradientStop { position: 0; color: side.part > 0 ? "#2cffffff" : "transparent" } GradientStop { position: 1; color: "transparent" } }
                    PathPolyline { path: [Qt.point(1070, 22), Qt.point(1120, 22), Qt.point(1120, 22 + 135 * side.part), Qt.point(side.post(22 + 131 * side.part), 22 + 131 * side.part), Qt.point(side.post(58), Math.min(58, 22 + 131 * side.part)), Qt.point(1070, 22)] }
                }
                ShapePath {
                    strokeWidth: side.known ? 2 : 1.4; fillColor: "transparent"
                    strokeStyle: side.known ? ShapePath.SolidLine : ShapePath.DashLine
                    strokeColor: !side.known ? "#a0ffffff" : side.part > 0.01 && side.part < 0.98 ? "#90ffffff" : "transparent"
                    startX: side.known ? side.post(22 + 131 * side.part) : 1047; startY: side.known ? 22 + 131 * side.part : 58
                    PathLine { x: side.known ? 1112 : 1031; y: side.known ? 22 + 134 * side.part : 152 }
                }
            }
            function post(y) { return y < 58 ? 1047 + (58 - y) * 0.75 : 1047 - (y - 58) * 0.17 }   // where the window begins
            Piece { // the door mirror; folded it turns about its foot, and its far side comes towards us
                id: mirror
                source: root.piece("mirror")
                x: 1031; y: 156 - height; width: 86; height: width * 134 / 288
                opacity: side.mirrorKnown ? 1 : 0.35
                Piece { // seen through the photograph's grey, so stronger than it is meant
                    anchors.fill: parent; source: root.piece("heat")
                    opacity: side.heating ? 1 : 0
                    Behavior on opacity { NumberAnimation { duration: 600 } }
                }
                transform: Scale { origin.x: 4; xScale: side.folded ? 0.42 : 1; Behavior on xScale { NumberAnimation { duration: 1100; easing.type: Easing.InOutQuad } } }
            }
        }
        Side { open: root.car.rightWindow; folded: root.car.rightMirrorFolded; mirrorKnown: !root.car.unknown.includes("rightMirrorFolded"); heating: root.car.mirrorHeating }
        Side { open: root.car.leftWindow; folded: root.car.leftMirrorFolded; mirrorKnown: !root.car.unknown.includes("leftMirrorFolded"); heating: root.car.mirrorHeating; transform: Scale { origin.x: 642; xScale: -1 } }
    }
    MultiEffect { // all of it in her light: warm, and no blacker than her ground
        anchors.fill: parent
        source: picture
        colorization: 0.55; colorizationColor: "#e0906a"
        brightness: 0.02
    }
    Rectangle { anchors.fill: parent; color: "#3a2417"; opacity: 0.16 }

    Roof { x: 400; y: 8 - root.above; width: 480; height: 46; visible: root.car.hasSunroof; open: root.car.sunroof; sky: "#9c7462"; frame: "#46372f" }

    // --- light has its own colour
    Item {
        id: ambient
        property real lit: root.car.ambientOn ? 0.25 + 0.75 * (root.car.ambientLevel || 0) : 0
        Behavior on lit { NumberAnimation { duration: 600 } }
        anchors.fill: parent
        visible: lit > 0
        opacity: lit
        component Lines: Shape {
            property real thick: 2
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeColor: root.car.ambient; strokeWidth: thick; fillColor: "transparent"; capStyle: ShapePath.RoundCap
                PathSvg { path: "M548 172 L986 173 M297 174 L322 173 M994 180 C1004 204 1012 226 1034 240 M288 180 C278 204 270 226 248 240" }
            }
        }
        Item {
            anchors.fill: parent
            layer.enabled: ambient.visible
            layer.effect: MultiEffect { blurEnabled: true; blur: 1; blurMax: 48; brightness: 0.15 }
            Lines { thick: 13 }
            component Floor: Shape { // the light under the dashboard falls on the floor
                width: 260; height: 260
                transform: Scale { yScale: 0.42 }
                ShapePath {
                    strokeColor: "transparent"
                    fillGradient: RadialGradient { centerX: 130; centerY: 130; centerRadius: 130; focalX: 130; focalY: 130
                        GradientStop { position: 0; color: Qt.alpha(root.car.ambient, 0.42) }
                        GradientStop { position: 0.5; color: Qt.alpha(root.car.ambient, 0.16) }
                        GradientStop { position: 1; color: Qt.alpha(root.car.ambient, 0) } }
                    PathAngleArc { centerX: 130; centerY: 130; radiusX: 130; radiusY: 130; startAngle: 0; sweepAngle: 360 }
                }
            }
            Floor { x: 320; y: 296 }
            Floor { x: 700; y: 296 }
        }
        Lines { thick: 1.6; opacity: 0.9 }
    }
    component End: Rectangle { // to either side it goes over into the ground
        property bool turned: false
        y: -1; width: 60; height: root.height + 2
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: turned ? 0 : 1; color: Qt.alpha(root.ground, 0) }
            GradientStop { position: turned ? 0.8 : 0.2; color: root.ground }
        }
    }
    Rectangle { width: 146; height: parent.height; color: root.ground }
    Rectangle { x: 1138; width: 142; height: parent.height; color: root.ground }
    End { x: 145; width: 40 }
    End { x: 1099; width: 40; turned: true }
    component Lamp: Item { // a small light and its shine
        id: lamp
        property color light
        property bool lit
        opacity: lit ? 1 : 0
        Rectangle { id: spot; anchors.fill: parent; radius: height / 2; color: lamp.light }
        MultiEffect { anchors.fill: spot; source: spot; autoPaddingEnabled: true; blurEnabled: true; blur: 1; blurMax: 24; brightness: 0.3 }
    }
    Lamp { x: root.car.rightMirrorFolded ? 1041 : 1056; y: 122; width: root.car.rightMirrorFolded ? 8 : 18; height: 3; light: "#ffab3d"; lit: root.car.rightIndicator && blinker.lit }
    Lamp { x: 1284 - width - (root.car.leftMirrorFolded ? 1041 : 1056); y: 122; width: root.car.leftMirrorFolded ? 8 : 18; height: 3; light: "#ffab3d"; lit: root.car.leftIndicator && blinker.lit }
    component Arrow: Shape { // in the instruments, as in the car
        property bool lit
        width: 16; height: 14; opacity: lit ? 1 : 0
        preferredRendererType: Shape.CurveRenderer
        ShapePath { strokeColor: "transparent"; fillColor: "#5fd37a"; PathSvg { path: "M0 7 L8 0 V4 H16 V10 H8 V14 Z" } }
    }
    Arrow { x: 420; y: 152; lit: root.car.leftIndicator && blinker.lit }
    Arrow { x: 476; y: 152; rotation: 180; lit: root.car.rightIndicator && blinker.lit }
}
