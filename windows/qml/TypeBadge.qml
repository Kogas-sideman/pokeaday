// TypeBadge.qml - a type, like FIRE, in its color
import QtQuick

Rectangle {
    property string type
    width: 135
    height: 33
    radius: 5
    gradient: Gradient {
        GradientStop { position: 0; color: Theme.typeColor(type) }
        GradientStop { position: 1; color: Qt.darker(Theme.typeColor(type), 1.25) }
    }
    Text {
        anchors.centerIn: parent
        text: type.toUpperCase()
        color: "white"
        style: Text.Raised; styleColor: Qt.rgba(0, 0, 0, 0.35)
        font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 2 }
    }
}
