import QtQuick

// The collapsed card on Home: the driver's temperature and the passenger's, and the air of each between them.
Item {
    id: root
    signal opened
    implicitWidth: 445
    implicitHeight: 56
    clip: true
    Repeater {
        model: [Presenter.left, Presenter.right]
        Item {
            id: side
            required property int index
            required property Zone modelData
            anchors.fill: parent
            readonly property real middle: root.width / 2
            AirClock { id: airClock; fan: side.modelData.fan; blowing: Presenter.power }
            AirStream { // from the middle to its number
                readonly property real far: Math.max(60, side.middle - 90)
                clock: airClock; temperature: side.modelData.temperature; mirror: side.index ? root.width : 0; seed: side.index * 0.4
                from: [side.middle - 4, 8, side.middle - far * 0.35, -6, side.middle - far * 0.7, 22, side.middle - far, 8]
                to: [side.middle - 4, root.height - 8, side.middle - far * 0.35, root.height - 16, side.middle - far * 0.7, root.height + 6, side.middle - far, root.height - 10]
            }
            Text {
                x: side.index ? parent.width - width - 22 : 22
                anchors.verticalCenter: parent.verticalCenter
                text: side.modelData.temperature.toFixed(1) + "°"
                color: Presenter.power ? Autumn.text : Autumn.dim
                font { family: "Montserrat"; pixelSize: 30; weight: Font.Medium }
            }
        }
    }
    MouseArea { anchors.fill: parent; onClicked: root.opened() }
}
