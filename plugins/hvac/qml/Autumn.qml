pragma Singleton
import QtQuick

// Every colour of the view: Nina's autumn (her shell.html, side.html and nina-card.js; `Look` of IVX.Catalog has the same).
QtObject {
    // hers
    readonly property color ground: "#14100e"
    readonly property color accent: "#d97757"
    readonly property color ember: "#c96f2e"
    readonly property color amber: "#ffd9a8"
    readonly property color text: "#e9ddd3"
    readonly property color second: "#c9b8aa"
    readonly property color line: Qt.rgba(233 / 255, 221 / 255, 211 / 255, 0.18)
    // from hers
    readonly property color lit: "#fff4e8"              // what is on
    readonly property color dim: "#8c7d71"              // what is off
    readonly property color rail: "#3d3029"             // the part of a scale that is not reached
    readonly property color raised: "#33221a"           // the light side of a card or a dial
    readonly property color deep: "#0b0908"

    // The air by its temperature, 0 cold to 1 hot: pale as frost, her clay, glowing coals. `glow` is its brightest thread.
    function air(part) { return part < 0.5 ? mix("#b7a596", accent, part * 2) : mix(accent, "#c42d12", part * 2 - 1) }
    function glow(part) { return part < 0.5 ? mix("#fffaf3", amber, part * 2) : mix(amber, "#ffab6b", part * 2 - 1) }
    // a step of the fan, 0 the least to 1 the most
    function step(part) { return mix(amber, accent, part) }
    function mix(a, b, t) {
        const p = Qt.color(a), q = Qt.color(b)
        return Qt.rgba(p.r + (q.r - p.r) * t, p.g + (q.g - p.g) * t, p.b + (q.b - p.b) * t, 1)
    }
}
