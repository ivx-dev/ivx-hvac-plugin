import QtQuick

// On Home: what stands open, and that it charges. A tap opens the panel.
Item {
    id: card
    required property QtObject model
    property bool expandable: false
    signal expand
    // Home is the System UI's, so the card draws in its colours, day or night (ivx-docs IVX-HMI-DAY, IVX-HMI-VIEW §5: the
    // scheme IVI Core gives every plugin's model). The panel keeps the plugin's own look.
    readonly property var scheme: card.model && card.model.scheme && card.model.scheme.bg !== undefined ? card.model.scheme : null
    readonly property alias frame: frame
    implicitWidth: view.implicitWidth
    implicitHeight: view.implicitHeight
    Rectangle {     // the shell draws none for a look of its own: as IVI Core's own small card (catalog Frame.qml)
        id: frame
        anchors.fill: parent; radius: 14
        color: card.scheme ? card.scheme.bg : "#14100e"
        border.color: card.scheme ? card.scheme.line : Qt.rgba(233 / 255, 221 / 255, 211 / 255, 0.18)
    }
    Cabin { id: cabin; model: card.model }
    CollapsedView { id: view; anchors.fill: parent; car: cabin.car; driver: cabin.driver; passenger: cabin.passenger; body: cabin.body; charge: cabin.charge; scheme: card.scheme; onOpened: if (card.expandable) card.expand() }
}
