import QtQuick
import QtQuick.Shapes

// The left encoder's round screen: the temperature. Turn: warmer, colder. Press: the other seat, then both.
DialFace {
    id: root
    readonly property var zones: [Presenter.left, Presenter.right, null]
    property int which: 0
    readonly property Zone zone: zones[which] ?? Presenter.left
    readonly property real part: (zone.temperature - Presenter.minTemperature) / (Presenter.maxTemperature - Presenter.minTemperature)
    function turn(by) { Presenter.setTemperature(zones[which], zone.temperature + by * 0.5) }
    function press() { which = (which + 1) % 3 }

    DialFace.Arc { part: 1; color: Autumn.rail }
    DialFace.Arc { part: root.part; warm: true }
    Text {
        anchors.centerIn: parent
        text: root.part <= 0 ? "LOW" : root.part >= 1 ? "HIGH" : root.zone.temperature.toFixed(1) + "°"
        color: Autumn.text; font.pixelSize: 74; font.weight: Font.Light
    }
    Text {
        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 58 }
        text: [qsTr("driver"), qsTr("passenger"), qsTr("both")][root.which]
        color: Autumn.second; font.pixelSize: 18
    }
}
