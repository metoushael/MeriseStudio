#pragma once
// Centre d'apprentissage Merise :
//   - Onglet 1 : Leçons progressives (avec chargement d'exemple dans l'éditeur)
//   - Onglet 2 : Exercices corrigés (avec indices, évaluation automatique et import .mex.json)
//   - Onglet 3 : Quiz interactif (explications immédiates et score)
//   - Onglet 4 : Tutoriel guidé (6 étapes)
//   - Onglet 5 : Glossaire Merise / SQL avec recherche instantanée
// Interface sobre sans emojis ni caractères décoratifs.

#include "../canvas/diagram.h"
#include "../core/learning.h"
#include "../core/merise.h"
#include "exercisepackage.h"

#include <QButtonGroup>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QWidget>

namespace merise {

class LearnDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LearnDialog(DiagramScene* scene = nullptr, int initialTab = 0, QWidget* parent = nullptr)
        : QDialog(parent), m_scene(scene)
    {
        setWindowTitle(tr("Centre d'apprentissage Merise Studio"));
        resize(880, 620);

        m_lessons = learn::builtinLessons();
        for (const auto& ex : learn::builtinExercises()) {
            ExercisePackage pkg;
            pkg.exercise = ex;
            m_exercises.push_back(pkg);
        }
        m_quiz = learn::builtinQuiz();
        m_glossary = learn::builtinGlossary();
        m_tutorial = learn::builtinTutorial();

        auto* root = new QVBoxLayout(this);
        m_tabs = new QTabWidget;
        m_tabs->addTab(buildLessonsTab(), tr("Leçons"));
        m_tabs->addTab(buildExercisesTab(), tr("Exercices corrigés"));
        m_tabs->addTab(buildQuizTab(), tr("Quiz"));
        m_tabs->addTab(buildTutorialTab(), tr("Tutoriel guidé"));
        m_tabs->addTab(buildGlossaryTab(), tr("Glossaire"));
        m_tabs->setCurrentIndex(qBound(0, initialTab, m_tabs->count() - 1));
        root->addWidget(m_tabs, 1);

        auto* bb = new QDialogButtonBox(QDialogButtonBox::Close);
        connect(bb, &QDialogButtonBox::rejected, this, &QDialog::reject);
        root->addWidget(bb);
    }

    void openExternalExerciseFile()
    {
        const QString p = QFileDialog::getOpenFileName(this, tr("Ouvrir un exercice enseignant"), QString(),
                                                       tr("Exercice Merise (*.mex.json);;JSON (*.json)"));
        if (p.isEmpty()) return;
        loadExercisePackageFile(p);
    }

    void loadExercisePackageFile(const QString& path)
    {
        bool ok = false;
        const ExercisePackage pkg = ExercisePackage::loadFromFile(path, &ok);
        if (!ok) {
            QMessageBox::warning(this, tr("Fichier invalide"), tr("Impossible de charger ce paquet d'exercice."));
            return;
        }
        m_exercises.push_back(pkg);
        m_exoList->addItem(QString::fromStdString("[Enseignant] " + pkg.exercise.title));
        m_exoList->setCurrentRow(m_exoList->count() - 1);
        m_tabs->setCurrentIndex(1);
    }

signals:
    void modelLoaded();

private:
    DiagramScene* m_scene = nullptr;
    QTabWidget* m_tabs = nullptr;

    // Lessons
    std::vector<learn::Lesson> m_lessons;
    QListWidget* m_lessonList = nullptr;
    QLabel* m_lessonTitle = nullptr;
    QPlainTextEdit* m_lessonBody = nullptr;
    QPushButton* m_btnLoadLessonExample = nullptr;

    // Exercises
    std::vector<ExercisePackage> m_exercises;
    QListWidget* m_exoList = nullptr;
    QLabel* m_exoTitle = nullptr;
    QPlainTextEdit* m_exoStatement = nullptr;
    QPlainTextEdit* m_exoFeedback = nullptr;
    QPushButton* m_btnLoadSolution = nullptr;
    int m_hintIndex = 0;

