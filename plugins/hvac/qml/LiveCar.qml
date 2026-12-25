import QtQuick

// A CarState as the plugin's process reports it (`report`: what is not known has no entry). Between two reports what moves glides.
CarState {
    id: root
    property var report: ({})
    property bool still: false
    leftWindow: NaN
    rightWindow: NaN
    sunroof: NaN
    Behavior on leftWindow { enabled: !root.still; SmoothedAnimation { velocity: 45 } }
    Behavior on rightWindow { enabled: !root.still; SmoothedAnimation { velocity: 45 } }
    Behavior on sunroof { enabled: !root.still; SmoothedAnimation { velocity: 45 } }

    property var last: ({})
    onReportChanged: take()
    Component.onCompleted: take()
    function take() {
        const is = report ?? {}
        driverRight = is.driverRight ?? false
        for (const name of ["leftWindow", "rightWindow", "sunroof"]) {
            const to = is[name] ?? NaN, was = last[name] ?? NaN
            if (Object.is(to, was)) continue
            still = isNaN(to) || isNaN(was)     // from or to what is not known nothing glides
            root[name] = to
            still = false
        }
        const switches = ["wiping", "leftMirrorFolded", "rightMirrorFolded", "mirrorHeating", "ambientOn", "lowBeam", "highBeam", "leftIndicator", "rightIndicator"]
        for (const name of switches) root[name] = is[name] ?? false
        for (const name of ["wipesPerMinute", "ambientLevel"]) root[name] = is[name] ?? NaN
        ambient = is.ambient ?? "transparent"
        const none = ["leftWindow", "rightWindow", "sunroof", "wipesPerMinute", "ambientLevel", "ambient"].concat(switches).filter(name => is[name] === undefined)
        if (none.join() !== unknown.join()) unknown = none
        last = is
    }
}
