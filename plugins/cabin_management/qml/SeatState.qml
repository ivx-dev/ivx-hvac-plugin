import QtQuick

// What the vehicle reports of one seat, each 0 to 100 of its travel. NaN: this seat does not have it, or does not say.
QtObject {
    property real slide: 50             // back to front
    property real height: 40
    property real inclination: 30       // the whole seat, its front edge up
    property real cushion: 30           // the cushion alone, its front edge up
    property real depth: 30             // the thigh support drawn out
    property real cushionSides: 40      // wide to narrow
    property real recline: 35           // upright to lying
    property real backSides: 40         // wide to narrow
    property real lumbarHeight: 50
    property real lumbar: 30            // how far it stands out
    property real headrest: NaN
    property real heatingCooling: 0     // -100 the coolest, 100 the warmest
    property real heating: Math.max(0, heatingCooling) || 0
    property real ventilation: Math.max(0, -heatingCooling) || 0
    property int memory: 0              // the place that is recalled or saved now; 0: none
    property bool saving: false
    property bool easyEntry: false      // it makes room for getting in or out
}