    // Quiz
    std::vector<learn::QuizQuestion> m_quiz;
    int m_quizIdx = 0;
    int m_quizScore = 0;
    bool m_quizAnswered = false;
    QProgressBar* m_quizProgress = nullptr;
    QLabel* m_quizPrompt = nullptr;
    QButtonGroup* m_quizGroup = nullptr;
    QList<QRadioButton*> m_quizChoices;
    QLabel* m_quizExplain = nullptr;
    QPushButton* m_btnQuizAction = nullptr;
    QPushButton* m_btnQuizReset = nullptr;

    // Tutorial
    std::vector<learn::TutorialStep> m_tutorial;
    int m_tutIdx = 0;
    QProgressBar* m_tutProgress = nullptr;
    QLabel* m_tutTitle = nullptr;
    QLabel* m_tutBody = nullptr;
    QLabel* m_tutTip = nullptr;
    QPushButton* m_btnTutPrev = nullptr;
    QPushButton* m_btnTutNext = nullptr;

    // Glossary
    std::vector<learn::GlossaryEntry> m_glossary;
    QLineEdit* m_glossSearch = nullptr;
    QTableWidget* m_glossTable = nullptr;

    void applyExampleById(const std::string& exampleId, const QJsonObject& embedded)
    {
        if (!m_scene) return;
        if (!embedded.isEmpty()) {
            const QJsonObject before = m_scene->toJson();
            m_scene->fromJson(embedded);
            m_scene->commit(tr("Charger le corrigé de l'exercice"), before);
            emit modelLoaded();
        } else if (exampleId == "simple") {
            loadExample(m_scene);
            emit modelLoaded();
        } else if (exampleId == "complete") {
            loadCompleteExample(m_scene);
            emit modelLoaded();
        }
    }

    QWidget* buildLessonsTab()
    {
        auto* split = new QSplitter;
        m_lessonList = new QListWidget;
        for (const auto& l : m_lessons) {
            m_lessonList->addItem(QString::fromStdString(l.title));
        }
        split->addWidget(m_lessonList);

        auto* right = new QWidget;
        auto* rLay = new QVBoxLayout(right);
        m_lessonTitle = new QLabel;
        m_lessonTitle->setWordWrap(true);
        m_lessonTitle->setStyleSheet(QStringLiteral("font-weight:700; font-size:15px;"));
        m_lessonBody = new QPlainTextEdit;
        m_lessonBody->setReadOnly(true);
        m_btnLoadLessonExample = new QPushButton(tr("Charger l'exemple dans l'éditeur"));
        rLay->addWidget(m_lessonTitle);
        rLay->addWidget(m_lessonBody, 1);
        rLay->addWidget(m_btnLoadLessonExample, 0, Qt::AlignRight);
        split->addWidget(right);
        split->setStretchFactor(0, 1);
        split->setStretchFactor(1, 2);

        connect(m_lessonList, &QListWidget::currentRowChanged, this, [this](int row) {
            if (row < 0 || row >= int(m_lessons.size())) return;
            const auto& l = m_lessons[size_t(row)];
            m_lessonTitle->setText(QString::fromStdString(l.title + " [" + l.level + "]"));
            m_lessonBody->setPlainText(QString::fromStdString(l.summary + "\n\n" + l.body));
            m_btnLoadLessonExample->setEnabled(m_scene != nullptr && !l.exampleId.empty());
        });
        connect(m_btnLoadLessonExample, &QPushButton::clicked, this, [this] {
            const int row = m_lessonList->currentRow();
            if (row < 0 || row >= int(m_lessons.size())) return;
            applyExampleById(m_lessons[size_t(row)].exampleId, QJsonObject());
            accept();
        });
        m_lessonList->setCurrentRow(0);
        return split;
    }

