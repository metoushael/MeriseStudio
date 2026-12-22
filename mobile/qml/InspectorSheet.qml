import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"

Item {
    id: root
    property QtObject theme

    readonly property var shapeObj: ctrl.selectedShape
    readonly property var linkObj: ctrl.selectedLink
    readonly property bool hasShape: ctrl.selectedShapeUid > 0
    readonly property bool hasLink: ctrl.selectedLinkIndex >= 0

    property string newAttrName: ""
    property string newAttrType: "VARCHAR(100)"
    property bool newAttrPk: false
    property bool newAttrNn: false
    property bool newAttrUq: false
    property bool newAttrAi: false

    ScrollView {
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth

        ColumnLayout {
            width: parent.width
            spacing: 12

            Item { Layout.preferredHeight: 2 }

            // Empty state
            SectionCard {
                theme: root.theme
                visible: !root.hasShape && !root.hasLink
                Layout.fillWidth: true
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                title: "Inspecteur"
                Text {
                    text: "Sélectionnez une entité, une association, une table ou un lien sur le schéma pour modifier ses propriétés."
                    color: theme.textSecondary
                    wrapMode: Text.WordWrap
                    font.pixelSize: 13
                    Layout.fillWidth: true
                }
            }

            // SHAPE INSPECTOR
            SectionCard {
                theme: root.theme
                visible: root.hasShape
                Layout.fillWidth: true
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                title: root.hasShape ? (root.shapeObj.kindLabel + " — " + root.shapeObj.title) : ""

                Text {
                    text: "Nom / Titre"
                    color: theme.textSecondary
                    font.pixelSize: 12
                }
                RowLayout {
                    Layout.fillWidth: true
                    TextField {
                        id: titleField
                        Layout.fillWidth: true
                        text: root.hasShape ? (root.shapeObj.title || "") : ""
                        placeholderText: "Nom de l'élément"
                    }
                    Button {
                        text: "OK"
                        highlighted: true
                        onClicked: ctrl.updateShapeTitle(ctrl.selectedShapeUid, titleField.text)
                    }
                }

                // Constraint code selector
                ColumnLayout {
                    visible: root.hasShape && root.shapeObj.kind === 13
                    Layout.fillWidth: true
                    Text { text: "Code contrainte"; color: theme.textSecondary; font.pixelSize: 12 }
                    ChipSelector {
                        theme: root.theme
                        model: ["X", "I", "E", "S", "T", "XT"]
                        currentIndex: {
                            var arr = ["X", "I", "E", "S", "T", "XT"]
                            var idx = arr.indexOf(root.shapeObj.constraintCode || "X")
                            return idx >= 0 ? idx : 0
                        }
                        onSelected: function(i, lbl) {
                            ctrl.updateShapeConstraint(ctrl.selectedShapeUid, lbl)
                        }
                    }
                }

                // Raw text editor for Notes / non-structured shapes
                ColumnLayout {
                    visible: root.hasShape && !root.shapeObj.supportsAttrs && root.shapeObj.kind !== 13
                    Layout.fillWidth: true
                    Text { text: "Contenu"; color: theme.textSecondary; font.pixelSize: 12 }
                    TextArea {
                        id: rawArea
                        Layout.fillWidth: true
                        Layout.preferredHeight: 88
                        text: root.hasShape ? (root.shapeObj.text || "") : ""
                        wrapMode: TextArea.Wrap
                    }
                    Button {
                        text: "Appliquer le texte"
                        onClicked: ctrl.updateShapeRawText(ctrl.selectedShapeUid, rawArea.text)
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Button {
                        text: "Relier"
                        Layout.fillWidth: true
                        onClicked: ctrl.startConnect(ctrl.selectedShapeUid)
                    }
                    Button {
                        text: "Dupliquer"
                        Layout.fillWidth: true
                        onClicked: ctrl.duplicateSelected()
                    }
                    Button {
                        text: "Supprimer"
                        Layout.fillWidth: true
                        palette.buttonText: theme.danger
                        onClicked: ctrl.deleteSelected()
                    }
                }
            }

            // ATTRIBUTES EDITOR
            SectionCard {
                theme: root.theme
                visible: root.hasShape && root.shapeObj.supportsAttrs
                Layout.fillWidth: true
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                title: "Attributs"

                Repeater {
                    model: root.hasShape ? (root.shapeObj.attributes || []) : []
                    delegate: Rectangle {
                        required property int index
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: attrRow.implicitHeight + 12
                        radius: 8
                        color: theme.surfaceAlt
                        border.color: theme.borderSubtle
                        border.width: 1

                        RowLayout {
                            id: attrRow
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 6

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2
                                Text {
                                    text: (modelData.pk ? "#" : "") + modelData.name + " : " + modelData.type
                                    color: modelData.pk ? theme.accent : theme.textPrimary
                                    font.pixelSize: 13
                                    font.bold: modelData.pk
                                }
                                Text {
                                    text: [
                                        modelData.pk ? "PK" : "",
                                        modelData.nn ? "NOT NULL" : "",
                                        modelData.uq ? "UNIQUE" : "",
                                        modelData.ai ? "AUTO_INC" : "",
                                        modelData.def && modelData.def.length ? ("DEF=" + modelData.def) : ""
                                    ].filter(Boolean).join(" | ") || "Standard"
                                    color: theme.textSecondary
                                    font.pixelSize: 10
                                }
                            }
                            Button {
                                text: "PK"
                                flat: !modelData.pk
                                implicitWidth: 44
                                implicitHeight: 36
                                onClicked: ctrl.updateAttribute(ctrl.selectedShapeUid, index,
                                                                modelData.name, modelData.type,
                                                                !modelData.pk, modelData.nn,
                                                                modelData.uq, modelData.ai,
                                                                modelData.def || "")
                            }
                            Button {
                                text: "X"
                                flat: true
                                implicitWidth: 36
                                implicitHeight: 36
                                palette.buttonText: theme.danger
                                onClicked: ctrl.removeAttribute(ctrl.selectedShapeUid, index)
                            }
                        }
                    }
                }

                // Add new attribute form
                Rectangle {
                    Layout.fillWidth: true
                    height: 1
                    color: theme.borderSubtle
                }

                Text {
                    text: "Nouvel attribut"
                    color: theme.textSecondary
                    font.pixelSize: 12
                    font.bold: true
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    TextField {
                        id: attrNameField
                        Layout.fillWidth: true
                        placeholderText: "ex: email"
                    }
                    ComboBox {
                        id: attrTypeBox
                        Layout.preferredWidth: 140
                        editable: true
                        model: ["INT", "BIGINT", "VARCHAR(100)", "VARCHAR(255)", "TEXT",
                                "DATE", "DATETIME", "DECIMAL(10,2)", "BOOLEAN", "FLOAT"]
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    CheckBox { id: pkChk; text: "PK" }
                    CheckBox { id: nnChk; text: "NN" }
                    CheckBox { id: uqChk; text: "UQ" }
                    CheckBox { id: aiChk; text: "AI" }
                }

                Button {
                    text: "Ajouter l'attribut"
                    highlighted: true
                    Layout.fillWidth: true
                    onClicked: {
                        if (attrNameField.text.trim().length === 0) return
                        ctrl.addAttribute(ctrl.selectedShapeUid, attrNameField.text,
                                          attrTypeBox.editText, pkChk.checked,
                                          nnChk.checked, uqChk.checked, aiChk.checked, "")
                        attrNameField.text = ""
                        pkChk.checked = false
                        nnChk.checked = false
                        uqChk.checked = false
                        aiChk.checked = false
                    }
                }
            }

            // LINK INSPECTOR
            SectionCard {
                theme: root.theme
                visible: root.hasLink
                Layout.fillWidth: true
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                title: root.hasLink ? ("Lien : " + root.linkObj.aTitle + " -> " + root.linkObj.bTitle) : ""

                Text {
                    text: "Cardinalité côté " + (root.hasLink ? root.linkObj.aTitle : "A")
                    color: theme.textSecondary
                    font.pixelSize: 12
                }
                ChipSelector {
                    theme: root.theme
                    model: ["0,1", "1,1", "0,n", "1,n", ""]
                    currentIndex: {
                        var arr = ["0,1", "1,1", "0,n", "1,n", ""]
                        var i = arr.indexOf(root.linkObj.la || "")
                        return i >= 0 ? i : 4
                    }
                    onSelected: function(i, lbl) {
                        ctrl.updateLink(ctrl.selectedLinkIndex, lbl, root.linkObj.lb || "",
                                        root.linkObj.role || "", root.linkObj.style || 0,
                                        root.linkObj.relative || false, root.linkObj.arrow || false)
                    }
                }

                Text {
                    text: "Cardinalité côté " + (root.hasLink ? root.linkObj.bTitle : "B")
                    color: theme.textSecondary
                    font.pixelSize: 12
                }
                ChipSelector {
                    theme: root.theme
                    model: ["0,1", "1,1", "0,n", "1,n", ""]
                    currentIndex: {
                        var arr = ["0,1", "1,1", "0,n", "1,n", ""]
                        var i = arr.indexOf(root.linkObj.lb || "")
                        return i >= 0 ? i : 4
                    }
                    onSelected: function(i, lbl) {
                        ctrl.updateLink(ctrl.selectedLinkIndex, root.linkObj.la || "", lbl,
                                        root.linkObj.role || "", root.linkObj.style || 0,
                                        root.linkObj.relative || false, root.linkObj.arrow || false)
                    }
                }

                Text { text: "Rôle (optionnel)"; color: theme.textSecondary; font.pixelSize: 12 }
                RowLayout {
                    Layout.fillWidth: true
                    TextField {
                        id: roleField
                        Layout.fillWidth: true
                        text: root.hasLink ? (root.linkObj.role || "") : ""
                        placeholderText: "ex: chef, subordonne"
                    }
                    Button {
                        text: "OK"
                        onClicked: ctrl.updateLink(ctrl.selectedLinkIndex, root.linkObj.la || "",
                                                   root.linkObj.lb || "", roleField.text,
                                                   root.linkObj.style || 0,
                                                   root.linkObj.relative || false,
                                                   root.linkObj.arrow || false)
                    }
                }

                CheckBox {
                    text: "Identifiant relatif ((1,1))"
                    checked: root.hasLink ? (root.linkObj.relative || false) : false
                    onToggled: ctrl.updateLink(ctrl.selectedLinkIndex, root.linkObj.la || "",
                                               root.linkObj.lb || "", root.linkObj.role || "",
                                               checked ? 4 : 0, checked, root.linkObj.arrow || false)
                }

                CheckBox {
                    text: "Flèche directionnelle"
                    checked: root.hasLink ? (root.linkObj.arrow || false) : false
                    onToggled: ctrl.updateLink(ctrl.selectedLinkIndex, root.linkObj.la || "",
                                               root.linkObj.lb || "", root.linkObj.role || "",
                                               root.linkObj.style || 0, root.linkObj.relative || false, checked)
                }

                Button {
                    text: "Supprimer le lien"
                    Layout.fillWidth: true
                    palette.buttonText: theme.danger
                    onClicked: ctrl.deleteSelected()
                }
            }

            Item { Layout.preferredHeight: 16 }
        }
    }
}
