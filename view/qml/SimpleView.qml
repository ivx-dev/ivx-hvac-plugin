import QtQuick

// The simple view, for the collapsed card: temperature, fan, the two window heaters. It sets both zones.
Item {
    id: root
    readonly property Presenter p: Presenter
    Rectangle {
        anchors.centerIn: parent
        width: 440; height: 330; radius: 24; color: "#111826"; clip: true
        AirClock { id: airClock; fan: root.p.left.fan; blowing: root.p.power }
        AirStream { // the air behind the controls, faint
            clock: airClock; temperature: root.p.left.temperature
            from: [-60, 6, 120, -20, 260, 60, 520, 10]; to: [-60, 80, 120, 70, 260, 130, 520, 110]
        }
        Column {
            anchors { fill: parent; margins: 20 }
            spacing: 14
            Row {
                width: parent.width
                Text { width: parent.width - 60; text: root.p.power ? root.p.left.temperature.toFixed(1) + "°" : qsTr("off"); color: "white"; font.pixelSize: 46; font.weight: Font.Light }
                Key { width: 60; height: 54; glyph: "power"; active: root.p.power; onPressed: root.p.togglePower() }
            }
            Track {
                width: parent.width; glyph: "thermometer"; from: root.p.minTemperature; to: root.p.maxTemperature; step: 0.5; ticks: 1
                colors: ["#009dff", "#ff2b7c"]; value: root.p.left.temperature; label: value.toFixed(1)
                onMoved: value => root.p.setTemperature(null, value)
            }
            Track {
                width: parent.width; glyph: "fan"; from: 1; to: root.p.maxFan; ticks: root.p.maxFan - 2; value: root.p.left.fan; label: value
                onMoved: value => root.p.setFan(null, value)
            }
            Row {
                spacing: 14
                Key { width: 193; glyph: "front"; glyphSize: 38; active: root.p.maxDefrost; onPressed: root.p.toggleMaxDefrost() }
                Key { width: 193; glyph: "rear"; glyphSize: 34; active: root.p.rearDefrost; onPressed: root.p.toggleRearDefrost() }
            }
        }
    }
}
