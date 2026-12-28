import QtQuick

// Opened over the middle or under the tabs.
Item {
    id: panel
    required property QtObject model
    property bool closable: false
    property alias page: seats.page
    signal close
    readonly property string view: seats.both ? "full" : "simple"        // which one is shown now: the shell writes it in its log
    // For the shell, which gives the car's dials to a view that asks (ivx-hmi system-ui/PresentationHost.cpp, pageIn).
    readonly property Item content: panel
    readonly property bool dials: seats.dials
    function dial(which: string, by: int) { seats.dial(by) }
    implicitHeight: 326
    Cabin { id: now; model: panel.model; follows: true }
    SeatView { id: seats; anchors.fill: parent; driver: now.driver; passenger: now.passenger; driverRight: now.car.driverRight; standIn: now.standIn; cabin: now; menu: panel.model.view !== undefined; told: panel.model.view ?? "" }
    Sign { visible: panel.closable; anchors { right: parent.right; top: parent.top; margins: 1 } kind: "close"; onPressed: panel.close() }
}
