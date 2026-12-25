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
    Component { id: simple; SimpleView {} }
    Component { id: whole; FullView { cabin: root.cabin; car: root.car } }
}
