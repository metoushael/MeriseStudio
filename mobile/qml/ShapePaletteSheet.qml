import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: root
    property QtObject theme
    property real targetX: 0
    property real targetY: 0

    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    width: parent ? Math.min(parent.width, 520) : 360
    height: Math.min(parent ? parent.height * 0.72 : 460, 520)
    x: parent ? (parent.width - width) / 2 : 0
    y: parent ? parent.height - height : 0
    padding: 16

    background: Rectangle {
        color: theme.surface
        radius: 20
        border.color: theme.border
        border.width: 1
    }

    readonly property var shapeItems: [
        { kind: 0,  name: "Entité",         cat: "MCD",     color: "#2563EB", tag: "ENT" },
        { kind: 1,  name: "Association",    cat: "MCD",     color: "#7C3AED", tag: "ASS" },
        { kind: 11, name: "Héritage",       cat: "Merise 2",color: "#4338CA", tag: "XT"  },
        { kind: 10, name: "CIF",            cat: "Merise 2",color: "#0F766E", tag: "CIF" },
        { kind: 13, name: "Contrainte",     cat: "Merise 2",color: "#B45309", tag: "X/I" },
        { kind: 2,  name: "Table MPD",      cat: "MPD",     color: "#059669", tag: "TBL" },
        { kind: 3,  name: "Événement",      cat: "MCT/MOT", color: "#475569", tag: "EVT" },
        { kind: 4,  name: "Opération",      cat: "MCT/MOT", color: "#475569", tag: "OPE" },
        { kind: 12, name: "Synchronisation",cat: "MCT/MOT", color: "#475569", tag: "SYN" },
        { kind: 5,  name: "Acteur",         cat: "Flux",    color: "#475569", tag: "ACT" },
        { kind: 6,  name: "Décision",       cat: "MCT/MOT", color: "#475569", tag: "DEC" },
        { kind: 7,  name: "Cadre / Zone",   cat: "Annotation", color: "#64748B", tag: "CAD" },
        { kind: 9,  name: "Note texte",     cat: "Annotation", color: "#64748B", tag: "TXT" }
    ]

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            Text {
                text: "Ajouter un élément"
                color: theme.textPrimary
                font.pixelSize: 18
                font.bold: true
                Layout.fillWidth: true
            }
            Button {
                text: "Fermer"
                flat: true
                onClicked: root.close()
            }
        }

        GridView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            cellWidth: Math.floor(width / (width >= 420 ? 3 : 2))
            cellHeight: 84
            model: root.shapeItems

            delegate: Item {
                required property var modelData
                width: GridView.view.cellWidth
                height: GridView.view.cellHeight

                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 4
                    radius: 12
                    color: theme.surfaceAlt
                    border.color: theme.border
                    border.width: 1

                    ColumnLayout {
                        anchors.centerIn: parent
                        spacing: 4
                        Rectangle {
                            Layout.alignment: Qt.AlignHCenter
                            width: 44; height: 24; radius: 6
                            color: modelData.color
                            Text {
                                anchors.centerIn: parent
                                text: modelData.tag
                                color: "#FFFFFF"
                                font.pixelSize: 10
                                font.bold: true
                            }
                        }
                        Text {
                            Layout.alignment: Qt.AlignHCenter
                            text: modelData.name
                            color: theme.textPrimary
                            font.pixelSize: 12
                            font.bold: true
                        }
                        Text {
                            Layout.alignment: Qt.AlignHCenter
                            text: modelData.cat
                            color: theme.textSecondary
                            font.pixelSize: 10
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            ctrl.addShape(modelData.kind, root.targetX, root.targetY)
                            root.close()
                        }
                    }
                }
            }
        }
    }
}
