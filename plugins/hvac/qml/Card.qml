import QtQuick

// On Home: the two temperatures and the air between them. A tap opens the panel.
Item {
    id: card
    required property QtObject model
    property bool expandable: false
    signal expand
    implicitWidth: view.implicitWidth
    implicitHeight: view.implicitHeight
    Rectangle { anchors.fill: parent; radius: 14; color: Autumn.ground; border.color: Autumn.line }     // the shell draws none for a look of its own
    Binding { target: Presenter; property: "model"; value: card.model }
    CollapsedView { id: view; anchors.fill: parent; onOpened: if (card.expandable) card.expand() }
}
