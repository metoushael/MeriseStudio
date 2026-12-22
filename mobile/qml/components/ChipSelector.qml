import QtQuick
import QtQuick.Layouts

Flow {
    id: root
    property QtObject theme
    property var model: []
    property int currentIndex: 0
    signal selected(int index, string label)

    spacing: 6

    Repeater {
        model: root.model
        delegate: Rectangle {
            required property int index
            required property var modelData
            readonly property bool active: index === root.currentIndex
            width: lbl.implicitWidth + 24
            height: 36
            radius: 18
            color: active ? theme.accent : theme.surfaceAlt
            border.color: active ? theme.accent : theme.border
            border.width: 1

            Text {
                id: lbl
                anchors.centerIn: parent
                text: modelData
                color: active ? "#FFFFFF" : theme.textPrimary
                font.pixelSize: 12
                font.bold: active
            }

            MouseArea {
                anchors.fill: parent
                onClicked: {
                    root.currentIndex = index
                    root.selected(index, String(modelData))
                }
            }
        }
    }
}
