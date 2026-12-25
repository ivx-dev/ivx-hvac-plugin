import QtQuick
import QtQuick.Effects
import CabinScene

// The complex view: two zones, the cabin with what the car reports of it, eight streams of air, every mode. Made for two thirds of the screen to all of it. The cabin
// stays in the middle and grows with the room; the zones stand at its two sides, as far from the middle as it is wide.
Item {
    id: root
    readonly property Presenter p: Presenter
    property CarState car: CarState {}      // what the drawn cabin shows: windows, roof, wipers, mirrors, light
    // A photograph of this car model's cabin, 1280 wide, in place of the drawn one; nothing in it moves.
    property url cabin
    readonly property bool photographed: photo.status === Image.Ready
    readonly property var streams: photographed ? [ // the left zone's; the right one's are mirrored
        {bit: Presenter.Screen, from: [590, 138, 556, 110, 500, 74, 432, 34], to: [636, 136, 635, 104, 634, 70, 632, 26]},
        {bit: Presenter.Face, from: [576, 266, 562, 292, 526, 330, 462, 370], to: [634, 266, 634, 294, 630, 332, 622, 374]},
        {bit: Presenter.Face, from: [330, 190, 312, 192, 290, 210, 272, 248], to: [334, 212, 330, 240, 326, 278, 316, 326]},
        {bit: Presenter.Floor, from: [404, 272, 396, 298, 374, 328, 338, 360], to: [540, 272, 540, 298, 546, 328, 556, 360]}]
        : [].concat(scene.screenAir.map(s => ({bit: Presenter.Screen, from: s.from, to: s.to})), scene.faceAir.map(s => ({bit: Presenter.Face, from: s.from, to: s.to})),
                    scene.floorAir.map(s => ({bit: Presenter.Floor, from: s.from, to: s.to})))
    readonly property real reach: 368       // from its middle to the end of its outer air
    readonly property real zone: Math.max(190, Math.min(236, 196 + (width - 910) * 0.108))
    readonly property real size: Math.max(0.55, Math.min(1, (width / 2 - 12 - zone) / reach, height / middle.height))
    readonly property color ground: "#0d0a08"
    // Over the middle, at the screen's whole height, the shell has a round sign in each upper corner: 100 by 60 stay free.
    readonly property real corners: height >= 390 ? 62 : 8
    clip: true
    Rectangle { anchors.fill: parent; color: root.ground }
    Item { // the whole picture in its own proportion, in the middle both ways
        id: middle
        width: root.photographed ? 1280 : 800; height: root.photographed ? 481 : 400
        x: (root.width - width * scale) / 2
        y: Math.max(0, (root.height - (root.photographed ? 0 : 60) - height * scale) / 2)
        scale: root.size; transformOrigin: Item.TopLeft
        Image {
            id: photo
            width: 1280; height: 481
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
        Rectangle { anchors.fill: photo; visible: photo.status === Image.Ready; color: "#3a2417"; opacity: 0.16 }
        Scene { id: scene; visible: !root.photographed; car: root.car; ground: root.ground }
        Item {
            anchors.fill: parent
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
                        model: root.streams
                        AirStream {
                            required property var modelData
                            required property int index
                            clock: airClock; temperature: side.zone.temperature; mirror: side.index ? middle.width : 0
                            seed: 0.1 + index * 0.25; on: side.zone.air & modelData.bit; from: modelData.from; to: modelData.to
                        }
                    }
                }
            }
        }
    }
    // where the picture ends, it goes over into the ground
    component Edge: Rectangle {
        property bool turned: false
        width: 90; height: root.height
        visible: root.photographed && middle.x > 0
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: turned ? 1 : 0; color: root.ground }
            GradientStop { position: turned ? 0 : 1; color: "#000d0a08" }
        }
    }
    Edge { x: middle.x - 1 }
    Edge { x: middle.x + middle.width * root.size - width + 1; turned: true }
    Rectangle {
        width: parent.width; visible: root.photographed; height: 24; y: middle.y - 1
        gradient: Gradient { GradientStop { position: 0; color: root.ground } GradientStop { position: 1; color: "#000d0a08" } }
    }
    Rectangle {
        width: parent.width; visible: root.photographed; height: 70; y: middle.y + middle.height * root.size - height + 1
        gradient: Gradient { GradientStop { position: 0; color: "#000d0a08" } GradientStop { position: 1; color: root.ground } }
    }
    component Side: Column {
        id: panel
        required property Zone zone
        property bool turned: false
        width: root.zone
        y: Math.max(root.corners, (root.height - 78 - height) / 2)
        spacing: 8
        Row {
            id: keys
            anchors.horizontalCenter: parent.horizontalCenter
            Repeater {
                model: [{glyph: "screen", bit: Presenter.Screen}, {glyph: "face", bit: Presenter.Face}, {glyph: "floor", bit: Presenter.Floor}]
                Key {
                    required property var modelData
                    width: root.zone / 3; glyph: modelData.glyph; flipped: panel.turned
                    active: (panel.zone.air & modelData.bit) !== 0
                    onPressed: Presenter.toggleAir(panel.zone, modelData.bit)
                }
            }
        }
        Stepper {
            width: parent.width
            value: panel.zone.temperature <= Presenter.minTemperature ? "LOW" : panel.zone.temperature >= Presenter.maxTemperature ? "HIGH" : panel.zone.temperature.toFixed(1) + "°"
            onStep: by => Presenter.setTemperature(panel.zone, panel.zone.temperature + by * 0.5)
        }
        FanBar {
            width: parent.width
            value: panel.zone.fan; steps: Presenter.maxFan; on: Presenter.power
            onChosen: step => Presenter.setFan(panel.zone, step)
        }
    }
    readonly property real away: reach * size + 2     // the same to both sides
    Side { objectName: "left"; x: root.width / 2 - root.away - width; zone: root.p.left }
    Side { objectName: "right"; x: root.width / 2 + root.away; zone: root.p.right; turned: true }
    KeyRow {
        objectName: "modes"
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; bottomMargin: 12 }
        ground: root.ground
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
