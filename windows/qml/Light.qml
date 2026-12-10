// Light.qml - the blue glass light on the lid
import QtQuick
import QtQuick.Shapes

Item {
    id: light
    property real radius: 14
    width: radius * 2 + 4
    height: width

    Rectangle {                         // the dark ring around it
        anchors.fill: parent
        radius: width / 2
        color: "#2E2E33"
    }
    Shape {
        anchors.centerIn: parent
        width: light.radius * 2
        height: width
        ShapePath {
            strokeColor: "transparent"
            fillGradient: RadialGradient {
                centerX: light.radius * 0.8; centerY: light.radius * 0.8
                focalX: centerX; focalY: centerY
                centerRadius: light.radius * 1.2
                GradientStop { position: 0; color: "#8CCBF2" }
                GradientStop { position: 0.45; color: "#358AC4" }
                GradientStop { position: 1; color: "#123C5C" }
            }
            PathAngleArc { centerX: light.radius; centerY: light.radius; radiusX: light.radius; radiusY: light.radius; sweepAngle: 360 }
        }
    }
    Rectangle {                         // the shine
        width: light.radius * 0.4
        height: width
        radius: width / 2
        color: "#E8F6FF"
        x: light.width / 2 - light.radius * 0.35 - width / 2
        y: x
    }
}
