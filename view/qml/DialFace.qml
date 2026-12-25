import QtQuick
import QtQuick.Shapes

// A round screen, 350 across. What stands in it offers turn(by) and press(): the encoder calls them.
Rectangle {
    id: face
    width: 350; height: 350; radius: 175
    gradient: Gradient {
        GradientStop { position: 0; color: "#1b2a48" }
        GradientStop { position: 0.55; color: "#0c1426" }
        GradientStop { position: 1; color: "#070b16" }
    }
    // A part of the ring round the rim, open below: 0 to 1 is its whole length.
    component Arc: Shape {
        id: arc
        property real from: 0
        property real part: 0
        property color color: "#d9f4f4"
        property bool warm: false  // coloured from cold to warm
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: "transparent"; strokeWidth: -1
            fillColor: arc.color
            fillGradient: arc.warm ? colours : null

            PathAngleArc { centerX: 175; centerY: 175; radiusX: 160; radiusY: 160; startAngle: 135 + 270 * arc.from; sweepAngle: Math.max(0.05, 270 * arc.part); moveToStart: true }
            PathAngleArc { centerX: 175; centerY: 175; radiusX: 148; radiusY: 148; startAngle: 135 + 270 * (arc.from + arc.part); sweepAngle: -Math.max(0.05, 270 * arc.part); moveToStart: false }
        }
        LinearGradient { id: colours; x1: 20; x2: 330; y1: 0; y2: 0
            GradientStop { position: 0; color: "#009dff" }
            GradientStop { position: 0.5; color: "#b9d4ee" }
            GradientStop { position: 1; color: "#ff2b5c" }
        }
    }
}
