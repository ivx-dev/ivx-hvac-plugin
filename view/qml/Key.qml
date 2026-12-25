import QtQuick

// A key: white when what it stands for is on.
Rectangle {
    id: root
    property bool active: false
    property bool bare: false
    property string text
    property string glyph
    property bool flipped: false
    property real glyphSize: 28
    // neighbours that are on too: the corners between them go
    property bool joinedAbove: false
    property bool joinedBelow: false
    signal pressed
    implicitWidth: 92
    implicitHeight: 54
    radius: 14
    topLeftRadius: joinedAbove ? 0 : radius
    topRightRadius: joinedAbove ? 0 : radius
    bottomLeftRadius: joinedBelow ? 0 : radius
    bottomRightRadius: joinedBelow ? 0 : radius
    color: active ? "white" : bare ? "transparent" : "#26ffffff"
    border.width: touch.pressed ? 2 : 0
    border.color: "#80ffffff"
    Behavior on color { ColorAnimation { duration: 140 } }
    Glyph {
        anchors.centerIn: parent
        visible: root.glyph !== ""
        name: root.glyph; size: root.glyphSize; flipped: root.flipped
        color: root.active ? "#0b1017" : "white"
    }
    Text {
        anchors.centerIn: parent
        text: root.text
        color: root.active ? "#0b1017" : "white"
        font.pixelSize: 17
        font.letterSpacing: 0.5
        horizontalAlignment: Text.AlignHCenter
    }
    MouseArea { id: touch; anchors.fill: parent; onClicked: root.pressed() }
}
