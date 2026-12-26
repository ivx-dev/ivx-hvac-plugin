import QtQuick

// The collapsed card on Home: the driver's temperature and the passenger's, and beside each a figure with the three ways that the air
// can go: those it goes now are lit. It stands still, the owner's word: Home is always there, and nothing is drawn while nothing changes.
Item {
    id: root
    signal opened
    implicitWidth: 445
    implicitHeight: 56
    readonly property real margin: Math.min(22, width * 0.05)   // Home gives it 215 to 894
    clip: true
    Repeater {
        model: [Presenter.left, Presenter.right]
        Item {
            id: side
            required property int index
            required property Zone modelData
            anchors.fill: parent
            readonly property int air: modelData.on ? modelData.air : 0
            readonly property real icon: Math.min(40, root.width / 2 - root.margin - number.width - 7)     // as large as there is room
            Text {
                id: number
                x: side.index ? parent.width - width - root.margin : root.margin
                anchors.verticalCenter: parent.verticalCenter
                text: side.modelData.temperatureIs === Presenter.NotKnown ? "–" : side.modelData.temperature.toFixed(1) + "°"
                color: Presenter.power ? Autumn.text : Autumn.dim
                font { family: "Roboto Flex"; pixelSize: root.width < 260 ? 22 : root.width < 300 ? 26 : 30; weight: Font.Medium }
            }
            Item {
                readonly property real away: Math.min(18, (root.width / 2 - root.margin - number.width - side.icon) * 0.7)
                x: side.index ? number.x - width - away : number.x + number.width + away
                anchors.verticalCenter: parent.verticalCenter
                width: side.icon; height: side.icon
                visible: side.modelData.airIs !== Presenter.NotKnown
                opacity: side.modelData.airIs === Presenter.OnItsWay ? 0.55 : 1
                Glyph { objectName: "figure"; name: "seated"; size: side.icon; flipped: side.index === 1; color: side.modelData.on ? Autumn.second : Autumn.dim }
                Repeater {
                    model: [["toScreen", Presenter.Screen], ["toFace", Presenter.Face], ["toFloor", Presenter.Floor]]
                    Glyph {
                        required property var modelData
                        readonly property bool lit: (side.air & modelData[1]) !== 0
                        objectName: `${side.index} ${modelData[0]}`
                        name: modelData[0]; size: side.icon; flipped: side.index === 1; color: lit ? Autumn.accent : Autumn.line
                    }
                }
            }
        }
    }
    MouseArea { anchors.fill: parent; onClicked: root.opened() }
}
