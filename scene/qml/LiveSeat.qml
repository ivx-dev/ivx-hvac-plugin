import QtQuick

// A SeatState fed some times a second (CabinReport): between two reports what moves glides. Nothing is known before the first.
SeatState {
    id: root
    property bool still: false
    slide: NaN
    height: NaN
    inclination: NaN
    cushion: NaN
    depth: NaN
    cushionSides: NaN
    recline: NaN
    backSides: NaN
    lumbarHeight: NaN
    lumbar: NaN
    headrest: NaN
    Behavior on slide { enabled: !root.still; SmoothedAnimation { velocity: 40 } }
    Behavior on height { enabled: !root.still; SmoothedAnimation { velocity: 40 } }
    Behavior on inclination { enabled: !root.still; SmoothedAnimation { velocity: 40 } }
    Behavior on cushion { enabled: !root.still; SmoothedAnimation { velocity: 40 } }
    Behavior on depth { enabled: !root.still; SmoothedAnimation { velocity: 40 } }
    Behavior on cushionSides { enabled: !root.still; SmoothedAnimation { velocity: 40 } }
    Behavior on recline { enabled: !root.still; SmoothedAnimation { velocity: 40 } }
    Behavior on backSides { enabled: !root.still; SmoothedAnimation { velocity: 40 } }
    Behavior on lumbarHeight { enabled: !root.still; SmoothedAnimation { velocity: 40 } }
    Behavior on lumbar { enabled: !root.still; SmoothedAnimation { velocity: 40 } }
    Behavior on headrest { enabled: !root.still; SmoothedAnimation { velocity: 40 } }
}
