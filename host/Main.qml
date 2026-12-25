import QtQuick
import Climate

// The host: the plugin's place on the car's screen, as wide as this window, and below it what to show. Draw the window's
// side to see the layout change. The strip is not part of the view.
//
// The car's screen is 1280 by 400: tabs 62 high, Nina 370 wide. So a plugin's place is 455 or 910 wide beside her, 640 or
// 1280 while she is small; 400 high in the pane at the left, 338 as a card opened under the tabs.
Window {
    id: root
    property string view: "auto"
    property url cabin
    property int place: 400
    property int startFan: 3
    property int startDirections: 1
    property real startDegrees: 22
    property bool startPressed: false
    // From two thirds on there is room for all of it. At two thirds a person may have either.
    readonly property string shown: view !== "auto" ? view : width < 840 ? "simple" : "full"
    readonly property var made: ({collapsed: [300, 1280], simple: [455, 910], full: [910, 1280], rotary: [1200, 1280]})[shown]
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
        width: root.width; height: root.shown === "rotary" ? 400 : root.place
        sourceComponent: ({collapsed: collapsed, simple: simple, full: full, rotary: rotary})[root.shown]
    }
    Component { id: simple; SimpleView {} }
    Component { id: full; FullView { cabin: root.cabin } }
    Component {
        id: collapsed
        Rectangle { // a place on Home: two cards to a row
            color: Autumn.deep
            Rectangle {
                anchors.centerIn: parent
                width: Math.max(300, (parent.width - 10) / 2); height: 56; radius: 14; color: Autumn.ground; border.color: Autumn.line
                CollapsedView { anchors.fill: parent; onOpened: root.view = "auto" }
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
        width: word.width + 18; height: 28; radius: 14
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
                model: ["auto", "collapsed", "simple", "full", "rotary"]
                Pick { required property string modelData; text: modelData; on: root.view === modelData; onChosen: root.view = modelData }
            }
        }
        Row {
            x: 10; y: 52; spacing: 6
            Repeater {
                model: [455, 640, 910, 1280]
                Pick { required property int modelData; text: modelData; on: root.width === modelData; onChosen: root.width = modelData }
            }
            Item { width: 8; height: 1 }
            Repeater {
                model: [338, 400]
                Pick { required property int modelData; text: modelData + qsTr(" high"); on: root.place === modelData; onChosen: root.place = modelData }
            }
        }
        Text {
            readonly property bool fits: root.width >= root.made[0] && root.width <= root.made[1]
            anchors { right: parent.right; rightMargin: 12 }
            y: root.width < 640 ? 32 : 36
            visible: root.width >= 560
            text: root.shown + "  " + root.width + " × " + loader.height + (fits ? "" : qsTr("  (not made for this width)"))
            color: fits ? Autumn.second : Autumn.accent; font.pixelSize: 14
        }
    }
}
