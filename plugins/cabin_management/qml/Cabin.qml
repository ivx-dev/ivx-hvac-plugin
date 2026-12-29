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
    // What begins to move, by a finger or by Nina's word, is shown: the full page asks for its node of the menu (model.askView,
    // IVX-HMI-BAR), and the shell moves page and menu together. A door, the hood, the trunk or the locks: doors; a seat: its
    // own. A window or the roof is under every page. Only where `follows` (the panel and the pane, not the card).
    property bool follows: false
    property var phases: ({})
    onNowChanged: {
        const now = root.now.requests ?? {}, was = phases
        const heard = {}                                 // Qt's engine has no Object.fromEntries
        for (const key in now) heard[key] = now[key].phase
        phases = heard
        if (!follows || !model?.askView || model.view === undefined) return
        for (const key in now)
            if (now[key].phase === Cabin.Moving && was[key] !== Cabin.Moving) show(key)
    }
    function show(key) {
        const [seat, part] = key.split(".").map(Number)
        const node = part === Cabin.Slide ? (seat === 2 ? "seats/passenger" : "seats/driver")
                   : part >= Cabin.FrontLeftDoor && part <= Cabin.Locks ? "doors" : ""
        if (node && String(model.view).split("/")[0] !== node.split("/")[0]) model.askView(node)
    }
}
