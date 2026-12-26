import QtQuick

// On Home: what stands open, and that it charges. A tap opens the panel.
Item {
    id: card
    required property QtObject model
    property bool expandable: false
    signal expand
    implicitWidth: view.implicitWidth
    implicitHeight: view.implicitHeight
    Rectangle { anchors.fill: parent; radius: 14; color: "#14100e"; border.color: Qt.rgba(233 / 255, 221 / 255, 211 / 255, 0.18) }     // the shell draws none for a look of its own
    Cabin { id: cabin; model: card.model }
    CollapsedView { id: view; anchors.fill: parent; car: cabin.car; driver: cabin.driver; passenger: cabin.passenger; body: cabin.body; charge: cabin.charge; onOpened: if (card.expandable) card.expand() }
}
