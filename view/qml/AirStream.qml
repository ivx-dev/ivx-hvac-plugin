import QtQuick

// One stream of air: a ribbon between the curves `from` and `to` (four points each, in this item's coordinates, vent first).
ShaderEffect {
    id: root
    required property AirClock clock
    required property list<real> from
    required property list<real> to
    property real mirror: 0       // not 0: mirrored in this width
    property bool on: true
    property real temperature: 22
    property real middle: (Presenter.minTemperature + Presenter.maxTemperature) / 2

    readonly property real phase: clock.phase
    readonly property real strength: clock.strength
    property real seed: 0
    readonly property vector4d a01: points(from, 0)
    readonly property vector4d a23: points(from, 4)
    readonly property vector4d b01: points(to, 0)
    readonly property vector4d b23: points(to, 4)
    // cold is blue, warm is red, and the middle of the range nearly white
    readonly property real warmth: Math.max(-1, Math.min(1, (temperature - middle) / (Presenter.maxTemperature - middle)))
    readonly property color tint: warmth < 0 ? mix("#7fc4d6", "#1583ff", -warmth) : mix("#7fc4d6", "#ff3a55", warmth)
    readonly property color glow: warmth < 0 ? mix("#f2fbff", "#b5e2ff", -warmth) : mix("#f2fbff", "#ffd2c4", warmth)

    function points(p, i) {
        const x = value => mirror ? mirror - value : value
        return Qt.vector4d(x(p[i]), p[i + 1], x(p[i + 2]), p[i + 3])
    }
    function mix(a, b, t) {
        const p = Qt.color(a), q = Qt.color(b)
        return Qt.rgba(p.r + (q.r - p.r) * t, p.g + (q.g - p.g) * t, p.b + (q.b - p.b) * t, 1)
    }

    anchors.fill: parent
    mesh: GridMesh { resolution: Qt.size(6, 28) }
    vertexShader: "qrc:/qt/qml/Climate/shaders/air.vert.qsb"
    fragmentShader: "qrc:/qt/qml/Climate/shaders/air.frag.qsb"
    opacity: on && clock.blowing ? 1 : 0
    visible: opacity > 0
    Behavior on opacity { NumberAnimation { duration: 450; easing.type: Easing.InOutQuad } }
}
