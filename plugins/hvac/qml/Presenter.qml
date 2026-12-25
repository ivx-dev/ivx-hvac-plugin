pragma Singleton
import QtQuick

// What the views read and call. The climate itself, its state and its rules, is the plugin's process (core/): here its last
// word is made into properties, and a finger into a request. One for all presentations of the plugin: they have one `model`.
QtObject {
    id: root
    enum Air { Face = 1, Floor = 2, Screen = 4 }
    enum Is { Reported, OnItsWay, NotKnown }
    property QtObject model: null
    readonly property bool here: model?.available ?? false
    readonly property var now: model?.state ?? ({})     // the last word, also while the process is away: then nothing of it is known

    readonly property real minTemperature: now.lowest ?? 16
    readonly property real maxTemperature: now.highest ?? 28
    readonly property real degreeStep: now.degreeStep ?? 0.5
    readonly property int maxFan: now.fanSteps ?? 7
    readonly property Zone left: Zone { seat: 1; from: root.station(root.now.driver) }
    readonly property Zone right: Zone { seat: 2; from: root.station(root.now.passenger) }
    readonly property bool power: now.power ?? false
    readonly property bool automatic: now.automatic ?? false
    readonly property bool sync: now.sync ?? false
    readonly property bool cooling: now.cooling ?? false
    readonly property bool maxCooling: now.maxCooling ?? false
    readonly property bool recirculation: now.recirculation ?? false
    readonly property bool maxDefrost: now.maxDefrost ?? false
    readonly property bool rearDefrost: now.rearDefrost ?? false
    readonly property int powerIs: is(now.powerIs)      // also a maximum mode's, whose signals are on their way
    readonly property int coolingIs: is(now.coolingIs)
    readonly property int recirculationIs: is(now.recirculationIs)
    readonly property int rearIs: is(now.rearIs)
    readonly property url picture: now.picture ?? ""       // the folder of this car's own cabin; none: it is drawn
    readonly property bool standIn: now.standIn ?? false
    readonly property var car: here ? now.car ?? ({}) : ({})
    readonly property string notice: {      // what did not come about, in words
        if (!here) return model?.link === "connecting" || !model ? qsTr("Starting…") : model.link === "stopped" || model.link === "failed" ? qsTr("Stopped") : qsTr("Not answering. This may be old.")
        const about = names(now.about ?? 0)
        switch (now.notice ?? 0) {      // HvacNotice
        case 1: return qsTr("The car does not answer")
        case 2: return qsTr("The car refused: %1").arg(about)
        case 3: return qsTr("The car did not do it: %1").arg(about)
        case 4: return qsTr("%1 is not complete: %2").arg(maxCooling ? qsTr("AC MAX") : maxDefrost ? qsTr("Front defrost") : !power ? qsTr("Off") : qsTr("SYNC")).arg(about)
        case 5: return qsTr("AUTO has ended: the car no longer says the cabin's temperature")
        case 6: return qsTr("AUTO needs the cabin's temperature, and the car does not say it")
        case 7: return qsTr("The air has to go somewhere")
        case 8: return qsTr("Recirculation would fog the windscreen while it is being cleared")
        }
        return ""
    }
    function names(about) {
        return [qsTr("temperature"), qsTr("fan"), qsTr("air direction"), qsTr("air conditioning"), qsTr("recirculation"), qsTr("front defroster"), qsTr("rear defroster")]
            .filter((_, bit) => about & (1 << bit)).join(", ")
    }
    function is(how) { return here ? how ?? Presenter.NotKnown : Presenter.NotKnown }
    function station(from) { return here ? from ?? ({}) : Object.assign({}, from, {temperatureIs: Presenter.NotKnown, fanIs: Presenter.NotKnown, airIs: Presenter.NotKnown}) }

    // --- the requests. No zone: both. The numbers are HvacKey's.
    function setTemperature(zone, degrees) { hand(1, degrees, zone) }
    function stepTemperature(zone, by) { hand(2, by, zone) }
    function setFan(zone, step) { hand(3, step, zone) }
    function stepFan(zone, by) { hand(4, by, zone) }
    function setAir(zone, directions) { hand(5, directions, zone) }
    function toggleAir(zone, direction) { hand(6, direction, zone) }
    function togglePower() { hand(7) }
    function toggleAutomatic() { hand(8) }
    function toggleSync() { hand(9) }
    function toggleCooling() { hand(10) }
    function toggleRecirculation() { hand(11) }
    function toggleMaxCooling() { hand(12) }
    function toggleMaxDefrost() { hand(13) }
    function toggleRearDefrost() { hand(14) }

    // One after the other, in their order. Of a finger that draws, only its last place waits.
    property var waiting: []
    property bool busy: false
    onModelChanged: { waiting = []; busy = false }
    function hand(key, value = 0, zone = null) {
        if (!here) return
        const one = {key: key, value: value, seat: zone?.seat ?? 0}, last = waiting[waiting.length - 1]
        if (last && last.key === key && last.seat === one.seat && [1, 3, 5].includes(key)) last.value = value
        else if (waiting.length < 8) waiting.push(one)
        next()
    }
    function next() {
        if (busy || !waiting.length) return
        busy = true
        const one = waiting.shift(), to = model
        if (!to.call("hand", one, () => { if (to === model) { busy = false; next() } })) { busy = false; waiting = [] }
    }
}
