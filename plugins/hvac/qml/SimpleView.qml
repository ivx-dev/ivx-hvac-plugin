import QtQuick

// The simple view: temperature, fan, the two window heaters. It sets both zones. Made for a third of the screen, where all
// stands in one column, to two thirds, where the temperature and the rest stand beside each other.
Item {
    id: root
    readonly property Presenter p: Presenter
    readonly property bool wide: width >= 700
    readonly property real margin: Math.min(48, width * 0.05)
    readonly property real column: Math.min(440, wide ? (width - 3 * margin) / 2 : width - 2 * margin)
    property bool footed: false     // signs are over the two lower corners
    clip: true
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: Autumn.raised }
            GradientStop { position: 1; color: Autumn.ground }
        }
    }
    AirClock { id: airClock; fan: root.p.left.fan; blowing: root.p.left.on }
    AirStream { // behind the number, faint, across the whole width
        clock: airClock; temperature: root.p.left.temperature
        readonly property real w: root.width
        readonly property real mid: temperature_.y + 32
        from: [-0.1 * w, mid - 40, 0.3 * w, mid - 80, 0.65 * w, mid + 20, 1.15 * w, mid - 50]
        to: [-0.1 * w, mid + 40, 0.3 * w, mid + 20, 0.65 * w, mid + 90, 1.15 * w, mid + 60]
    }
    Column {
        id: temperature_
        x: root.wide ? root.width / 2 - root.margin / 2 - width : (root.width - width) / 2
        y: root.wide ? (root.height - height) / 2 : (root.height - height - rest.height - spacing) / 2
        width: root.column
        spacing: root.wide ? 26 : Math.max(6, (root.height - 270) / 6)
        Stepper {
            anchors.horizontalCenter: parent.horizontalCenter
            size: root.wide ? 58 : 46; width: Math.min(root.column, root.wide ? 320 : 270)
            value: root.p.left.temperature.toFixed(1) + "°"
            how: root.p.left.temperatureIs
            onStep: by => root.p.stepTemperature(null, by)
        }
        Track {
            width: parent.width; from: root.p.minTemperature; to: root.p.maxTemperature; step: 0.5
            value: root.p.left.temperature
            onMoved: value => root.p.setTemperature(null, value)
        }
    }
    Column {
        id: rest
        x: root.wide ? root.width / 2 + root.margin / 2 : (root.width - width) / 2
        y: root.wide ? (root.height - height) / 2 : temperature_.y + temperature_.height + temperature_.spacing
        width: root.column
        spacing: temperature_.spacing
        FanBar {
            width: parent.width; value: root.p.left.fan; steps: root.p.maxFan; on: root.p.left.on; how: root.p.left.fanIs
            onChosen: step => root.p.setFan(null, step)
            onStep: by => root.p.stepFan(null, by)
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: (root.column - 3 * 84) / 3
            Key { glyph: "power"; glyphSize: 32; active: root.p.power; how: root.p.powerIs; onPressed: root.p.togglePower() }
            Key { glyph: "front"; active: root.p.maxDefrost; how: root.p.powerIs; onPressed: root.p.toggleMaxDefrost() }
            Key { glyph: "rear"; active: root.p.rearDefrost; how: root.p.rearIs; onPressed: root.p.toggleRearDefrost() }
        }
    }
}