    QWidget* buildExercisesTab()
    {
        auto* split = new QSplitter;
        auto* left = new QWidget;
        auto* lLay = new QVBoxLayout(left);
        lLay->setContentsMargins(0, 0, 0, 0);
        m_exoList = new QListWidget;
        for (const auto& pkg : m_exercises) {
            m_exoList->addItem(QString::fromStdString(pkg.exercise.title));
        }
        auto* btnImport = new QPushButton(tr("Ouvrir un exercice (.mex.json)…"));
        lLay->addWidget(m_exoList, 1);
        lLay->addWidget(btnImport);
        split->addWidget(left);

        auto* right = new QWidget;
        auto* rLay = new QVBoxLayout(right);
        m_exoTitle = new QLabel;
        m_exoTitle->setStyleSheet(QStringLiteral("font-weight:700; font-size:15px;"));
        m_exoStatement = new QPlainTextEdit;
        m_exoStatement->setReadOnly(true);
        m_exoFeedback = new QPlainTextEdit;
        m_exoFeedback->setReadOnly(true);
        m_exoFeedback->setPlaceholderText(tr("Les indices et le résultat de votre vérification s'afficheront ici."));

        auto* btnRow = new QHBoxLayout;
        auto* btnHint = new QPushButton(tr("Indice suivant"));
        auto* btnCheck = new QPushButton(tr("Vérifier mon schéma"));
        btnCheck->setEnabled(m_scene != nullptr);
        m_btnLoadSolution = new QPushButton(tr("Charger le corrigé"));
        btnRow->addWidget(btnHint);
        btnRow->addStretch();
        btnRow->addWidget(btnCheck);
        btnRow->addWidget(m_btnLoadSolution);

        rLay->addWidget(m_exoTitle);
        rLay->addWidget(m_exoStatement, 1);
        rLay->addLayout(btnRow);
        rLay->addWidget(m_exoFeedback, 1);
        split->addWidget(right);
        split->setStretchFactor(0, 1);
        split->setStretchFactor(1, 2);

        connect(m_exoList, &QListWidget::currentRowChanged, this, [this](int row) {
            if (row < 0 || row >= int(m_exercises.size())) return;
            const auto& pkg = m_exercises[size_t(row)];
            m_hintIndex = 0;
            m_exoTitle->setText(QString::fromStdString(pkg.exercise.title + " [" + pkg.exercise.difficulty + "]"));
            m_exoStatement->setPlainText(QString::fromStdString(pkg.exercise.statement));
            m_exoFeedback->clear();
            m_btnLoadSolution->setEnabled(m_scene != nullptr
                && (!pkg.exercise.solutionExampleId.empty() || !pkg.referenceDiagram.isEmpty()));
        });
        connect(btnImport, &QPushButton::clicked, this, &LearnDialog::openExternalExerciseFile);
        connect(btnHint, &QPushButton::clicked, this, [this] {
            const int row = m_exoList->currentRow();
            if (row < 0 || row >= int(m_exercises.size())) return;
            const auto& hints = m_exercises[size_t(row)].exercise.hints;
            if (hints.empty()) {
                m_exoFeedback->setPlainText(tr("Aucun indice défini pour cet exercice."));
                return;
            }
            if (m_hintIndex < int(hints.size())) ++m_hintIndex;
            QString txt;
            for (int i = 0; i < m_hintIndex; ++i) {
                txt += tr("Indice %1 : %2\n").arg(i + 1).arg(QString::fromStdString(hints[size_t(i)]));
            }
            m_exoFeedback->setPlainText(txt);
        });
        connect(btnCheck, &QPushButton::clicked, this, [this] {
            const int row = m_exoList->currentRow();
            if (!m_scene || row < 0 || row >= int(m_exercises.size())) return;
            const auto ev = learn::evaluateExercise(m_exercises[size_t(row)].exercise, computeModelStats(m_scene));
            QString txt = tr("Score : %1 % (%2 / %3 critères validés)\n\n")
                              .arg(ev.percent()).arg(ev.passed).arg(ev.total);
            for (const auto& s : ev.okItems) txt += QStringLiteral("[OK] ") + QString::fromStdString(s) + '\n';
            for (const auto& s : ev.missingItems) txt += QStringLiteral("[A CORRIGER] ") + QString::fromStdString(s) + '\n';
            m_exoFeedback->setPlainText(txt);
        });
        connect(m_btnLoadSolution, &QPushButton::clicked, this, [this] {
            const int row = m_exoList->currentRow();
            if (row < 0 || row >= int(m_exercises.size())) return;
            const auto& pkg = m_exercises[size_t(row)];
            applyExampleById(pkg.exercise.solutionExampleId, pkg.referenceDiagram);
            accept();
        });
        m_exoList->setCurrentRow(0);
        return split;
    }

