#pragma once
// Mode enseignant : créer, modifier, tester, ouvrir et enregistrer des paquets
// d'exercices (.mex.json) avec critères d'évaluation automatique et corrigé intégré.

#include "../canvas/diagram.h"
#include "exercisepackage.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace merise {

class TeacherDialog : public QDialog
{
    Q_OBJECT
public:
    explicit TeacherDialog(DiagramScene* scene = nullptr, QWidget* parent = nullptr)
        : QDialog(parent), m_scene(scene)
    {
        setWindowTitle(tr("Mode enseignant — Créer un exercice Merise (.mex.json)"));
        resize(720, 620);

        auto* root = new QVBoxLayout(this);

        auto* metaBox = new QGroupBox(tr("Présentation de l'exercice"));
        auto* metaForm = new QFormLayout(metaBox);
        m_title = new QLineEdit;
        m_title->setPlaceholderText(tr("Ex. Gestion d'une clinique vétérinaire"));
        m_difficulty = new QComboBox;
        m_difficulty->addItems({tr("Débutant"), tr("Intermédiaire"), tr("Avancé")});
        m_statement = new QPlainTextEdit;
        m_statement->setMinimumHeight(100);
        m_statement->setPlaceholderText(tr("Rédigez l'énoncé et les règles de gestion…"));
        m_hints = new QPlainTextEdit;
        m_hints->setMaximumHeight(90);
        m_hints->setPlaceholderText(tr("Un indice par ligne (affichés à la demande par l'étudiant)…"));
        metaForm->addRow(tr("Titre :"), m_title);
        metaForm->addRow(tr("Niveau :"), m_difficulty);
        metaForm->addRow(tr("Énoncé :"), m_statement);
        metaForm->addRow(tr("Indices :"), m_hints);
        root->addWidget(metaBox);

        auto* critBox = new QGroupBox(tr("Critères de correction automatique"));
        auto* critForm = new QFormLayout(critBox);
        m_expectedEnts = new QLineEdit;
        m_expectedEnts->setPlaceholderText(tr("Ex. ANIMAL, PROPRIETAIRE, CONSULTATION"));
        m_minAssocs = new QSpinBox;
        m_minAssocs->setRange(0, 50);
        m_minAssocs->setValue(2);
        m_reqInh = new QCheckBox(tr("Exiger au moins un héritage (XT / X / T)"));
        m_reqRef = new QCheckBox(tr("Exiger au moins une association réflexive"));
        m_reqTer = new QCheckBox(tr("Exiger au moins une association ternaire"));
        m_reqRel = new QCheckBox(tr("Exiger au moins un identifiant relatif (1,1)"));
        critForm->addRow(tr("Entités attendues (séparées par virgule) :"), m_expectedEnts);
        critForm->addRow(tr("Associations minimales :"), m_minAssocs);
        critForm->addRow(m_reqInh);
        critForm->addRow(m_reqRef);
        critForm->addRow(m_reqTer);
        critForm->addRow(m_reqRel);
        root->addWidget(critBox);

        auto* refBox = new QGroupBox(tr("Corrigé intégré (optionnel)"));
        auto* refLay = new QHBoxLayout(refBox);
        m_refStatus = new QLabel(tr("Aucun corrigé capturé."));
        auto* btnCapture = new QPushButton(tr("Capturer le schéma actif comme corrigé"));
        btnCapture->setEnabled(m_scene != nullptr && !m_scene->allShapes().isEmpty());
        auto* btnClearRef = new QPushButton(tr("Retirer"));
        refLay->addWidget(m_refStatus, 1);
        refLay->addWidget(btnCapture);
        refLay->addWidget(btnClearRef);
        root->addWidget(refBox);

        auto* actRow = new QHBoxLayout;
        auto* btnOpen = new QPushButton(tr("Ouvrir (.mex.json)…"));
        auto* btnTest = new QPushButton(tr("Tester sur le schéma actif"));
        btnTest->setEnabled(m_scene != nullptr);
        auto* btnSave = new QPushButton(tr("Enregistrer (.mex.json)…"));
        btnSave->setDefault(true);
        actRow->addWidget(btnOpen);
        actRow->addWidget(btnTest);
        actRow->addStretch();
        actRow->addWidget(btnSave);
        root->addLayout(actRow);

        auto* bb = new QDialogButtonBox(QDialogButtonBox::Close);
        connect(bb, &QDialogButtonBox::rejected, this, &QDialog::reject);
        root->addWidget(bb);

        connect(btnCapture, &QPushButton::clicked, this, [this] {
            if (!m_scene) return;
            m_referenceJson = m_scene->toJson();
            const int nEnt = shapesOf(m_scene, Kind::Entity).size();
            m_refStatus->setText(tr("Corrigé capturé (%1 entité(s), %2 liaison(s)).")
                                     .arg(nEnt).arg(m_scene->allLinks().size()));
            // Pre-fill expected entities if empty
            if (m_expectedEnts->text().trimmed().isEmpty()) {
                QStringList names;
                for (ShapeItem* e : shapesOf(m_scene, Kind::Entity)) names << e->title();
                m_expectedEnts->setText(names.join(QStringLiteral(", ")));
            }
        });
        connect(btnClearRef, &QPushButton::clicked, this, [this] {
            m_referenceJson = QJsonObject();
            m_refStatus->setText(tr("Aucun corrigé capturé."));
        });
        connect(btnOpen, &QPushButton::clicked, this, &TeacherDialog::openPackage);
        connect(btnSave, &QPushButton::clicked, this, &TeacherDialog::savePackage);
        connect(btnTest, &QPushButton::clicked, this, &TeacherDialog::testOnScene);
    }

private slots:
    void openPackage()
    {
        const QString p = QFileDialog::getOpenFileName(this, tr("Ouvrir un exercice"), QString(),
                                                       tr("Exercice Merise (*.mex.json);;JSON (*.json)"));
        if (p.isEmpty()) return;
        bool ok = false;
        const ExercisePackage pkg = ExercisePackage::loadFromFile(p, &ok);
        if (!ok) {
            QMessageBox::warning(this, tr("Fichier invalide"), tr("Impossible de lire cet exercice."));
            return;
        }
        m_title->setText(QString::fromStdString(pkg.exercise.title));
        m_difficulty->setCurrentText(QString::fromStdString(pkg.exercise.difficulty));
        m_statement->setPlainText(QString::fromStdString(pkg.exercise.statement));
        QStringList hints;
        for (const auto& h : pkg.exercise.hints) hints << QString::fromStdString(h);
        m_hints->setPlainText(hints.join('\n'));
        QStringList ents;
        for (const auto& e : pkg.exercise.expectedEntities) ents << QString::fromStdString(e);
        m_expectedEnts->setText(ents.join(QStringLiteral(", ")));
        m_minAssocs->setValue(pkg.exercise.minAssociations);
        m_reqInh->setChecked(pkg.exercise.requireInheritance);
        m_reqRef->setChecked(pkg.exercise.requireReflexive);
        m_reqTer->setChecked(pkg.exercise.requireTernary);
        m_reqRel->setChecked(pkg.exercise.requireRelativeId);
        m_referenceJson = pkg.referenceDiagram;
        m_refStatus->setText(m_referenceJson.isEmpty()
            ? tr("Aucun corrigé capturé.")
            : tr("Corrigé intégré chargé."));
    }

