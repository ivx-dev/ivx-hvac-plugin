import QtQuick

// minus, a value, plus: in one line
Item {
    id: root
    property string value
    property real size: 36
    property int how: 0
    signal step(int by)
    implicitWidth: 236
    implicitHeight: 64
    Key { anchors.left: parent.left; width: 60; height: parent.height; lined: false; glyph: "minus"; glyphSize: 28; onPressed: root.step(-1) }
    Text { anchors.centerIn: parent; text: root.how === 2 ? "–" : root.value; color: Autumn.text; opacity: root.how === 1 ? 0.55 : 1; Behavior on opacity { NumberAnimation { duration: 180 } } font { family: "Roboto Flex"; pixelSize: root.size; weight: Font.Medium } }
    Key { anchors.right: parent.right; width: 60; height: parent.height; lined: false; glyph: "plus"; glyphSize: 28; onPressed: root.step(1) }
}
