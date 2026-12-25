import QtQuick

// A value between two arrows.
Column {
    id: root
    property string value
    property string note
    property string glyph
    signal step(int by)
    Key { width: 76; height: 56; bare: true; glyph: "up"; onPressed: root.step(1) }
    Item {
        width: 76; height: 56
        Row {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: root.note ? -7 : 0
            spacing: 7
            Glyph { visible: root.glyph !== ""; name: root.glyph; size: 22; anchors.verticalCenter: parent.verticalCenter }
            Text { text: root.value; color: "white"; font.pixelSize: 25 }
        }
        Text {
            anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom }
            text: root.note; color: "#b3ffffff"; font.pixelSize: 12
        }
    }
    Key { width: 76; height: 56; bare: true; glyph: "down"; onPressed: root.step(-1) }
}
