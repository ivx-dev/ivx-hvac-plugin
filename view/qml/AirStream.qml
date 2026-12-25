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

    readonly property real phase: clock.phase
    readonly property real strength: clock.strength
    property real seed: 0
    readonly property vector4d a01: points(from, 0)
    readonly property vector4d a23: points(from, 4)
    readonly property vector4d b01: points(to, 0)
    readonly property vector4d b23: points(to, 4)
    readonly property real warmth: Math.max(0, Math.min(1, (temperature - Presenter.minTemperature) / (Presenter.maxTemperature - Presenter.minTemperature)))
    readonly property color tint: Autumn.air(warmth)
    readonly property color glow: Autumn.glow(warmth)

    function points(p, i) {
        const x = value => mirror ? mirror - value : value
        return Qt.vector4d(x(p[i]), p[i + 1], x(p[i + 2]), p[i + 3])
    }

    anchors.fill: parent
    mesh: GridMesh { resolution: Qt.size(6, 28) }
    vertexShader: "qrc:/qt/qml/Climate/shaders/air.vert.qsb"
    fragmentShader: "qrc:/qt/qml/Climate/shaders/air.frag.qsb"
    opacity: on && clock.blowing ? 1 : 0
    visible: opacity > 0
    Behavior on opacity { NumberAnimation { duration: 450; easing.type: Easing.InOutQuad } }
}
