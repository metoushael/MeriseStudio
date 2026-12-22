import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"

Item {
    id: root
    property QtObject theme
    property int subTab: 0
    signal focusShapeRequested(int uid)

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Compact horizontal sub-tabs
        ScrollView {
            Layout.fillWidth: true
            Layout.preferredHeight: 50
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ScrollBar.vertical.policy: ScrollBar.AlwaysOff
            contentHeight: height

            Row {
                anchors.verticalCenter: parent.verticalCenter
                leftPadding: 12
                rightPadding: 12
                spacing: 6
                Repeater {
                    model: ["Audit", "MLD & SQL", "Dictionnaire", "Import SQL", "Normalisation"]
                    delegate: Rectangle {
                        required property int index
                        required property string modelData
                        width: tl.implicitWidth + 24
                        height: 36
                        radius: 18
                        color: root.subTab === index ? theme.accent : theme.surfaceAlt
                        border.color: root.subTab === index ? theme.accent : theme.border
                        border.width: 1
                        Text {
                            id: tl
                            anchors.centerIn: parent
                            text: modelData
                            color: root.subTab === index ? "#FFFFFF" : theme.textPrimary
                            font.pixelSize: 12
                            font.bold: root.subTab === index
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: root.subTab = index
                        }
                    }
                }
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: root.subTab

            // 0: AUDIT / VALIDATION
            ScrollView {
                clip: true
                contentWidth: availableWidth
                ColumnLayout {
                    width: parent.width
                    spacing: 10

                    SectionCard {
                        theme: root.theme
                        Layout.fillWidth: true
                        Layout.margins: 12
                        title: "Vérification Merise 2"

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "Erreurs : " + ctrl.errorCount + "   |   Avertissements : " + ctrl.warningCount
                                color: ctrl.errorCount > 0 ? theme.danger : (ctrl.warningCount > 0 ? theme.amber : theme.emerald)
                                font.pixelSize: 13
                                font.bold: true
                                Layout.fillWidth: true
                            }
                            Button {
                                text: "Re-vérifier"
                                onClicked: ctrl.runCheck()
                            }
                        }

                        Button {
                            text: "Auto-disposition du schéma"
                            Layout.fillWidth: true
                            onClicked: ctrl.autoLayout()
                        }
                    }

                    Repeater {
                        model: ctrl.issues
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.leftMargin: 12
                            Layout.rightMargin: 12
                            implicitHeight: issCol.implicitHeight + 20
                            radius: 10
                            color: modelData.severity === 0 ? theme.dangerSoft
                                 : (modelData.severity === 1 ? theme.amberSoft : theme.emeraldSoft)
                            border.color: modelData.severity === 0 ? theme.danger
                                        : (modelData.severity === 1 ? theme.amber : theme.emerald)
                            border.width: 1

                            ColumnLayout {
                                id: issCol
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 4
                                Text {
                                    text: (modelData.severity === 0 ? "[ERREUR] "
                                         : (modelData.severity === 1 ? "[ATTENTION] " : "[OK] "))
                                         + modelData.message
                                    color: theme.textPrimary
                                    font.pixelSize: 13
                                    font.bold: true
                                    wrapMode: Text.WordWrap
                                    Layout.fillWidth: true
                                }
                                Text {
                                    text: modelData.suggestion
                                    color: theme.textSecondary
                                    font.pixelSize: 12
                                    wrapMode: Text.WordWrap
                                    Layout.fillWidth: true
                                }
                            }

                            MouseArea {
                                anchors.fill: parent
                                enabled: modelData.shapeUid > 0
                                onClicked: root.focusShapeRequested(modelData.shapeUid)
                            }
                        }
                    }
                    Item { Layout.preferredHeight: 16 }
                }
            }

            // 1: MLD & SQL
            ScrollView {
                clip: true
                contentWidth: availableWidth
                ColumnLayout {
                    width: parent.width
                    spacing: 10

                    SectionCard {
                        theme: root.theme
                        Layout.fillWidth: true
                        Layout.margins: 12
                        title: "MLD (Modèle Logique)"

                        TextArea {
                            Layout.fillWidth: true
                            readOnly: true
                            wrapMode: TextArea.Wrap
                            text: ctrl.mldText.length ? ctrl.mldText : "(Aucun modèle)"
                            font.family: "monospace"
                            font.pixelSize: 12
                        }
                        Button {
                            text: "Copier le MLD"
                            Layout.fillWidth: true
                            onClicked: ctrl.copyToClipboard(ctrl.mldText)
                        }
                    }

                    SectionCard {
                        theme: root.theme
                        Layout.fillWidth: true
                        Layout.leftMargin: 12
                        Layout.rightMargin: 12
                        title: "Script SQL généré"

                        ChipSelector {
                            theme: root.theme
                            model: ["MySQL", "PostgreSQL", "SQLite"]
                            currentIndex: ctrl.sqlDialect
                            onSelected: function(idx) { ctrl.sqlDialect = idx }
                        }

                        TextArea {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 240
                            readOnly: true
                            wrapMode: TextArea.NoWrap
                            text: ctrl.sqlText
                            font.family: "monospace"
                            font.pixelSize: 11
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            Button {
                                text: "Copier SQL"
                                highlighted: true
                                Layout.fillWidth: true
                                onClicked: ctrl.copyToClipboard(ctrl.sqlText)
                            }
                            Button {
                                text: "Exporter .sql"
                                Layout.fillWidth: true
                                onClicked: ctrl.quickExportSql()
                            }
                        }
                    }
                    Item { Layout.preferredHeight: 16 }
                }
            }

            // 2: DICTIONNAIRE DE DONNEES
            ScrollView {
                clip: true
                contentWidth: availableWidth
                ColumnLayout {
                    width: parent.width
                    spacing: 8

                    SectionCard {
                        theme: root.theme
                        Layout.fillWidth: true
                        Layout.margins: 12
                        title: "Dictionnaire de données (" + ctrl.dictionary.length + ")"

                        Repeater {
                            model: ctrl.dictionary
                            delegate: Rectangle {
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: dRow.implicitHeight + 12
                                radius: 8
                                color: theme.surfaceAlt
                                ColumnLayout {
                                    id: dRow
                                    anchors.fill: parent
                                    anchors.margins: 8
                                    spacing: 2
                                    RowLayout {
                                        Layout.fillWidth: true
                                        Text {
                                            text: (modelData.isKey ? "#" : "") + modelData.code
                                            color: modelData.isKey ? theme.accent : theme.textPrimary
                                            font.bold: true
                                            font.pixelSize: 13
                                            Layout.fillWidth: true
                                        }
                                        Text {
                                            text: modelData.type
                                            color: theme.textSecondary
                                            font.family: "monospace"
                                            font.pixelSize: 11
                                        }
                                    }
                                    Text {
                                        text: modelData.owner + (modelData.constraints.length ? ("  |  " + modelData.constraints) : "")
                                        color: theme.textSecondary
                                        font.pixelSize: 11
                                    }
                                }
                            }
                        }
                    }
                    Item { Layout.preferredHeight: 16 }
                }
            }

            // 3: IMPORT SQL -> MCD / MPD
            ScrollView {
                clip: true
                contentWidth: availableWidth
                ColumnLayout {
                    width: parent.width
                    spacing: 10

                    SectionCard {
                        theme: root.theme
                        Layout.fillWidth: true
                        Layout.margins: 12
                        title: "Importer du SQL DDL"

                        TextArea {
                            id: sqlInput
                            Layout.fillWidth: true
                            Layout.preferredHeight: 200
                            font.family: "monospace"
                            font.pixelSize: 11
                            placeholderText: "CREATE TABLE client (id INT PRIMARY KEY, nom VARCHAR(80));"
                            text: "CREATE TABLE client (\n  id_client INT PRIMARY KEY,\n  nom VARCHAR(80) NOT NULL\n);\n\nCREATE TABLE commande (\n  num_cmd INT PRIMARY KEY,\n  date_cmd DATE,\n  id_client INT REFERENCES client(id_client)\n);"
                        }

                        Text {
                            id: importStatus
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            font.pixelSize: 12
                            color: theme.textSecondary
                            text: "Prend en charge MySQL, PostgreSQL et SQLite (inline ou ALTER TABLE)."
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            Button {
                                text: "Importer en MCD"
                                highlighted: true
                                Layout.fillWidth: true
                                onClicked: {
                                    var r = ctrl.importSqlText(sqlInput.text, true)
                                    importStatus.text = r.ok
                                        ? ("Succès : " + r.tables + " élément(s), " + r.links + " lien(s).")
                                        : ("Erreur : " + r.errors.join(" | "))
                                    importStatus.color = r.ok ? theme.emerald : theme.danger
                                }
                            }
                            Button {
                                text: "Importer en MPD"
                                Layout.fillWidth: true
                                onClicked: {
                                    var r = ctrl.importSqlText(sqlInput.text, false)
                                    importStatus.text = r.ok
                                        ? ("Succès : " + r.tables + " table(s), " + r.links + " lien(s).")
                                        : ("Erreur : " + r.errors.join(" | "))
                                    importStatus.color = r.ok ? theme.emerald : theme.danger
                                }
                            }
                        }
                    }
                }
            }

            // 4: NORMALISATION / DEPENDANCES FONCTIONNELLES
            ScrollView {
                clip: true
                contentWidth: availableWidth
                ColumnLayout {
                    width: parent.width
                    spacing: 10

                    SectionCard {
                        theme: root.theme
                        Layout.fillWidth: true
                        Layout.margins: 12
                        title: "Analyse des Dépendances Fonctionnelles"

                        Text { text: "Attributs (séparés par des virgules)"; color: theme.textSecondary; font.pixelSize: 12 }
                        TextField {
                            id: fdAttrs
                            Layout.fillWidth: true
                            text: "id_cmd, date_cmd, id_cli, nom_cli, cp, ville"
                        }

                        Text { text: "Dépendances (une par ligne ou ;) "; color: theme.textSecondary; font.pixelSize: 12 }
                        TextArea {
                            id: fdRules
                            Layout.fillWidth: true
                            Layout.preferredHeight: 110
                            font.family: "monospace"
                            text: "id_cmd -> date_cmd, id_cli\nid_cli -> nom_cli, cp\ncp -> ville"
                        }

                        Button {
                            text: "Analyser (2FN / 3FN / BCNF)"
                            highlighted: true
                            Layout.fillWidth: true
                            onClicked: ctrl.analyzeFunctionalDeps(fdAttrs.text, fdRules.text)
                        }

                        TextArea {
                            visible: ctrl.fdResult.length > 0
                            Layout.fillWidth: true
                            readOnly: true
                            wrapMode: TextArea.Wrap
                            text: ctrl.fdResult
                            font.family: "monospace"
                            font.pixelSize: 12
                        }
                    }
                }
            }
        }
    }
}
