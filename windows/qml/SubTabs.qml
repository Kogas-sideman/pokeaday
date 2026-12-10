// SubTabs.qml - a row of small word tabs, like SIZE / TRAINERS / ANIME
import QtQuick

FocusScope {
    id: subTabs
    property var labels: []
    property int current: 0
    property string namePrefix: "subTab"
    height: 45

    Rectangle { anchors.fill: parent; color: Theme.surface }
    Rectangle { width: parent.width; height: 1; anchors.bottom: parent.bottom; color: Theme.line }

    Row {
        anchors.fill: parent
        Repeater {
            model: subTabs.labels
            FocusScope {
                id: tab
                objectName: subTabs.namePrefix + index
                width: subTabs.width / subTabs.labels.length
                height: subTabs.height
                activeFocusOnTab: true
                signal activated()
                onActivated: subTabs.current = index
                readonly property bool active: subTabs.current === index
                readonly property bool lit: activeFocus || mouse.containsMouse
                readonly property bool highlighted: activeFocus

                Rectangle {
                    anchors.fill: parent; anchors.margins: 3
                    color: "transparent"; radius: 6
                    border.width: 2; border.color: Theme.accent
                    visible: tab.activeFocus
                }
                Text {
                    anchors.centerIn: parent
                    text: modelData
                    color: tab.active ? Theme.accent : tab.lit ? Theme.soft : Theme.dim
                    font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 1.5 }
                }
                Rectangle {
                    visible: tab.active
                    x: 12; width: parent.width - 24; height: 4
                    anchors.bottom: parent.bottom
                    color: Theme.accent
                }
                MouseArea { id: mouse; anchors.fill: parent; hoverEnabled: true; onClicked: tab.activated() }
                Keys.onReturnPressed: tab.activated()
                Keys.onEnterPressed: tab.activated()
            }
        }
    }
}
