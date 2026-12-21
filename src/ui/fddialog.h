#pragma once
// Atelier pédagogique : Dépendances Fonctionnelles (DF), fermeture X+,
// clés candidates, couverture minimale et diagnostic 1FN / 2FN / 3FN / BCNF.

#include "../canvas/diagram.h"
#include "../core/fd.h"
#include "../core/merise.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace merise {

class FunctionalDependencyDialog : public QDialog
{
    Q_OBJECT
public:
    explicit FunctionalDependencyDialog(DiagramScene* scene = nullptr, QWidget* parent = nullptr)
        : QDialog(parent), m_scene(scene)
    {
        setWindowTitle(tr("Dépendances fonctionnelles & Normalisation (1FN → BCNF)"));
        resize(760, 620);

        auto* root = new QVBoxLayout(this);

        // Input box
        auto* inBox = new QGroupBox(tr("Relation et dépendances fonctionnelles"));
        auto* inLay = new QVBoxLayout(inBox);

        auto* form = new QFormLayout;
        m_attrsEdit = new QLineEdit(QStringLiteral("id_commande, id_produit, nom_produit, prix_unitaire, quantite"));
        m_attrsEdit->setPlaceholderText(tr("Ex. A, B, C, D, E"));
        form->addRow(tr("Attributs :"), m_attrsEdit);
        inLay->addLayout(form);

        inLay->addWidget(new QLabel(tr("Dépendances fonctionnelles (une par ligne, syntaxe : X, Y -> Z) :")));
        m_fdsEdit = new QPlainTextEdit(
            QStringLiteral("id_commande, id_produit -> quantite\n"
                           "id_produit -> nom_produit, prix_unitaire"));
        m_fdsEdit->setMinimumHeight(110);
        inLay->addWidget(m_fdsEdit);

        auto* btnRow = new QHBoxLayout;
        auto* btnImport = new QPushButton(tr("Importer l'entité sélectionnée"));
        btnImport->setEnabled(scene && !scene->selectedShapes().isEmpty());
        auto* btnAnalyze = new QPushButton(tr("Analyser la normalisation"));
        btnAnalyze->setDefault(true);
        btnRow->addWidget(btnImport);
        btnRow->addStretch();
        btnRow->addWidget(btnAnalyze);
        inLay->addLayout(btnRow);
        root->addWidget(inBox);

        // Closure calculator
        auto* clBox = new QGroupBox(tr("Calculer la fermeture transitive X+"));
        auto* clLay = new QHBoxLayout(clBox);
        m_seedEdit = new QLineEdit(QStringLiteral("id_produit"));
        auto* btnClosure = new QPushButton(tr("Calculer X+"));
        m_closureOut = new QLabel(tr("—"));
        m_closureOut->setWordWrap(true);
        clLay->addWidget(new QLabel(tr("X =")));
        clLay->addWidget(m_seedEdit, 1);
        clLay->addWidget(btnClosure);
        clLay->addWidget(m_closureOut, 2);
        root->addWidget(clBox);

        // Results
        auto* outBox = new QGroupBox(tr("Diagnostic pédagogique"));
        auto* outLay = new QVBoxLayout(outBox);
        m_resultView = new QPlainTextEdit;
        m_resultView->setReadOnly(true);
        outLay->addWidget(m_resultView, 1);
        root->addWidget(outBox, 1);

        auto* bb = new QDialogButtonBox(QDialogButtonBox::Close);
        connect(bb, &QDialogButtonBox::rejected, this, &QDialog::reject);
        root->addWidget(bb);

        connect(btnImport, &QPushButton::clicked, this, &FunctionalDependencyDialog::importSelectedEntity);
        connect(btnAnalyze, &QPushButton::clicked, this, &FunctionalDependencyDialog::runAnalysis);
        connect(btnClosure, &QPushButton::clicked, this, &FunctionalDependencyDialog::computeClosure);

        runAnalysis();
    }

private slots:
    void importSelectedEntity()
    {
        if (!m_scene) return;
        const auto sel = m_scene->selectedShapes();
        if (sel.isEmpty()) return;
        ShapeItem* s = sel.first();
        const auto attrs = effectiveAttributes(s);
        QStringList allNames, pkNames, nonPkNames;
        for (const auto& a : attrs) {
            allNames << a.name;
            if (a.primaryKey) pkNames << a.name;
            else nonPkNames << a.name;
        }
        m_attrsEdit->setText(allNames.join(QStringLiteral(", ")));
        if (!pkNames.isEmpty() && !nonPkNames.isEmpty()) {
            m_fdsEdit->setPlainText(pkNames.join(QStringLiteral(", "))
                                    + QStringLiteral(" -> ")
                                    + nonPkNames.join(QStringLiteral(", ")));
            m_seedEdit->setText(pkNames.join(QStringLiteral(", ")));
        }
        runAnalysis();
    }

    void computeClosure()
    {
        const auto fds = fd::parseFDText(m_fdsEdit->toPlainText().toStdString());
        const auto seed = fd::parseAttrList(m_seedEdit->text().toStdString());
        const auto cl = fd::closure(seed, fds);
        m_closureOut->setText(QString::fromStdString("{" + fd::formatSet(seed) + "}+ = {" + fd::formatSet(cl) + "}"));
    }

    void runAnalysis()
    {
        std::vector<std::string> parseErrs;
        const auto allAttrs = fd::parseAttrList(m_attrsEdit->text().toStdString());
        const auto fds = fd::parseFDText(m_fdsEdit->toPlainText().toStdString(), &parseErrs);
        const fd::Analysis an = fd::analyze(allAttrs, fds);

        QString out;
        if (!parseErrs.empty()) {
            out += tr("⚠ Erreurs de saisie :\n");
            for (const auto& e : parseErrs) out += QStringLiteral("  • ") + QString::fromStdString(e) + '\n';
            out += '\n';
        }

        out += tr("Forme normale atteinte : %1\n\n").arg(QString::fromStdString(an.highestForm));

        out += tr("Clés candidates minimales (%1) :\n").arg(int(an.candidateKeys.size()));
        for (const auto& k : an.candidateKeys) {
            out += QStringLiteral("  • { ") + QString::fromStdString(fd::formatSet(k)) + QStringLiteral(" }\n");
        }
        out += '\n';

        out += tr("Couverture minimale (%1 DF) :\n").arg(int(an.minimalCover.size()));
        for (const auto& f : an.minimalCover) {
            out += QStringLiteral("  • ") + QString::fromStdString(fd::formatFD(f)) + '\n';
        }
        out += '\n';

        if (an.violations.empty()) {
            out += tr("✓ Aucune violation détectée : la relation est bien en BCNF !\n");
        } else {
            out += tr("Violations détectées :\n");
            for (const auto& v : an.violations) {
                out += QStringLiteral("  • [%1] %2 — %3\n")
                    .arg(QString::fromStdString(v.normalForm),
                         QString::fromStdString(fd::formatFD(v.fd)),
                         QString::fromStdString(v.explanation));
            }
            out += tr("\nConseil pédagogique : décomposez la relation en créant une table distincte "
                      "pour chaque dépendance partielle (2FN) ou transitive (3FN).");
        }

        m_resultView->setPlainText(out);
        computeClosure();
    }

private:
    DiagramScene* m_scene = nullptr;
    QLineEdit* m_attrsEdit = nullptr;
    QPlainTextEdit* m_fdsEdit = nullptr;
    QLineEdit* m_seedEdit = nullptr;
    QLabel* m_closureOut = nullptr;
    QPlainTextEdit* m_resultView = nullptr;
};

} // namespace merise
