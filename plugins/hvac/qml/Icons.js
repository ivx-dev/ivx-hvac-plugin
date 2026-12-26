.pragma library
// The icons on a field of 32 by 32, drawn for this plugin: what is filled, what is stroked, and how wide.
const figure = "M21.7 12.8 L17.4 21 H9.8 L5.4 28.6"
const head = "M26.6 5.6 A3.3 3.3 0 1 1 20 5.6 A3.3 3.3 0 1 1 26.6 5.6 Z "
const waves = [10.5, 16, 21.5]
const heat = waves.map(x => `M${x} 27.5 c-1.9 -3 1.9 -5.4 0 -8.6 V13`).join(" ")
const tips = waves.map(x => `M${x - 2.4} 13.6 L${x} 10.2 L${x + 2.4} 13.6 Z`).join(" ")
// one blade, and the same three quarter turns on
const blade = [[16, 16], [12.2, 14.4], [8.2, 10.4], [9.8, 6.2], [11.6, 1.8], [18.6, 2.4], [19, 7.4], [19.2, 10.8], [16.4, 12.8], [16, 16]]
const blades = [0, 1, 2, 3].map(turn => {
    let p = blade
    for (let i = 0; i < turn; ++i) p = p.map(([x, y]) => [32 - y, x])
    return `M${p[0]} C${p[1]} ${p[2]} ${p[3]} C${p[4]} ${p[5]} ${p[6]} C${p[7]} ${p[8]} ${p[9]} Z`
}).join(" ")

const icons = {
    fan: {fill: blades},
    screen: {fill: head + "M7.6 1.8 L11.6 6.8 H9 V12.6 H6.2 V6.8 H3.6 Z", stroke: figure, width: 4.4},
    face: {fill: head + "M15.4 9 L10.4 13 V10.4 H4 V7.6 H10.4 V5 Z", stroke: figure, width: 4.4},
    floor: {fill: head + "M4.6 18.6 L0.6 13.6 H3.2 V7.8 H6 V13.6 H8.6 Z", stroke: figure, width: 4.4},
    // one figure and the three ways of the air to it, laid over each other
    seated: {fill: head, stroke: figure, width: 4.4},
    toScreen: {fill: "M11.6 0 L15.4 4.8 H13.1 V9 H10.1 V4.8 H7.8 Z"},
    toFace: {fill: "M15.6 14 L10.8 17.8 V15.5 H2.8 V12.5 H10.8 V10.2 Z"},
    toFloor: {fill: "M1.6 27.6 L-2.2 22.8 H0.1 V17.6 H3.1 V22.8 H5.4 Z"},
    front: {fill: tips, stroke: "M3 8.6 Q16 1.8 29 8.6 L24 21.6 M3 8.6 L8 21.6 " + heat, width: 1.9},
    rear: {fill: tips, stroke: "M7.6 22 H6.4 Q4.4 22 4.4 20 V7.4 Q4.4 5.4 6.4 5.4 H25.6 Q27.6 5.4 27.6 7.4 V20 Q27.6 22 25.6 22 H24.4 " + heat, width: 1.9},
    recirculation: {fill: "M19.6 15.4 L24.4 18.6 L19.6 21.8 Z",
        stroke: "M4 24.4 H28 Q30 24.4 30 22.4 V19.8 Q30 17.8 29 16.2 L26 11.4 Q24.6 9 21.8 9 H16.6 Q14.6 9 13.2 10.4 L8.8 14.8 L4.4 16 Q2 16.7 2 19 V22.4 Q2 24.4 4 24.4 Z M23 13.2 H17.2 A2.7 2.7 0 0 0 17.2 18.6 H20", width: 2},
    power: {stroke: "M16 3.4 V15 M10.6 7 A10.6 10.6 0 1 0 21.4 7", width: 2.4},
    thermometer: {fill: "M19.4 23.4 A3.4 3.4 0 1 1 12.6 23.4 A3.4 3.4 0 1 1 19.4 23.4 Z", stroke: "M12.6 17.6 V6.4 A3.4 3.4 0 0 1 19.4 6.4 V17.6 A6.7 6.7 0 1 1 12.6 17.6 Z M16 22 V11", width: 2},
    minus: {stroke: "M7 16 H25", width: 2.6},
    plus: {stroke: "M7 16 H25 M16 7 V25", width: 2.6}
}