    QWidget* buildQuizTab()
    {
        auto* w = new QWidget;
        auto* lay = new QVBoxLayout(w);
        lay->setSpacing(10);

        m_quizProgress = new QProgressBar;
        m_quizProgress->setRange(0, int(m_quiz.size()));
        lay->addWidget(m_quizProgress);

        m_quizPrompt = new QLabel;
        m_quizPrompt->setWordWrap(true);
        m_quizPrompt->setStyleSheet(QStringLiteral("font-weight:700; font-size:15px;"));
        lay->addWidget(m_quizPrompt);

        m_quizGroup = new QButtonGroup(w);
        for (int i = 0; i < 4; ++i) {
            auto* rb = new QRadioButton;
            m_quizGroup->addButton(rb, i);
            m_quizChoices.append(rb);
            lay->addWidget(rb);
        }

        m_quizExplain = new QLabel;
        m_quizExplain->setWordWrap(true);
        lay->addWidget(m_quizExplain);

        auto* btnRow = new QHBoxLayout;
        m_btnQuizReset = new QPushButton(tr("Recommencer"));
        m_btnQuizAction = new QPushButton(tr("Valider la réponse"));
        btnRow->addWidget(m_btnQuizReset);
        btnRow->addStretch();
        btnRow->addWidget(m_btnQuizAction);
        lay->addLayout(btnRow);
        lay->addStretch();

        connect(m_btnQuizAction, &QPushButton::clicked, this, &LearnDialog::onQuizAction);
        connect(m_btnQuizReset, &QPushButton::clicked, this, &LearnDialog::resetQuiz);

        resetQuiz();
        return w;
    }

    void resetQuiz()
    {
        m_quizIdx = 0;
        m_quizScore = 0;
        m_quizAnswered = false;
        showQuizQuestion();
    }

    void showQuizQuestion()
    {
        m_quizProgress->setValue(m_quizIdx);
        if (m_quizIdx >= int(m_quiz.size())) {
            m_quizPrompt->setText(tr("Quiz terminé ! Score final : %1 / %2")
                                      .arg(m_quizScore).arg(int(m_quiz.size())));
            for (auto* rb : m_quizChoices) rb->setVisible(false);
            m_quizExplain->setText(m_quizScore >= int(m_quiz.size()) * 3 / 4
                ? tr("Très bon résultat : vous maîtrisez les bases essentielles de Merise.")
                : tr("Relisez les leçons correspondantes puis retentez le quiz pour progresser."));
            m_btnQuizAction->setEnabled(false);
            return;
        }
        const auto& q = m_quiz[size_t(m_quizIdx)];
        m_quizPrompt->setText(tr("Question %1 / %2 : %3")
                                  .arg(m_quizIdx + 1).arg(int(m_quiz.size()))
                                  .arg(QString::fromStdString(q.prompt)));
        m_quizGroup->setExclusive(false);
        for (int i = 0; i < m_quizChoices.size(); ++i) {
            m_quizChoices[i]->setVisible(i < int(q.choices.size()));
            m_quizChoices[i]->setChecked(false);
            if (i < int(q.choices.size())) {
                m_quizChoices[i]->setText(QString::fromStdString(q.choices[size_t(i)]));
            }
        }
        m_quizGroup->setExclusive(true);
        m_quizExplain->clear();
        m_quizAnswered = false;
        m_btnQuizAction->setEnabled(true);
        m_btnQuizAction->setText(tr("Valider la réponse"));
    }

    void onQuizAction()
    {
        if (m_quizIdx >= int(m_quiz.size())) return;
        if (!m_quizAnswered) {
            const int chosen = m_quizGroup->checkedId();
            if (chosen < 0) {
                QMessageBox::information(this, tr("Quiz"), tr("Sélectionnez une réponse avant de valider."));
                return;
            }
            const auto& q = m_quiz[size_t(m_quizIdx)];
            const bool right = (chosen == q.correctIndex);
            if (right) ++m_quizScore;
            m_quizExplain->setText((right ? tr("Correct. ") : tr("Incorrect. "))
                                   + QString::fromStdString(q.explanation));
            m_quizAnswered = true;
            m_btnQuizAction->setText(m_quizIdx + 1 < int(m_quiz.size())
                ? tr("Question suivante")
                : tr("Voir le score final"));
        } else {
            ++m_quizIdx;
            showQuizQuestion();
        }
    }

