import QtQuick

// The time of one fan. It adds up, so a change of speed does not make the picture jump; it stands while nothing is seen.
Item {
    id: root
    property int fan: 1
    property bool blowing: true
    property real phase: 0
    readonly property real strength: Math.max(0, (fan - 1) / (Presenter.maxFan - 1))
    FrameAnimation {
        running: root.visible && root.blowing && root.Window.visibility !== Window.Hidden
                 && root.Window.visibility !== Window.Minimized
        onTriggered: root.phase = (root.phase + frameTime * (0.45 + 1.75 * root.strength)) % 10000
    }
}
