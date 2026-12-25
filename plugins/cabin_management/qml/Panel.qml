import QtQuick

// Opened over the middle or under the tabs.
Item {
    id: panel
    required property QtObject model
    property bool closable: false
    property alias page: view.page
    signal close
    // For the shell, which gives the car's dials to a view that asks (ivx-hmi system-ui/PresentationHost.cpp, pageIn).
    readonly property Item content: panel
    readonly property bool dials: view.dials
    function dial(which: string, by: int) { view.dial(by) }
    implicitHeight: 326
    Cabin { id: now; model: panel.model }
    SeatView { id: view; anchors.fill: parent; driver: now.driver; passenger: now.passenger; driverRight: now.car.driverRight; standIn: now.standIn; cabin: now }
    Sign { visible: panel.closable; anchors { right: parent.right; top: parent.top; margins: 1 } kind: "close"; onPressed: panel.close() }
}