    QWidget* buildTutorialTab()
    {
        auto* w = new QWidget;
        auto* lay = new QVBoxLayout(w);
        lay->setSpacing(12);

        m_tutProgress = new QProgressBar;
        m_tutProgress->setRange(1, int(m_tutorial.size()));
        lay->addWidget(m_tutProgress);

        m_tutTitle = new QLabel;
        m_tutTitle->setStyleSheet(QStringLiteral("font-weight:700; font-size:16px;"));
        m_tutBody = new QLabel;
        m_tutBody->setWordWrap(true);
        m_tutTip = new QLabel;
        m_tutTip->setWordWrap(true);
        m_tutTip->setStyleSheet(QStringLiteral("font-style:italic;"));

        lay->addWidget(m_tutTitle);
        lay->addWidget(m_tutBody);
        lay->addWidget(m_tutTip);
        lay->addStretch();

        auto* nav = new QHBoxLayout;
        m_btnTutPrev = new QPushButton(tr("Précédent"));
        m_btnTutNext = new QPushButton(tr("Suivant"));
        nav->addWidget(m_btnTutPrev);
        nav->addStretch();
        nav->addWidget(m_btnTutNext);
        lay->addLayout(nav);

        connect(m_btnTutPrev, &QPushButton::clicked, this, [this] {
            if (m_tutIdx > 0) { --m_tutIdx; showTutorialStep(); }
        });
        connect(m_btnTutNext, &QPushButton::clicked, this, [this] {
            if (m_tutIdx + 1 < int(m_tutorial.size())) { ++m_tutIdx; showTutorialStep(); }
            else accept();
        });
        showTutorialStep();
        return w;
    }

    void showTutorialStep()
    {
        const auto& st = m_tutorial[size_t(m_tutIdx)];
        m_tutProgress->setValue(m_tutIdx + 1);
        m_tutTitle->setText(QString::fromStdString(st.title));
        m_tutBody->setText(QString::fromStdString(st.instruction));
        m_tutTip->setText(tr("Astuce : ") + QString::fromStdString(st.tip));
        m_btnTutPrev->setEnabled(m_tutIdx > 0);
        m_btnTutNext->setText(m_tutIdx + 1 < int(m_tutorial.size()) ? tr("Suivant") : tr("Terminer"));
    }

    QWidget* buildGlossaryTab()
    {
        auto* w = new QWidget;
        auto* lay = new QVBoxLayout(w);
        m_glossSearch = new QLineEdit;
        m_glossSearch->setPlaceholderText(tr("Rechercher un terme (ex. CIF, cardinalité, 3FN, FK)…"));
        lay->addWidget(m_glossSearch);

        m_glossTable = new QTableWidget(0, 3);
        m_glossTable->setHorizontalHeaderLabels({tr("Terme"), tr("Catégorie"), tr("Définition")});
        m_glossTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        m_glossTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        m_glossTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
        m_glossTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_glossTable->verticalHeader()->setVisible(false);
        m_glossTable->setWordWrap(true);
        lay->addWidget(m_glossTable, 1);

        connect(m_glossSearch, &QLineEdit::textChanged, this, &LearnDialog::filterGlossary);
        filterGlossary(QString());
        return w;
    }

    void filterGlossary(const QString& query)
    {
        const QString needle = query.trimmed().toLower();
        m_glossTable->setRowCount(0);
        for (const auto& g : m_glossary) {
            const QString term = QString::fromStdString(g.term);
            const QString cat = QString::fromStdString(g.category);
            const QString def = QString::fromStdString(g.definition);
            if (!needle.isEmpty() && !term.toLower().contains(needle)
                && !cat.toLower().contains(needle) && !def.toLower().contains(needle)) {
                continue;
            }
            const int r = m_glossTable->rowCount();
            m_glossTable->insertRow(r);
            m_glossTable->setItem(r, 0, new QTableWidgetItem(term));
            m_glossTable->setItem(r, 1, new QTableWidgetItem(cat));
            m_glossTable->setItem(r, 2, new QTableWidgetItem(def));
        }
        m_glossTable->resizeRowsToContents();
    }
};

} // namespace merise
