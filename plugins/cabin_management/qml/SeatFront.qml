import QtQuick
import QtQuick.Shapes

// The same seat from the front, 130 by 190: its side bolsters, which cannot be seen from the side.
Item {
    id: root
    width: 130; height: 190
    required property SeatState seat
    property string moving
    readonly property real back: (isNaN(seat.backSides) ? 0 : seat.backSides) * 0.13
    readonly property real cushion: (isNaN(seat.cushionSides) ? 0 : seat.cushionSides) * 0.13
    component Pad: Rectangle {
        color: "#35261f"; border { width: 1; color: "#7a5f4e" }
        gradient: Gradient { GradientStop { position: 0; color: "#5a4032" } GradientStop { position: 1; color: "#201713" } }
    }
    component Side: Pad { // one bolster; it leans in as it closes
        property string part
        property real closed
        property bool across
        x: across ? 130 - width - closed : closed
        rotation: (across ? -1 : 1) * closed * 0.7
        transformOrigin: Item.Bottom
        width: 22; radius: 10
        border { width: root.moving === part ? 2.6 : 1; color: root.moving === part ? "#ffd9a8" : "#93705a" }
    }
    Pad { x: 45; y: 0; width: 40; height: 32; radius: 12 }
    Pad { x: 28; y: 36; width: 74; height: 98; radius: 12 }
    Side { part: "backSides"; closed: root.back; y: 46; height: 88 }
    Side { part: "backSides"; closed: root.back; across: true; y: 46; height: 88 }
    Pad { x: 22; y: 138; width: 86; height: 40; radius: 12 }
    Side { part: "cushionSides"; closed: root.cushion; y: 136; height: 48 }
    Side { part: "cushionSides"; closed: root.cushion; across: true; y: 136; height: 48 }
}
