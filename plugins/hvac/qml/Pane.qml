import QtQuick

// At the left, as wide as a person drew it. Its signs are at the bottom: the shell has the upper corners.
Item {
    id: pane
    required property QtObject model
    property bool closable: false
    property bool foldable: false
    readonly property string view: expanded.full ? "full" : "simple"      // which one is shown now: the shell writes it in its log
    signal close
    signal fold
    Binding { target: Presenter; property: "model"; value: pane.model }
    LiveCar { id: car; report: Presenter.car }
    ExpandedView { id: expanded; anchors.fill: parent; car: car; cabin: Presenter.picture; footed: pane.closable || pane.foldable }
    Sign { visible: pane.foldable; anchors { left: parent.left; bottom: parent.bottom; margins: 1 } kind: "fold"; onPressed: pane.fold() }
    Sign { visible: pane.closable; anchors { right: parent.right; bottom: parent.bottom; margins: 1 } kind: "close"; onPressed: pane.close() }
}
