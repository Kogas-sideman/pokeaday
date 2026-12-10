// PageTabs.qml - DEX, STATS, EVO, FORMS, ANATOMY and MORE, along the top of the right side
import QtQuick

FocusScope {
    id: tabs
    objectName: "pageTabs"
    height: 75

    property int current: 0
    readonly property var names: ["DEX", "STATS", "EVO", "FORMS", "ANATOMY", "MORE"]
    readonly property var icons: ["dex", "stats", "evo", "forms", "body", "more"]

    // Next or previous tab, going round at the ends
    function step(by) { current = (current + by + names.length) % names.length }

    // Puts the highlight on the tab that's open
    function focusCurrent() { row.children[current].forceActiveFocus() }

    Rectangle { anchors.fill: parent; color: Theme.surface }
    Rectangle { width: parent.width; height: 1; anchors.bottom: parent.bottom; color: Theme.line }

    Row {
        id: row
        anchors.fill: parent
        Repeater {
            model: tabs.names.length
            FocusScope {
                id: tab
                objectName: "tab" + index
                width: tabs.width / tabs.names.length
                height: tabs.height
                activeFocusOnTab: true
                readonly property bool active: tabs.current === index
                readonly property bool lit: activeFocus || mouse.containsMouse
                readonly property bool highlighted: activeFocus

                Rectangle { anchors.fill: parent; color: Theme.accent; opacity: tab.active ? 0.2 : 0 }
                Rectangle {
                    visible: tab.active
                    x: 9; width: parent.width - 18; height: 4
                    anchors.bottom: parent.bottom
                    color: Theme.accent
                }
                Rectangle {                         // where you are, when using the keys
                    anchors.fill: parent; anchors.margins: 4
                    color: "transparent"; radius: 6
                    border.width: 2; border.color: Theme.accent
                    visible: tab.activeFocus
                }
                Icon {
                    x: (parent.width - width) / 2; y: 13
                    width: 30; height: 30
                    name: tabs.icons[index]
                    color: tab.active ? Theme.accent : tab.lit ? Theme.soft : Theme.dim
                }
                Text {
                    objectName: "tabLabel"
                    y: 46; width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    text: tabs.names[index]
                    color: tab.active || tab.lit ? Theme.text : Theme.dim
                    font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold }
                }
                MouseArea { id: mouse; anchors.fill: parent; hoverEnabled: true; onClicked: tabs.current = index }
                Keys.onReturnPressed: tabs.current = index
                Keys.onEnterPressed: tabs.current = index
            }
        }
    }
}
