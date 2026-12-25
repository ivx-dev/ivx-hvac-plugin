import QtQuick
import Hvac.View

// A key of the host's strip.
Rectangle {
    id: pick
    property string text
    property bool on
    signal chosen
    width: word.width + 14; height: 28; radius: 14
    color: on ? Autumn.accent : "#332923"
    Text { id: word; anchors.centerIn: parent; text: pick.text; color: pick.on ? "white" : Autumn.second; font.pixelSize: 13 }
    MouseArea { anchors.fill: parent; onClicked: pick.chosen() }
}
