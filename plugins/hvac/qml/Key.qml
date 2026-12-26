import QtQuick

// A key without a box: grey, and white when what it stands for is on; a line under it says the same.
Item {
    id: root
    property bool active: false
    property bool lined: true     // a key that is no switch (minus, plus) has no line and is always white
    property string glyph
    property bool flipped: false
    property real glyphSize: 38
    property string text
    property string small         // a second, smaller line of the text
    property int how: 0        // Presenter.Is: on its way it is paler, and not known paler still
    signal pressed
    readonly property color ink: active || !lined ? Autumn.lit : Autumn.dim
    implicitWidth: 84
    implicitHeight: 64
    Item {
        anchors { fill: parent; bottomMargin: root.lined ? 8 : 0 }
        opacity: [1, 0.55, 0.3][root.how]
        Behavior on opacity { NumberAnimation { duration: 180 } }
        scale: touch.pressed ? 0.9 : 1
        Behavior on scale { NumberAnimation { duration: 80 } }
        Glyph {
            anchors.centerIn: parent
            visible: root.glyph !== ""
            name: root.glyph; size: root.glyphSize; flipped: root.flipped; color: root.ink
        }
        Column {
            anchors.centerIn: parent
            spacing: -3
            visible: root.text !== ""
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.text; color: root.ink; font { family: "Roboto Flex"; pixelSize: 21; weight: Font.DemiBold }
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: root.small !== ""
                text: root.small; color: root.ink; font { family: "Roboto Flex"; pixelSize: 13; weight: Font.DemiBold }
            }
        }
    }
    Rectangle {
        visible: root.lined
        anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter }
        width: Math.min(62, root.width - 10); height: root.active ? 3 : 2; radius: 1.5
        opacity: root.how === 1 ? 0.5 : 1
        color: root.active ? Autumn.accent : Autumn.line
    }
    MouseArea { id: touch; anchors.fill: parent; onClicked: root.pressed() }
}