    void savePackage()
    {
        if (m_title->text().trimmed().isEmpty()) {
            QMessageBox::warning(this, tr("Titre requis"), tr("Veuillez saisir un titre pour l'exercice."));
            return;
        }
        QString p = QFileDialog::getSaveFileName(this, tr("Enregistrer l'exercice"), QString(),
                                                 tr("Exercice Merise (*.mex.json)"));
        if (p.isEmpty()) return;
        if (!p.endsWith(QStringLiteral(".mex.json"), Qt::CaseInsensitive)) p += QStringLiteral(".mex.json");
        if (!buildPackage().saveToFile(p)) {
            QMessageBox::warning(this, tr("Erreur"), tr("Échec de l'enregistrement."));
            return;
        }
        QMessageBox::information(this, tr("Exercice enregistré"),
            tr("Le paquet d'exercice a été enregistré dans :\n%1").arg(p));
    }

    void testOnScene()
    {
        if (!m_scene) return;
        const ExercisePackage pkg = buildPackage();
        const learn::EvaluationResult ev = learn::evaluateExercise(pkg.exercise, computeModelStats(m_scene));
        QString msg = tr("Score obtenu : %1 % (%2 / %3 critères)\n\n")
                          .arg(ev.percent()).arg(ev.passed).arg(ev.total);
        for (const auto& s : ev.okItems) msg += QStringLiteral("[OK] ") + QString::fromStdString(s) + '\n';
        for (const auto& s : ev.missingItems) msg += QStringLiteral("[A CORRIGER] ") + QString::fromStdString(s) + '\n';
        QMessageBox::information(this, tr("Test d'évaluation"), msg);
    }

private:
    ExercisePackage buildPackage() const
    {
        ExercisePackage pkg;
        pkg.exercise.id = "custom";
        pkg.exercise.title = m_title->text().trimmed().toStdString();
        pkg.exercise.difficulty = m_difficulty->currentText().toStdString();
        pkg.exercise.statement = m_statement->toPlainText().trimmed().toStdString();
        for (const QString& line : m_hints->toPlainText().split('\n')) {
            if (!line.trimmed().isEmpty()) pkg.exercise.hints.push_back(line.trimmed().toStdString());
        }
        for (const QString& tok : m_expectedEnts->text().split(',')) {
            if (!tok.trimmed().isEmpty()) pkg.exercise.expectedEntities.push_back(tok.trimmed().toStdString());
        }
        pkg.exercise.minAssociations = m_minAssocs->value();
        pkg.exercise.requireInheritance = m_reqInh->isChecked();
        pkg.exercise.requireReflexive = m_reqRef->isChecked();
        pkg.exercise.requireTernary = m_reqTer->isChecked();
        pkg.exercise.requireRelativeId = m_reqRel->isChecked();
        pkg.referenceDiagram = m_referenceJson;
        return pkg;
    }

    DiagramScene* m_scene = nullptr;
    QLineEdit* m_title = nullptr;
    QComboBox* m_difficulty = nullptr;
    QPlainTextEdit* m_statement = nullptr;
    QPlainTextEdit* m_hints = nullptr;
    QLineEdit* m_expectedEnts = nullptr;
    QSpinBox* m_minAssocs = nullptr;
    QCheckBox* m_reqInh = nullptr;
    QCheckBox* m_reqRef = nullptr;
    QCheckBox* m_reqTer = nullptr;
    QCheckBox* m_reqRel = nullptr;
    QLabel* m_refStatus = nullptr;
    QJsonObject m_referenceJson;
};

} // namespace merise
