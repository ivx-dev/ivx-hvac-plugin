import QtQuick
import QtQuick.Effects

// The complex view, for the expanded card: two zones, eight streams of air, every mode.
Item {
    id: root
    readonly property Presenter p: Presenter
    // The cabin of this car model, 1280 wide; none: a plain one is drawn. The vents below are where this picture has them.
    property url cabin
    Rectangle { anchors.fill: parent; color: Autumn.ground }
    Image {
        id: photo
        y: -34; width: 1280; fillMode: Image.PreserveAspectFit
        source: root.cabin
        visible: false
    }
    MultiEffect { // the photograph in her light: warm, and no blacker than her ground
        anchors.fill: photo
        visible: photo.status === Image.Ready
        source: photo
        colorization: 0.55; colorizationColor: "#e0906a"
        brightness: 0.02
    }
    Rectangle { anchors.fill: parent; visible: photo.status === Image.Ready; color: "#3a2417"; opacity: 0.16 }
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
    component Side: Column {
        id: panel
        required property Zone zone
        property bool turned: false
        width: 236
        spacing: 8
        Row {
            id: keys
            anchors.horizontalCenter: parent.horizontalCenter
            Repeater {
                model: [{glyph: "screen", bit: Presenter.Screen}, {glyph: "face", bit: Presenter.Face}, {glyph: "floor", bit: Presenter.Floor}]
                Key {
                    required property var modelData
                    width: 78; glyph: modelData.glyph; flipped: panel.turned
                    active: (panel.zone.air & modelData.bit) !== 0
                    onPressed: Presenter.toggleAir(panel.zone, modelData.bit)
                }
            }
        }
        Stepper {
            value: panel.zone.temperature <= Presenter.minTemperature ? "LOW" : panel.zone.temperature >= Presenter.maxTemperature ? "HIGH" : panel.zone.temperature.toFixed(1) + "°"
            onStep: by => Presenter.setTemperature(panel.zone, panel.zone.temperature + by * 0.5)
        }
        FanBar {
            value: panel.zone.fan; steps: Presenter.maxFan; on: Presenter.power
            onChosen: step => Presenter.setFan(panel.zone, step)
        }
    }
    Side { x: 24; y: 78; zone: root.p.left }
    Side { x: 1020; y: 78; zone: root.p.right; turned: true }
    Row {
        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 14 }
        spacing: 52
        Key { glyph: "power"; glyphSize: 32; active: root.p.power; onPressed: root.p.togglePower() }
        Key { text: "AC"; active: root.p.cooling; onPressed: root.p.toggleCooling() }
        Key { text: "AC"; small: "MAX"; active: root.p.maxCooling; onPressed: root.p.toggleMaxCooling() }
        Key { glyph: "front"; active: root.p.maxDefrost; onPressed: root.p.toggleMaxDefrost() }
        Key { glyph: "rear"; active: root.p.rearDefrost; onPressed: root.p.toggleRearDefrost() }
        Key { glyph: "recirculation"; glyphSize: 44; active: root.p.recirculation; onPressed: root.p.toggleRecirculation() }
        Key { text: "AUTO"; active: root.p.automatic; onPressed: root.p.toggleAutomatic() }
        Key { text: "SYNC"; active: root.p.sync; onPressed: root.p.toggleSync() }
    }
}
