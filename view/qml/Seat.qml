import QtQuick
import QtQuick.Shapes

// A car seat from the side, 360 by 330.
Item {
    id: root
    width: 360; height: 330
    component Part: ShapePath {
        id: part
        property alias path: svg.path
        property real x1: 90
        property real x2: 300
        strokeColor: "#7a5f4e"; strokeWidth: 1.2
        fillGradient: LinearGradient {
            x1: part.x1; x2: part.x2; y1: 0; y2: 120
            GradientStop { position: 0; color: "#6b4c3b" }
            GradientStop { position: 0.45; color: "#2b1e18" }
            GradientStop { position: 1; color: "#0f0b09" }
        }
        PathSvg { id: svg }
    }
    Rectangle { x: 78; y: 306; width: 220; height: 18; radius: 9; color: "#70000000" }
    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        Part { path: "M112 284 L250 284 L262 312 L100 312 Z" }
        Part { x1: 200; x2: 300; path: "M262 52 C257 32 268 12 284 9 C299 7 306 22 303 40 C301 56 293 66 281 66 C270 66 264 62 262 52 Z" }
        Part { x1: 196; x2: 300; path: "M208 240 C198 192 220 122 246 80 C256 64 282 60 294 73 C304 88 299 132 291 172 C285 208 279 238 266 258 C248 272 218 266 208 240 Z" }
        Part { path: "M84 250 C90 230 136 224 180 228 C212 231 244 238 262 254 C268 272 254 287 232 288 L116 288 C92 286 78 270 84 250 Z" }
        ShapePath { // the seams
            strokeColor: "#93705a"; strokeWidth: 1; fillColor: "transparent"
            PathSvg { path: "M226 236 C220 196 236 138 262 90 M104 250 C140 238 190 240 236 256 M222 172 C240 176 262 176 288 170" }
        }
    }
}
