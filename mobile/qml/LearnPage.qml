import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"

Item {
    id: root
    property QtObject theme
    property int subTab: 0
    property int quizIdx: 0
    property int quizChoice: -1
    property int quizScore: 0
    signal openCanvasRequested()

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 10
            spacing: 6
            Repeater {
                model: ["Cours", "Exercices", "Quiz", "Glossaire"]
                delegate: Rectangle {
                    required property int index
                    required property string modelData
                    Layout.fillWidth: true
                    height: 38
                    radius: 19
                    color: root.subTab === index ? theme.accent : theme.surfaceAlt
                    border.color: root.subTab === index ? theme.accent : theme.border
                    border.width: 1
                    Text {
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

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: root.subTab

            // 0: COURS
            ScrollView {
                clip: true
                contentWidth: availableWidth
                ColumnLayout {
                    width: parent.width
                    spacing: 10
                    Repeater {
                        model: ctrl.lessons
                        delegate: SectionCard {
                            required property var modelData
                            theme: root.theme
                            Layout.fillWidth: true
                            Layout.leftMargin: 12
                            Layout.rightMargin: 12
                            title: modelData.title + " (" + modelData.level + ")"
                            Text {
                                text: modelData.summary
                                color: theme.accent
                                font.pixelSize: 12
                                font.bold: true
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }
                            Text {
                                text: modelData.body
                                color: theme.textPrimary
                                font.pixelSize: 13
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }
                        }
                    }
                    Item { Layout.preferredHeight: 16 }
                }
            }

            // 1: EXERCICES
            ScrollView {
                clip: true
                contentWidth: availableWidth
                ColumnLayout {
                    width: parent.width
                    spacing: 10
                    Repeater {
                        model: ctrl.exercises
                        delegate: SectionCard {
                            required property var modelData
                            theme: root.theme
                            Layout.fillWidth: true
                            Layout.leftMargin: 12
                            Layout.rightMargin: 12
                            title: modelData.title + " [" + modelData.difficulty + "]"

                            // Progress bar
                            Rectangle {
                                Layout.fillWidth: true
                                height: 10
                                radius: 5
                                color: theme.surfaceAlt
                                Rectangle {
                                    width: parent.width * (modelData.percent / 100.0)
                                    height: parent.height
                                    radius: 5
                                    color: modelData.percent === 100 ? theme.emerald : theme.accent
                                }
                            }
                            Text {
                                text: "Progression sur le schéma actuel : " + modelData.percent + "% (" + modelData.passed + "/" + modelData.total + ")"
                                color: modelData.percent === 100 ? theme.emerald : theme.textSecondary
                                font.pixelSize: 12
                                font.bold: true
                            }
                            Text {
                                text: modelData.statement
                                color: theme.textPrimary
                                font.pixelSize: 13
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }
                            Text {
                                visible: modelData.missingItems.length > 0
                                text: "Manquant : " + modelData.missingItems.join(" ; ")
                                color: theme.amber
                                font.pixelSize: 12
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }
                            Button {
                                visible: modelData.solutionExampleId.length > 0
                                text: "Charger la solution exemple"
                                Layout.fillWidth: true
                                onClicked: {
                                    if (modelData.solutionExampleId === "complete") ctrl.loadExampleComplete()
                                    else ctrl.loadExampleSimple()
                                    root.openCanvasRequested()
                                }
                            }
                        }
                    }
                    Item { Layout.preferredHeight: 16 }
                }
            }

            // 2: QUIZ
            ScrollView {
                clip: true
                contentWidth: availableWidth
                ColumnLayout {
                    width: parent.width
                    spacing: 10
                    SectionCard {
                        id: quizCard
                        theme: root.theme
                        Layout.fillWidth: true
                        Layout.margins: 12
                        readonly property var qs: ctrl.quizQuestions
                        readonly property var cur: qs.length > 0 ? qs[root.quizIdx % qs.length] : null
                        title: cur ? ("Question " + (root.quizIdx + 1) + " / " + qs.length + "  |  Score : " + root.quizScore) : "Quiz"

                        Text {
                            text: quizCard.cur ? quizCard.cur.prompt : ""
                            color: theme.textPrimary
                            font.pixelSize: 14
                            font.bold: true
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        Repeater {
                            model: quizCard.cur ? quizCard.cur.choices : []
                            delegate: Rectangle {
                                required property int index
                                required property string modelData
                                readonly property var qObj: ctrl.quizQuestions[root.quizIdx % ctrl.quizQuestions.length]
                                readonly property bool answered: root.quizChoice >= 0
                                readonly property bool isRight: index === qObj.correctIndex
                                readonly property bool isPicked: index === root.quizChoice

                                Layout.fillWidth: true
                                implicitHeight: chLbl.implicitHeight + 22
                                radius: 10
                                color: !answered ? theme.surfaceAlt
                                     : (isRight ? theme.emeraldSoft : (isPicked ? theme.dangerSoft : theme.surfaceAlt))
                                border.color: !answered ? theme.border
                                            : (isRight ? theme.emerald : (isPicked ? theme.danger : theme.border))
                                border.width: 1.2

                                Text {
                                    id: chLbl
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    text: modelData
                                    color: theme.textPrimary
                                    font.pixelSize: 13
                                    wrapMode: Text.WordWrap
                                    verticalAlignment: Text.AlignVCenter
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    enabled: !answered
                                    onClicked: {
                                        root.quizChoice = index
                                        if (index === qObj.correctIndex) root.quizScore++
                                    }
                                }
                            }
                        }

                        Text {
                            visible: root.quizChoice >= 0 && quizCard.cur
                            text: quizCard.cur ? quizCard.cur.explanation : ""
                            color: theme.textSecondary
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            Button {
                                text: "Suivante"
                                highlighted: true
                                Layout.fillWidth: true
                                enabled: root.quizChoice >= 0
                                onClicked: {
                                    if (root.quizIdx + 1 >= ctrl.quizQuestions.length) {
                                        root.quizIdx = 0
                                        root.quizScore = 0
                                    } else {
                                        root.quizIdx++
                                    }
                                    root.quizChoice = -1
                                }
                            }
                            Button {
                                text: "Recommencer"
                                onClicked: { root.quizIdx = 0; root.quizScore = 0; root.quizChoice = -1 }
                            }
                        }
                    }
                }
            }

            // 3: GLOSSAIRE
            ScrollView {
                clip: true
                contentWidth: availableWidth
                ColumnLayout {
                    width: parent.width
                    spacing: 8
                    Repeater {
                        model: ctrl.glossary
                        delegate: SectionCard {
                            required property var modelData
                            theme: root.theme
                            Layout.fillWidth: true
                            Layout.leftMargin: 12
                            Layout.rightMargin: 12
                            title: modelData.term + " (" + modelData.category + ")"
                            Text {
                                text: modelData.definition
                                color: theme.textPrimary
                                font.pixelSize: 13
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }
                        }
                    }
                    Item { Layout.preferredHeight: 16 }
                }
            }
        }
    }
}
