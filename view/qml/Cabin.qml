import QtQuick
import QtQuick.Shapes

// A cabin seen from the seats, 640 by 300: nobody's car. The air's streams are laid over it.
Item {
    width: 640; height: 300
    component Vent: Rectangle {
        height: 15; radius: 4; color: "#0b0807"; border.color: "#54443a"
        Column {
            anchors.centerIn: parent; spacing: 3
            Repeater { model: 3; Rectangle { width: parent.parent.width - 10; height: 1; color: "#54443a" } }
        }
    }
    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: "#3c3029"; strokeWidth: 1.5
            fillGradient: LinearGradient { y1: 14; y2: 118
                GradientStop { position: 0; color: "#17110e" } GradientStop { position: 1; color: "#3a2c24" } }
            PathSvg { path: "M124 14 H516 L598 118 C480 94 160 94 42 118 Z" }
        }
        ShapePath {
            strokeColor: "#4d3d33"; strokeWidth: 1.2
            fillGradient: LinearGradient { y1: 98; y2: 184
                GradientStop { position: 0; color: "#2c221c" } GradientStop { position: 1; color: "#100c0a" } }
            PathSvg { path: "M12 124 C160 96 480 96 628 124 L634 182 C480 168 160 168 6 182 Z" }
        }
        ShapePath {
            strokeColor: "#3c3029"; strokeWidth: 1.2; fillColor: "#110d0b"
            PathSvg { path: "M262 170 H378 L370 196 H352 L372 300 H268 L288 196 H270 Z" }
        }
    }
    Rectangle { x: 296; y: 116; width: 218; height: 40; radius: 6; color: "#0b0807"; border.color: "#4d3d33" }
    Vent { x: 24; y: 134; width: 44 }
    Vent { x: 572; y: 134; width: 44 }
    Vent { x: 272; y: 174; width: 44 }
    Vent { x: 324; y: 174; width: 44 }
    Rectangle { x: 106; y: 100; width: 124; height: 124; radius: 62; color: "transparent"; border.width: 9; border.color: "#271d18" }
    Rectangle { x: 110; y: 158; width: 116; height: 10; radius: 5; color: "#271d18" }
    Rectangle { x: 163; y: 164; width: 10; height: 54; radius: 5; color: "#271d18" }
    Rectangle { x: 148; y: 143; width: 40; height: 40; radius: 20; color: "#33271f"; border.color: "#4d3d33" }
}
