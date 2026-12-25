import QtQuick

// The complex view, for the expanded card: two zones, eight streams of air, every mode.
Item {
    id: root
    readonly property Presenter p: Presenter
    // The cabin of this car model, 1280 wide; none: a plain one is drawn. The vents below are where this picture has them.
    property url cabin
    Rectangle { anchors.fill: parent; color: "black" }
    Image {
        id: photo
        y: -34; width: 1280; fillMode: Image.PreserveAspectFit
        source: root.cabin
    }
    Cabin { visible: photo.status !== Image.Ready; x: 320; y: 12 }
    Repeater {
        model: [root.p.left, root.p.right]
        Item {
            id: side
            required property int index
            required property Zone modelData
            readonly property Zone zone: modelData
            anchors.fill: parent
            AirClock { id: airClock; fan: side.zone.fan; blowing: root.p.power }
            Repeater {
                model: [ // the left zone's; the right one's are mirrored
                    {bit: Presenter.Screen, from: [590, 104, 556, 76, 500, 40, 432, 0], to: [636, 102, 635, 70, 634, 36, 632, -8]},
                    {bit: Presenter.Face, from: [576, 232, 562, 258, 526, 296, 462, 336], to: [634, 232, 634, 260, 630, 298, 622, 340]},
                    {bit: Presenter.Face, from: [330, 156, 312, 158, 290, 176, 272, 214], to: [334, 178, 330, 206, 326, 244, 316, 292]},
                    {bit: Presenter.Floor, from: [404, 238, 396, 264, 374, 294, 338, 326], to: [540, 238, 540, 264, 546, 294, 556, 326]}]
                AirStream {
                    required property var modelData
                    required property int index
                    clock: airClock; temperature: side.zone.temperature; mirror: side.index ? 1280 : 0
                    seed: 0.1 + index * 0.25; on: side.zone.air & modelData.bit; from: modelData.from; to: modelData.to
                }
            }
        }
    }
    component Side: Row {
        id: panel
        required property Zone zone
        property bool turned: false
        layoutDirection: turned ? Qt.RightToLeft : Qt.LeftToRight
        spacing: 14
        Rectangle {
            width: 76; height: 168; radius: 16; color: "#26ffffff"
            Column {
                Repeater {
                    id: keys
                    model: [{glyph: "screen", bit: Presenter.Screen}, {glyph: "face", bit: Presenter.Face}, {glyph: "floor", bit: Presenter.Floor}]
                    Key {
                        id: key
                        required property var modelData
                        required property int index
                        function lit(i) { return active && keys.count === 3 && keys.itemAt(i)?.active === true }
                        joinedAbove: lit(index - 1); joinedBelow: lit(index + 1)
                        width: 76; height: 56; bare: true; glyph: modelData.glyph; glyphSize: 32; flipped: panel.turned
                        active: (panel.zone.air & modelData.bit) !== 0
                        onPressed: Presenter.toggleAir(panel.zone, modelData.bit)
                    }
                }
            }
        }
        Stepper {
            value: panel.zone.temperature <= Presenter.minTemperature ? "LOW" : panel.zone.temperature >= Presenter.maxTemperature ? "HIGH" : panel.zone.temperature.toFixed(1) + "°"
            onStep: by => Presenter.setTemperature(panel.zone, panel.zone.temperature + by * 0.5)
        }
        Stepper {
            glyph: "fan"; value: panel.zone.fan; note: Presenter.automatic ? "AUTO" : ""
            onStep: by => Presenter.setFan(panel.zone, panel.zone.fan + by)
        }
    }
    Side { x: 24; y: 96; zone: root.p.left }
    Side { anchors { right: parent.right; rightMargin: 24 } y: 96; zone: root.p.right; turned: true }
    Key { x: 1204; y: 18; width: 52; height: 52; glyph: "power"; active: root.p.power; onPressed: root.p.togglePower() }
    Row {
        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 18 }
        spacing: 22
        Key { width: 170; height: 56; text: "AUTO"; active: root.p.automatic; onPressed: root.p.toggleAutomatic() }
        Key { width: 118; height: 56; text: "SYNC"; active: root.p.sync; onPressed: root.p.toggleSync() }
        Key { width: 118; height: 56; text: "A/C"; active: root.p.cooling; onPressed: root.p.toggleCooling() }
        Key { width: 118; height: 56; glyph: "acmax"; glyphSize: 32; active: root.p.maxCooling; onPressed: root.p.toggleMaxCooling() }
        Key { width: 118; height: 56; glyph: "recirculation"; glyphSize: 42; active: root.p.recirculation; onPressed: root.p.toggleRecirculation() }
        Key { width: 118; height: 56; glyph: "front"; glyphSize: 36; active: root.p.maxDefrost; onPressed: root.p.toggleMaxDefrost() }
        Key { width: 118; height: 56; glyph: "rear"; glyphSize: 32; active: root.p.rearDefrost; onPressed: root.p.toggleRearDefrost() }
    }
}
