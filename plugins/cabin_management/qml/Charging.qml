import QtQuick

// How the car charges, as it reports it: the battery with its limit, and under it the timer, the cable and the two flaps. Only shown.
Item {
    id: root
    property var charge: ({})       // Cabin.charge
    readonly property bool wide: width > 1.9 * height + 200     // the facts in one row
    function hours(seconds) {
        const minutes = Math.ceil(seconds / 60), h = Math.floor(minutes / 60)
        return h ? qsTr("%1 h %2 min").arg(h).arg(minutes % 60) : qsTr("%1 min").arg(minutes)
    }
    readonly property string status: {
        const c = charge
        if (c.charging) return c.secondsLeft > 0 ? (c.limit === undefined ? qsTr("Charging, %1 left").arg(hours(c.secondsLeft)) : qsTr("Charging, %1 % in %2").arg(c.limit).arg(hours(c.secondsLeft))) : qsTr("Charging")
        if (c.charging === undefined) return qsTr("Not known whether it charges")
        if (c.cable === false) return qsTr("Not plugged in")
        if (c.limit !== undefined && c.percent >= c.limit) return qsTr("Charged to its limit")
        return c.wanted === false ? qsTr("Charging is stopped") : qsTr("Not charging")
    }
    readonly property string clock: { // the car says it for UTC; shown in the time of this place
        const at = new Date(charge.time || NaN)
        return isNaN(at) ? "" : at.toLocaleTimeString(Qt.locale(), "HH:mm")
    }
    function flap(open) { return open === undefined ? qsTr("Not known") : open ? qsTr("Open") : qsTr("Closed") }
    readonly property var facts: [
        [qsTr("Limit"), charge.limit === undefined ? qsTr("Not known") : `${charge.limit} %`, false],
        [qsTr("Timer"), charge.timer === Cabin.NoTimer ? qsTr("Off") : !(charge.timer > Cabin.NoTimer) ? qsTr("Not known") : !clock ? qsTr("On") : charge.timer === Cabin.Starts ? qsTr("Starts %1").arg(clock) : qsTr("Ready by %1").arg(clock), charge.timer > Cabin.NoTimer],
        [qsTr("Cable"), charge.cable === undefined ? qsTr("Not known") : !charge.cable ? qsTr("Not plugged in") : charge.cableLocked === undefined ? qsTr("Plugged in") : charge.cableLocked ? qsTr("Locked") : qsTr("Unlocked"), !!charge.cable],
        [qsTr("Charge port"), flap(charge.port), !!charge.port],
        [qsTr("Fuel flap"), flap(charge.fuelFlap), !!charge.fuelFlap]]

    Column {
        anchors.centerIn: parent
        width: Math.min(parent.width, 860)
        spacing: Math.max(12, Math.min(30, (root.height - 150) / 3))
        Item {
            width: parent.width; height: 40
            Text {
                objectName: "percent"
                anchors { left: parent.left; bottom: parent.bottom }
                text: root.charge.percent === undefined ? "– %" : `${root.charge.percent} %`; color: "#fff4e8"; font { family: "Roboto Flex"; pixelSize: 36; weight: Font.Medium }
            }
            Text {
                objectName: "charging"
                anchors { right: parent.right; bottom: parent.bottom; bottomMargin: 5 }
                text: root.status; color: root.charge.charging ? "#ffd9a8" : "#c9b8aa"; font { family: "Roboto Flex"; pixelSize: 15; weight: Font.Medium }
            }
        }
        Item { // the battery, and where it is to stop
            width: parent.width; height: 22
            Rectangle {
                id: battery
                width: parent.width - 8; height: parent.height; radius: 8; color: "#2b211c"; border.color: "#4d3d33"
                Rectangle {
                    id: full
                    x: 3; y: 3; height: parent.height - 6; radius: 5
                    width: (parent.width - 6) * Math.max(0, Math.min(1, (root.charge.percent ?? 0) / 100))
                    visible: width > 1
                    gradient: Gradient { orientation: Gradient.Horizontal; GradientStop { position: 0; color: "#c96f2e" } GradientStop { position: 1; color: root.charge.charging ? "#ffd9a8" : "#d97757" } }
                    Behavior on width { NumberAnimation { duration: 600; easing.type: Easing.InOutQuad } }
                    SequentialAnimation on opacity { // energy flows
                        running: root.visible && !!root.charge.charging
                        loops: Animation.Infinite
                        onRunningChanged: if (!running) full.opacity = 1
                        NumberAnimation { to: 0.65; duration: 1100; easing.type: Easing.InOutSine }
                        NumberAnimation { to: 1; duration: 1100; easing.type: Easing.InOutSine }
                    }
                }
                Rectangle { visible: root.charge.limit !== undefined; x: 3 + (parent.width - 6) * (root.charge.limit ?? 0) / 100 - 1; y: -4; width: 2; height: parent.height + 8; color: "#fff4e8" }
            }
            Rectangle { anchors { left: battery.right; leftMargin: 2; verticalCenter: parent.verticalCenter } width: 5; height: 10; radius: 2; color: "#4d3d33" }
        }
        Grid {
            id: grid
            columns: root.wide ? 5 : 3
            width: parent.width; columnSpacing: 8; rowSpacing: 12
            Repeater {
                model: root.facts
                Column {
                    id: fact
                    required property var modelData
                    required property int index
                    objectName: "fact" + index
                    readonly property string words: modelData[1]
                    width: (grid.width - (grid.columns - 1) * grid.columnSpacing) / grid.columns; spacing: 3
                    Text { width: parent.width; elide: Text.ElideRight; text: fact.modelData[0]; color: "#c9b8aa"; font { family: "Roboto Flex"; pixelSize: 13 } }
                    Text { width: parent.width; elide: Text.ElideRight; text: fact.words; color: fact.modelData[2] ? "#ffd9a8" : "#e9ddd3"; font { family: "Roboto Flex"; pixelSize: 15; weight: Font.Medium } }
                }
            }
        }
    }
}
