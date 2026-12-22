import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import "components"

Item {
    id: root
    property QtObject theme
    signal openCanvasRequested()

    FileDialog {
        id: openDlg
        title: "Ouvrir un schéma .merise"
        fileMode: FileDialog.OpenFile
        nameFilters: ["Fichiers Merise (*.merise *.json)"]
        onAccepted: {
            if (ctrl.openMeriseFile(selectedFile)) root.openCanvasRequested()
        }
    }

    FileDialog {
        id: saveDlg
        title: "Enregistrer le schéma"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "merise"
        nameFilters: ["Fichiers Merise (*.merise)"]
        onAccepted: ctrl.saveMeriseFile(selectedFile)
    }

    ScrollView {
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth

        ColumnLayout {
            width: parent.width
            spacing: 10
            Item { Layout.preferredHeight: 2 }

            SectionCard {
                theme: root.theme
                Layout.fillWidth: true
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                title: "Projet : " + ctrl.currentFileName

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Button {
                        text: "Nouveau"
                        Layout.fillWidth: true
                        onClicked: { ctrl.newDocument(); root.openCanvasRequested() }
                    }
                    Button {
                        text: "Ouvrir"
                        Layout.fillWidth: true
                        onClicked: openDlg.open()
                    }
                    Button {
                        text: "Sauver"
                        highlighted: true
                        Layout.fillWidth: true
                        onClicked: saveDlg.open()
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Button {
                        text: "Ex. E-commerce"
                        Layout.fillWidth: true
                        onClicked: { ctrl.loadExampleSimple(); root.openCanvasRequested() }
                    }
                    Button {
                        text: "Ex. Merise 2"
                        Layout.fillWidth: true
                        onClicked: { ctrl.loadExampleComplete(); root.openCanvasRequested() }
                    }
                }
            }

            SectionCard {
                theme: root.theme
                Layout.fillWidth: true
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                title: "Exports rapides (Téléchargements)"

                Text {
                    text: "Format actuel : " + ctrl.pageCols + " x " + ctrl.pageRows + " page(s) — sans rognage."
                    color: theme.textSecondary
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Button { text: "PNG"; Layout.fillWidth: true; onClicked: ctrl.quickExportPng() }
                    Button { text: "SVG"; Layout.fillWidth: true; onClicked: ctrl.quickExportSvg() }
                    Button { text: ".merise"; Layout.fillWidth: true; onClicked: ctrl.quickExportMerise() }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Button {
                        text: "PDF (1 page)"
                        highlighted: true
                        Layout.fillWidth: true
                        onClicked: ctrl.quickExportPdf(false)
                    }
                    Button {
                        text: "PDF (" + (ctrl.pageCols * ctrl.pageRows) + " p.)"
                        Layout.fillWidth: true
                        onClicked: ctrl.quickExportPdf(true)
                    }
                }

                Button {
                    text: "Exporter le script SQL"
                    Layout.fillWidth: true
                    onClicked: ctrl.quickExportSql()
                }
            }

            SectionCard {
                theme: root.theme
                Layout.fillWidth: true
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                title: "Affichage et Page"

                SwitchDelegate {
                    Layout.fillWidth: true
                    text: "Thème sombre"
                    checked: ctrl.darkTheme
                    onToggled: ctrl.darkTheme = checked
                }
                SwitchDelegate {
                    Layout.fillWidth: true
                    text: "Afficher la grille"
                    checked: ctrl.showGrid
                    onToggled: ctrl.showGrid = checked
                }
                SwitchDelegate {
                    Layout.fillWidth: true
                    text: "Grille en points (au lieu de lignes)"
                    checked: ctrl.gridDots
                    onToggled: ctrl.gridDots = checked
                }
                SwitchDelegate {
                    Layout.fillWidth: true
                    text: "Magnétisme sur la grille"
                    checked: ctrl.snapToGrid
                    onToggled: ctrl.snapToGrid = checked
                }

                Text { text: "Format de page"; color: theme.textSecondary; font.pixelSize: 12 }
                ChipSelector {
                    theme: root.theme
                    model: ["A4", "A3", "Letter", "Legal"]
                    currentIndex: ctrl.pageFormat
                    onSelected: function(i) { ctrl.pageFormat = i }
                }

                Text { text: "Orientation"; color: theme.textSecondary; font.pixelSize: 12 }
                ChipSelector {
                    theme: root.theme
                    model: ["Portrait", "Paysage"]
                    currentIndex: ctrl.landscape ? 1 : 0
                    onSelected: function(i) { ctrl.landscape = (i === 1) }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Button {
                        text: "Ajuster la page"
                        Layout.fillWidth: true
                        onClicked: { ctrl.fitPageToContent(); root.openCanvasRequested() }
                    }
                    Button {
                        text: "Auto-disposition"
                        Layout.fillWidth: true
                        onClicked: { ctrl.autoLayout(); root.openCanvasRequested() }
                    }
                }
            }

            SectionCard {
                theme: root.theme
                Layout.fillWidth: true
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                title: "À propos"
                Text {
                    text: "Merise Studio Mobile 2.0.0\nAuteur : Metoushela Walker & Digital Mind\nCompatible 100% avec les fichiers .merise de la version PC."
                    color: theme.textSecondary
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }

            Item { Layout.preferredHeight: 16 }
        }
    }
}
