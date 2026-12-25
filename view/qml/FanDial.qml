import QtQuick

// The right encoder's round screen. The fan; pressed, where the air goes. Turn: the next of it.
DialFace {
    id: root
    readonly property Zone zone: Presenter.left
    property bool directions: false
    readonly property list<int> order: [1, 3, 2, 6, 4, 5, 7]  // of face 1, floor 2, screen 4: one turn round
    function turn(by) {
        if (directions) Presenter.setAir(null, order[(order.indexOf(zone.air) + by + order.length) % order.length])
        else Presenter.setFan(null, zone.fan + by)
    }
    function press() { directions = !directions }
    AirClock { id: airClock; fan: root.zone.fan; blowing: Presenter.power }

    AirStream { // behind the fan, from side to side
        clock: airClock; temperature: root.zone.temperature; on: !root.directions
        from: [10, 124, 110, 70, 220, 150, 340, 112]; to: [10, 246, 110, 204, 220, 284, 340, 232]
    }
    Repeater {
        model: root.directions ? 0 : Presenter.maxFan
        DialFace.Arc {
            required property int index
            readonly property real width7: 1 / Presenter.maxFan
            from: index * width7 + 0.008; part: width7 - 0.016
            color: Presenter.power && index < root.zone.fan ? Autumn.step(index / (Presenter.maxFan - 1)) : Autumn.rail
        }
    }
    Glyph { anchors.centerIn: parent; visible: !root.directions; name: "fan"; size: 84; color: Autumn.lit; rotation: airClock.phase * 200 }
    Text {
        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 44 }
        visible: !root.directions
        text: Presenter.power ? root.zone.fan : qsTr("off"); color: Autumn.text; font.pixelSize: 30; font.weight: Font.Light
    }

    Item { // the seat in its air
        anchors.fill: parent
        opacity: root.directions ? 1 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: 250 } }
        Seat { x: 22; y: 14; scale: 0.70 }
        Row { // which of them are chosen
            anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 20 }
            spacing: 14
            Repeater {
                model: [{glyph: "screen", bit: Presenter.Screen}, {glyph: "face", bit: Presenter.Face}, {glyph: "floor", bit: Presenter.Floor}]
                Glyph {
                    required property var modelData
                    size: 28; color: Autumn.lit; name: modelData.glyph; opacity: root.zone.air & modelData.bit ? 1 : 0.28
                }
            }
        }
        Repeater {
            model: [
                {bit: Presenter.Screen, from: [52, 84, 114, 26, 200, 20, 306, 58], to: [44, 116, 112, 76, 200, 58, 300, 88]},
                {bit: Presenter.Face, from: [26, 136, 100, 100, 190, 116, 312, 112], to: [24, 178, 100, 172, 190, 180, 300, 180]},
                {bit: Presenter.Floor, from: [28, 196, 70, 190, 116, 222, 200, 252], to: [38, 234, 70, 240, 104, 262, 150, 282]}]
            AirStream {
                required property var modelData
                required property int index
                clock: airClock; temperature: root.zone.temperature; seed: 0.1 + index * 0.35
                on: root.directions && root.zone.air & modelData.bit; from: modelData.from; to: modelData.to
            }
        }
    }
}
