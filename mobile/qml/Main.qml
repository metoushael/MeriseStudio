import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    visible: true
    width: 420
    height: 820
    minimumWidth: 320
    minimumHeight: 480
    title: "Merise Studio"

    property Theme theme: Theme {}
    property int currentTab: 0

    Material.theme: ctrl.darkTheme ? Material.Dark : Material.Light
    Material.accent: theme.accent
    Material.primary: theme.surface

    color: theme.bg

    // Top app bar
    header: Rectangle {
        height: 56
        color: theme.surface
        border.color: theme.borderSubtle
        border.width: 1

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 8
            spacing: 8

            Image {
                source: "qrc:/logo/merise-studio-icone.png"
                width: 28
                height: 28
                Layout.preferredWidth: 28
                Layout.preferredHeight: 28
                fillMode: Image.PreserveAspectFit
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                Text {
                    text: "Merise Studio"
                    color: theme.textPrimary
                    font.pixelSize: 15
                    font.bold: true
                }
                Text {
                    text: ctrl.statusMessage
                    color: theme.textSecondary
                    font.pixelSize: 10
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }

            Button {
                text: "Ann."
                flat: true
                enabled: ctrl.canUndo
                implicitWidth: 52
                implicitHeight: 44
                font.pixelSize: 12
                onClicked: ctrl.undo()
            }
            Button {
                text: "Rét."
                flat: true
                enabled: ctrl.canRedo
                implicitWidth: 52
                implicitHeight: 44
                font.pixelSize: 12
                onClicked: ctrl.redo()
            }
        }
    }

    // Main tabbed workspace
    StackLayout {
        anchors.fill: parent
        currentIndex: win.currentTab

        DiagramCanvas {
            id: canvasTab
            theme: win.theme
            onOpenPaletteRequested: function(sx, sy) {
                paletteSheet.targetX = sx
                paletteSheet.targetY = sy
                paletteSheet.open()
            }
            onOpenInspectorRequested: win.currentTab = 1
        }

        InspectorSheet {
            theme: win.theme
        }

        ToolsPage {
            theme: win.theme
            onFocusShapeRequested: function(uid) {
                win.currentTab = 0
                canvasTab.focusOnShape(uid)
            }
        }

        LearnPage {
            theme: win.theme
            onOpenCanvasRequested: win.currentTab = 0
        }

        FilePage {
            theme: win.theme
            onOpenCanvasRequested: win.currentTab = 0
        }
    }

    ShapePaletteSheet {
        id: paletteSheet
        theme: win.theme
    }

    // Ergonomic bottom navigation bar (5 tabs, >= 56dp touch height)
    footer: Rectangle {
        height: 62
        color: theme.surface
        border.color: theme.borderSubtle
        border.width: 1

        RowLayout {
            anchors.fill: parent
            spacing: 0

            Repeater {
                model: [
                    { label: "Schéma",     badge: 0 },
                    { label: "Inspecteur", badge: 0 },
                    { label: "Outils",     badge: ctrl.errorCount },
                    { label: "Apprendre",  badge: 0 },
                    { label: "Fichier",    badge: 0 }
                ]
                delegate: Item {
                    required property int index
                    required property var modelData
                    readonly property bool active: win.currentTab === index
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    ColumnLayout {
                        anchors.centerIn: parent
                        spacing: 4

                        Rectangle {
                            Layout.alignment: Qt.AlignHCenter
                            width: active ? 46 : 24
                            height: 4
                            radius: 2
                            color: active ? theme.accent : "transparent"
                        }

                        Row {
                            Layout.alignment: Qt.AlignHCenter
                            spacing: 4
                            Text {
                                text: modelData.label
                                color: active ? theme.accent : theme.textSecondary
                                font.pixelSize: 12
                                font.bold: active
                            }
                            Rectangle {
                                visible: modelData.badge > 0
                                width: 16; height: 16; radius: 8
                                color: theme.danger
                                Text {
                                    anchors.centerIn: parent
                                    text: modelData.badge > 9 ? "9+" : modelData.badge
                                    color: "#FFFFFF"
                                    font.pixelSize: 9
                                    font.bold: true
                                }
                            }
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: win.currentTab = index
                    }
                }
            }
        }
    }
}
