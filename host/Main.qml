import QtQuick
import Climate

// The host: the plugin's place on the car's screen, as wide as this window, and below it what to show. Draw the window's
// side to see the layout change. The strip is not part of the view.
//
// The car's screen is 1280 by 400: tabs 62 high, Nina 370 wide. So a plugin's place is 455 or 910 wide beside her, 640 or
// 1280 while she is small; 400 high in the pane at the left, 326 as a card opened under the tabs, where the margins leave 439 or 894 of the width.
Window {
    id: root
    property string view: "expanded"      // collapsed, expanded or rotary
    property url cabin
    property int place: 400
    property int startFan: 3
    property int startDirections: 1
    property real startDegrees: 22
    property bool startPressed: false
    readonly property string shown: view !== "expanded" ? view : loader.item?.full ? "expanded, full" : "expanded, simple"
    width: 1280; height: 400 + strip.height
    minimumWidth: 400; maximumWidth: 1920
    minimumHeight: height; maximumHeight: height
    visible: true
    color: "black"
    title: "Climate"
    Component.onCompleted: {
        Presenter.setTemperature(null, startDegrees)
        Presenter.setFan(null, startFan)
        Presenter.setAir(null, startDirections)
    }
    Loader {
        id: loader
        width: root.width; height: root.view === "rotary" ? 400 : root.place
        sourceComponent: root.view === "expanded" ? expanded : root.view === "rotary" ? rotary : collapsed
    }
    Component { id: expanded; ExpandedView { cabin: root.cabin } }
    Component {
        id: collapsed
        Rectangle { // a place on Home: two cards to a row
            color: Autumn.deep
            Rectangle {
                anchors.centerIn: parent
                width: (parent.width - 10) / 2; height: 56; radius: 14; color: Autumn.ground; border.color: Autumn.line
                CollapsedView { anchors.fill: parent; onOpened: root.view = "expanded" }
            }
        }
    }
    Component {
        id: rotary
        Rectangle {
            color: Autumn.deep
            Encoder { x: parent.width / 2 - width - 40; y: 2; TemperatureDial { Component.onCompleted: if (root.startPressed) press() } }
            Encoder { x: parent.width / 2 + 40; y: 2; FanDial { Component.onCompleted: if (root.startPressed) press() } }
        }
    }
    component Pick: Rectangle {
        id: pick
        property string text
        property bool on
        signal chosen
        width: word.width + 14; height: 28; radius: 14
        color: on ? Autumn.accent : "#332923"
        Text { id: word; anchors.centerIn: parent; text: pick.text; color: pick.on ? "white" : Autumn.second; font.pixelSize: 13 }
        MouseArea { anchors.fill: parent; onClicked: pick.chosen() }
    }
    Rectangle {
        id: strip
        y: 400; width: parent.width; height: 92; color: "#1d1714"
        Row {
            x: 10; y: 10; spacing: 6
            Repeater {
                model: ["collapsed", "expanded", "rotary"]
                Pick { required property string modelData; text: modelData; on: root.view === modelData; onChosen: root.view = modelData }
            }
        }
        Row {
            x: 10; y: 52; spacing: 4
            Repeater {
                model: [439, 455, 640, 894, 910, 1280]
                Pick { required property int modelData; text: modelData; on: root.width === modelData; onChosen: root.width = modelData }
            }
            Item { width: 4; height: 1 }
            Repeater {
                model: [326, 400]
                Pick { required property int modelData; text: modelData + qsTr("h"); on: root.place === modelData; onChosen: root.place = modelData }
            }
        }
        Text {
            anchors { right: parent.right; rightMargin: 12 }
            y: root.width < 640 ? 32 : 36
            visible: root.width >= 700
            text: root.shown + "  " + root.width + " × " + loader.height
            color: Autumn.second; font.pixelSize: 14
        }
    }
}
