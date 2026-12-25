import QtQuick

// What the vehicle reports of the cabin. It is only shown. NaN, or undefined for a switch: the vehicle does not say.
QtObject {
    property bool driverRight: false
    property real leftWindow: 0         // 0 closed, 100 open
    property real rightWindow: 0
    property bool hasSunroof: true
    property real sunroof: 0            // -100 tilted, 0 closed, 100 open
    property bool wiping: false
    property real wipe: 1.6             // seconds there and back
    property bool leftMirrorFolded: false
    property bool rightMirrorFolded: false
    property bool mirrorHeating: false
    property bool ambientOn: false
    property color ambient: "#d97757"
    property real ambientLevel: 0.7     // 0 to 1
    property bool lowBeam: false
    property bool highBeam: false
    property bool leftIndicator: false
    property bool rightIndicator: false
}
