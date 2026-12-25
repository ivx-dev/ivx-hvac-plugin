import QtQuick

// A front station, as the plugin says it (Presenter).
QtObject {
    required property int seat              // of HvacSeat
    property var from: ({})
    readonly property real temperature: from.temperature ?? 22
    readonly property int fan: from.fan ?? 1        // the step it has when it blows
    readonly property int air: from.air ?? 1
    readonly property bool on: from.on ?? false     // it blows
    readonly property int temperatureIs: from.temperatureIs ?? 2    // Presenter.Is
    readonly property int fanIs: from.fanIs ?? 2
    readonly property int airIs: from.airIs ?? 2
}
