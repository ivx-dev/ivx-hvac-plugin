import QtQuick

// The simple view, for the collapsed card: temperature, fan, the two window heaters. It sets both zones.
Item {
    id: root
    readonly property Presenter p: Presenter
    Rectangle {
        anchors.centerIn: parent
        width: 440; height: 330; radius: 24; clip: true; border { width: 1; color: Autumn.line }
        gradient: Gradient {
            GradientStop { position: 0; color: Autumn.raised }
            GradientStop { position: 1; color: Autumn.ground }
        }
        AirClock { id: airClock; fan: root.p.left.fan; blowing: root.p.power }
        AirStream { // the air behind the controls, faint
            clock: airClock; temperature: root.p.left.temperature
            from: [-60, 6, 120, -20, 260, 60, 520, 10]; to: [-60, 80, 120, 70, 260, 130, 520, 110]
        }
        Item {
            anchors { fill: parent; margins: 20 }
            Key { anchors.right: parent.right; width: 60; glyph: "power"; glyphSize: 30; active: root.p.power; onPressed: root.p.togglePower() }
            Stepper {
                anchors.horizontalCenter: parent.horizontalCenter
                size: 46; width: 270
                value: root.p.left.temperature.toFixed(1) + "°"
                onStep: by => root.p.setTemperature(null, root.p.left.temperature + by * 0.5)
            }
            Track {
                y: 82; width: parent.width; from: root.p.minTemperature; to: root.p.maxTemperature; step: 0.5
                value: root.p.left.temperature
                onMoved: value => root.p.setTemperature(null, value)
            }
            FanBar {
                y: 138; width: parent.width; value: root.p.left.fan; steps: root.p.maxFan; on: root.p.power
                onChosen: step => root.p.setFan(null, step)
            }
            Row {
                anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter }
                spacing: 70
                Key { glyph: "front"; active: root.p.maxDefrost; onPressed: root.p.toggleMaxDefrost() }
                Key { glyph: "rear"; active: root.p.rearDefrost; onPressed: root.p.toggleRearDefrost() }
            }
        }
    }
}
