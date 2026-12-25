import QtQuick

// Opened over the middle or under the tabs.
Item {
    id: panel
    required property QtObject model
    property bool closable: false
    signal close
    implicitHeight: 326
    Binding { target: Presenter; property: "model"; value: panel.model }
    LiveCar { id: car; report: Presenter.car }
    ExpandedView { anchors.fill: parent; car: car; cabin: Presenter.picture; signed: panel.closable }
    Sign { visible: panel.closable; anchors { right: parent.right; top: parent.top; margins: 1 } kind: "close"; onPressed: panel.close() }
}
