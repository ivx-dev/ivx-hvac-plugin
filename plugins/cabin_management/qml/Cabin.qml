import QtQuick

// The last word of the plugin's process, for the presentations, and what they ask of it. While it is away nothing is known.
QtObject {
    id: root
    required property QtObject model
    readonly property bool here: model?.available ?? false
    readonly property var now: here ? model.state : ({})
    readonly property bool standIn: now.standIn ?? false
    readonly property LiveCar car: LiveCar { report: root.now.car ?? ({}) }
    readonly property LiveSeat driver: LiveSeat { report: root.now.driver ?? ({}) }
    readonly property LiveSeat passenger: LiveSeat { report: root.now.passenger ?? ({}) }
    enum Motion { MotionNotKnown, Parked, Ready, Drives }
    readonly property int motion: now.motion ?? Cabin.MotionNotKnown     // doors, trunk, hood and locks: only while it is parked
    readonly property var body: now.body ?? ({})        // open or not, locked or not; what is not known has no entry
    enum Timer { TimerNotKnown, NoTimer, Starts, Ends }
    readonly property var charge: now.charge ?? ({})    // only shown; what is not known has no entry
    enum Part { None, LeftWindow, RightWindow, Roof, FrontLeftDoor, FrontRightDoor, RearLeftDoor, RearRightDoor, Hood, Trunk, Locks,
                Slide, RearLeftWindow, RearRightWindow }      // CabinPart
    enum Phase { Still, Moving, Refused, NotDone }
    // seat: 0 none, 1 the driver's, 2 the passenger's
    readonly property var still: ({phase: Cabin.Still, to: 0})
    function can(part, seat = 0) { return ((now.can?.[seat] ?? 0) & (1 << part)) !== 0 }
    function request(part, seat = 0) { return now.requests?.[`${seat}.${part}`] ?? still }
    function move(part, to, seat = 0) { if (here) model.call("move", {part: part, seat: seat, to: to}) }
    function stop(part, seat = 0) { if (here) model.call("move", {part: part, seat: seat, stop: true}) }
}
