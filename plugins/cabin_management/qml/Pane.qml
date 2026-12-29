import QtQuick

// At the left, as wide as a person drew it. Its signs are at the bottom: the shell has the upper corners.
Item {
    id: pane
    required property QtObject model
    property bool closable: false
    property bool foldable: false
    property alias page: seats.page
    readonly property string view: seats.both ? "full" : "simple"        // which one is shown now: the shell writes it in its log
    signal close
    signal fold
    Cabin { id: now; model: pane.model; follows: true }
    SeatView { id: seats; anchors.fill: parent; turns: false; driver: now.driver; passenger: now.passenger; driverRight: now.car.driverRight; standIn: now.standIn; cabin: now; menu: pane.model.view !== undefined; told: pane.model.view ?? ""; footed: pane.closable || pane.foldable }
    Sign { visible: pane.foldable; anchors { left: parent.left; bottom: parent.bottom; margins: 1 } kind: "fold"; onPressed: pane.fold() }
    Sign { visible: pane.closable; anchors { right: parent.right; bottom: parent.bottom; margins: 1 } kind: "close"; onPressed: pane.close() }
}
