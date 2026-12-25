import QtQuick

// On Home: what stands open. A tap opens the panel.
Item {
    id: card
    required property QtObject model
    property bool expandable: false
    signal expand
    implicitWidth: view.implicitWidth
    implicitHeight: view.implicitHeight
    Rectangle { anchors.fill: parent; radius: 14; color: "#14100e"; border.color: "#3d3632" }     // the shell draws none for a look of its own
    Cabin { id: cabin; model: card.model }
    CollapsedView { id: view; anchors.fill: parent; car: cabin.car; driver: cabin.driver; passenger: cabin.passenger; body: cabin.body; onOpened: if (card.expandable) card.expand() }
}
