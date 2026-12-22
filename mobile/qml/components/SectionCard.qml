import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root
    property QtObject theme
    property string title: ""
    default property alias content: innerCol.data

    radius: 12
    color: theme.surface
    border.color: theme.border
    border.width: 1
    implicitHeight: mainCol.implicitHeight + 24

    ColumnLayout {
        id: mainCol
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        Text {
            visible: root.title.length > 0
            text: root.title
            color: theme.textPrimary
            font.pixelSize: 15
            font.bold: true
            Layout.fillWidth: true
        }

        ColumnLayout {
            id: innerCol
            Layout.fillWidth: true
            spacing: 8
        }
    }
}
