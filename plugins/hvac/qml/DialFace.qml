import QtQuick
import QtQuick.Shapes

// A round screen, 350 across. What stands in it offers turn(by) and press(): the encoder calls them.
Rectangle {
    id: face
    width: 350; height: 350; radius: 175
    gradient: Gradient {
        GradientStop { position: 0; color: Autumn.raised }
        GradientStop { position: 0.55; color: Autumn.ground }
        GradientStop { position: 1; color: Autumn.deep }
    }
    // A part of the ring round the rim, open below: 0 to 1 is its whole length.
    component Arc: Shape {
        id: arc
        property real from: 0
        property real part: 0
        property color color: Autumn.amber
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
            GradientStop { position: 0; color: Autumn.glow(0) }
            GradientStop { position: 0.5; color: Autumn.accent }
            GradientStop { position: 1; color: Autumn.air(1) }
        }
    }
}
