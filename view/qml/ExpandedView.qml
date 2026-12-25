import QtQuick
import CabinScene

// The climate expanded. As every plugin it has two presentations, collapsed and expanded; what stands in this one is
// decided by its width alone: below two thirds of the screen the simple view, from there on the full one.
Item {
    id: root
    property url cabin
    property CarState car: CarState {}
    readonly property real fullFrom: 860    // the shell's steps are 439, 455, 640 | 894, 910, 1280
    readonly property bool full: width >= fullFrom
    Loader {
        anchors.fill: parent
        active: root.width > 0
        sourceComponent: root.full ? whole : simple
    }
    Rectangle { // what did not come about, and why
        id: notice
        readonly property string words: Presenter.notice
        property string shown
        onWordsChanged: if (words) shown = words
        Component.onCompleted: shown = words
        anchors.horizontalCenter: parent.horizontalCenter
        y: 10; width: Math.min(root.width - 2 * (root.full ? 110 : 16), line.implicitWidth + 32); height: line.height + 14; radius: Math.min(height / 2, 18)
        color: "#f0241a15"; border.color: Autumn.accent
        opacity: words ? 1 : 0; visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: 200 } }
        Text {
            id: line
            anchors.centerIn: parent; width: Math.min(implicitWidth, root.width - (root.full ? 252 : 64))
            horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap
            text: notice.shown; color: Autumn.text; font { family: "Montserrat"; pixelSize: 15 }
        }
    }
    Component { id: simple; SimpleView {} }
    Component { id: whole; FullView { cabin: root.cabin; car: root.car } }
}
