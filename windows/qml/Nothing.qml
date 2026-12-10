// Nothing.qml - a quiet message in the middle of a page with nothing to show, like "No other forms"
import QtQuick

Text {
    anchors.centerIn: parent
    color: Theme.dim
    font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.DemiBold }
}
