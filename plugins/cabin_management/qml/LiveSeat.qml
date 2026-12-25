import QtQuick

// A SeatState as the plugin's process reports it (`report`: what is not known has no entry). Between two reports what moves glides.
SeatState {
    id: root
    property var report: ({})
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
    Behavior on depth { enabled: !root.still; SmoothedAnimation { velocity: 40 } }
    Behavior on cushionSides { enabled: !root.still; SmoothedAnimation { velocity: 40 } }
    Behavior on recline { enabled: !root.still; SmoothedAnimation { velocity: 40 } }
    Behavior on backSides { enabled: !root.still; SmoothedAnimation { velocity: 40 } }
    Behavior on lumbarHeight { enabled: !root.still; SmoothedAnimation { velocity: 40 } }
    Behavior on lumbar { enabled: !root.still; SmoothedAnimation { velocity: 40 } }
    Behavior on headrest { enabled: !root.still; SmoothedAnimation { velocity: 40 } }

    property var last: ({})
    onReportChanged: take()
    Component.onCompleted: take()
    function take() {
        const is = report ?? {}
        for (const name of ["slide", "height", "inclination", "depth", "cushionSides", "recline", "backSides", "lumbarHeight", "lumbar", "headrest"]) {
            const to = is[name] ?? NaN, was = last[name] ?? NaN
            if (Object.is(to, was)) continue
            still = isNaN(to) || isNaN(was)     // from or to what is not known nothing glides
            root[name] = to
            still = false
        }
        heatingCooling = is.heatingCooling ?? NaN
        last = is
    }
}
