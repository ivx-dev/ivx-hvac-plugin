import QtQuick
import Climate

// The host: the car's screen (1280 by 400), or its two encoders, and below it what to show. The strip is not part of the view.
Window {
    id: root
    property string view: "full"
    property url cabin
    property int startFan: 3
    property int startDirections: 1
    property real startDegrees: 22
    property bool startPressed: false
    width: 1280; height: 460
    minimumWidth: 1280; minimumHeight: 460
    visible: true
    color: "black"
    title: "Climate"
    Component.onCompleted: {
        Presenter.setTemperature(null, startDegrees)
        Presenter.setFan(null, startFan)
        Presenter.setAir(null, startDirections)
    }
    Loader {
        width: 1280; height: 400
        sourceComponent: ({simple: simple, full: full, rotary: rotary})[root.view]
    }
    Component { id: simple; SimpleView {} }
    Component { id: full; FullView { cabin: root.cabin } }
    Component {
        id: rotary
        Rectangle {
            color: Autumn.deep
            Encoder { x: 160; y: 2; TemperatureDial { Component.onCompleted: if (root.startPressed) press() } }
            Encoder { x: 724; y: 2; FanDial { Component.onCompleted: if (root.startPressed) press() } }
        }
    }
    Rectangle {
        y: 400; width: parent.width; height: 60; color: "#1d1714"
        Row {
            anchors.centerIn: parent
            spacing: 8
            Repeater {
                model: ["simple", "full", "rotary"]
                Key {
                    required property string modelData
                    width: 120; height: 50; text: modelData; active: modelData === root.view
                    onPressed: root.view = modelData
                }
            }
        }
    }
}
