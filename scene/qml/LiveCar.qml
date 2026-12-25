import QtQuick

// A CarState fed some times a second (CabinReport): between two reports what moves glides. Nothing is known before the first.
CarState {
    id: root
    property bool still: false
    leftWindow: NaN
    rightWindow: NaN
    sunroof: NaN
    Behavior on leftWindow { enabled: !root.still; SmoothedAnimation { velocity: 45 } }
    Behavior on rightWindow { enabled: !root.still; SmoothedAnimation { velocity: 45 } }
    Behavior on sunroof { enabled: !root.still; SmoothedAnimation { velocity: 45 } }
}
