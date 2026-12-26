#pragma once

#include "../canvas/diagram.h"
#include "../core/icons.h"
#include "../core/settings.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QTableWidget>
#include <QToolButton>
#include <QUndoView>
#include <QVBoxLayout>
#include <QWidget>

namespace merise {

// ---------------------------------------------------------------- PropertiesPanel
class PropertiesPanel : public QWidget
{
    Q_OBJECT
public:
    explicit PropertiesPanel(QWidget* parent = nullptr)
        : QWidget(parent)
    {
        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(6, 6, 6, 6);
        m_stack = new QStackedWidget;
        root->addWidget(m_stack);

        // Page 0: Empty / Multi-selection summary
        auto* emptyPage = new QWidget;
        auto* emptyLay = new QVBoxLayout(emptyPage);
        m_summaryLabel = new QLabel(tr("Aucune sélection.\nCliquez sur une forme ou une liaison pour modifier ses propriétés."));
        m_summaryLabel->setWordWrap(true);
        emptyLay->addWidget(m_summaryLabel);
        emptyLay->addStretch();
        m_stack->addWidget(emptyPage);

        // Page 1: Shape properties (scrollable)
        auto* shapeScroll = new QScrollArea;
        shapeScroll->setWidgetResizable(true);
        shapeScroll->setFrameShape(QFrame::NoFrame);
        auto* shapePage = new QWidget;
        auto* sLay = new QVBoxLayout(shapePage);
        sLay->setContentsMargins(2, 2, 2, 2);
        sLay->setSpacing(8);

        m_shapeKindLabel = new QLabel;
        m_shapeKindLabel->setStyleSheet(QStringLiteral("font-weight:700;"));
        sLay->addWidget(m_shapeKindLabel);

        // Structured Merise editor (Entity / Association / Table) — zero syntax needed!
        m_structuredBox = new QGroupBox(tr("Modèle & Attributs"));
        auto* stLay = new QVBoxLayout(m_structuredBox);
        auto* titleRow = new QHBoxLayout;
        titleRow->addWidget(new QLabel(tr("Nom :")));
        m_shapeTitle = new QLineEdit;
        m_shapeTitle->setPlaceholderText(tr("Ex. CLIENT, PASSER…"));
        titleRow->addWidget(m_shapeTitle, 1);
        stLay->addLayout(titleRow);

        m_attrTable = new QTableWidget(0, 7);
        m_attrTable->setHorizontalHeaderLabels({
            tr("Attribut"), tr("Type"), tr("PK"), tr("NN"), tr("UQ"), tr("AI"), tr("Défaut")
        });
        m_attrTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        m_attrTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        for (int c = 2; c <= 5; ++c) {
            m_attrTable->horizontalHeader()->setSectionResizeMode(c, QHeaderView::Fixed);
            m_attrTable->setColumnWidth(c, 28);
        }
        m_attrTable->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
        m_attrTable->verticalHeader()->setVisible(false);
        m_attrTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_attrTable->setSelectionMode(QAbstractItemView::SingleSelection);
        m_attrTable->setMinimumHeight(140);
        m_attrTable->setMaximumHeight(240);
        stLay->addWidget(m_attrTable);

        auto* attrBtns = new QHBoxLayout;
        m_btnAddAttr = new QPushButton(tr("+ Attribut"));
        m_btnDelAttr = new QPushButton(tr("Suppr."));
        m_btnAttrUp  = new QToolButton; m_btnAttrUp->setText(QStringLiteral("↑"));
        m_btnAttrDn  = new QToolButton; m_btnAttrDn->setText(QStringLiteral("↓"));
        attrBtns->addWidget(m_btnAddAttr);
        attrBtns->addWidget(m_btnDelAttr);
        attrBtns->addWidget(m_btnAttrUp);
        attrBtns->addWidget(m_btnAttrDn);
        stLay->addLayout(attrBtns);
        sLay->addWidget(m_structuredBox);

        // Constraint / Inheritance selector
        m_constraintBox = new QGroupBox(tr("Contrainte Merise 2"));
        auto* cstLay = new QVBoxLayout(m_constraintBox);
        m_constraintCombo = new QComboBox;
        m_constraintCombo->setEditable(true);
        m_constraintCombo->addItems({
            QStringLiteral("XT"), QStringLiteral("X"), QStringLiteral("T"),
            QStringLiteral("I"), QStringLiteral("E"), QStringLiteral("S")
        });
        cstLay->addWidget(m_constraintCombo);
        auto* cstHint = new QLabel(tr("XT : exclusion + totalité (partition)\n"
                                      "X : exclusion · T : totalité\n"
                                      "I : inclusion · E : égalité · S : simultanéité"));
        cstHint->setWordWrap(true);
        cstHint->setStyleSheet(QStringLiteral("font-size:11px; color:gray;"));
        cstLay->addWidget(cstHint);
        sLay->addWidget(m_constraintBox);

        // Free text content (Events / Operations / Sync / Text / Notes)
        m_contentBox = new QGroupBox(tr("Contenu"));
        auto* cLay = new QVBoxLayout(m_contentBox);
        m_shapeText = new QPlainTextEdit;
        m_shapeText->setMinimumHeight(80);
        m_shapeText->setPlaceholderText(tr("1re ligne : titre\nLignes suivantes : détails"));
        cLay->addWidget(m_shapeText);
        sLay->addWidget(m_contentBox);

        auto* descBox = new QGroupBox(tr("Notes pédagogiques"));
        auto* dLay = new QVBoxLayout(descBox);
        m_shapeDesc = new QPlainTextEdit;
        m_shapeDesc->setMaximumHeight(64);
        m_shapeDesc->setPlaceholderText(tr("Description / règles de gestion…"));
        dLay->addWidget(m_shapeDesc);
        sLay->addWidget(descBox);

        auto* geomBox = new QGroupBox(tr("Position & Taille"));
        auto* gForm = new QFormLayout(geomBox);
        m_posX = makeSpin(-5000, 5000);
        m_posY = makeSpin(-5000, 5000);
        m_sizeW = makeSpin(40, 2000);
        m_sizeH = makeSpin(22, 2000);
        gForm->addRow(tr("X :"), m_posX);
        gForm->addRow(tr("Y :"), m_posY);
        gForm->addRow(tr("Largeur :"), m_sizeW);
        gForm->addRow(tr("Hauteur :"), m_sizeH);
        m_btnAutoSize = new QPushButton(tr("Taille automatique"));
        gForm->addRow(m_btnAutoSize);
        sLay->addWidget(geomBox);

        auto* metaBox = new QGroupBox(tr("Organisation"));
        auto* mForm = new QFormLayout(metaBox);
        m_shapeLayer = new QComboBox;
        m_shapeLocked = new QCheckBox(tr("Verrouiller l'élément"));
        mForm->addRow(tr("Calque :"), m_shapeLayer);
        mForm->addRow(m_shapeLocked);
        sLay->addWidget(metaBox);

        m_btnApplyShape = new QPushButton(tr("Appliquer les modifications"));
        m_btnApplyShape->setDefault(true);
        sLay->addWidget(m_btnApplyShape);
        sLay->addStretch();
        shapeScroll->setWidget(shapePage);
        m_stack->addWidget(shapeScroll);

        // Page 2: Link properties (extended Merise 2)
        auto* linkPage = new QWidget;
        auto* lLay = new QVBoxLayout(linkPage);
        lLay->setContentsMargins(2, 2, 2, 2);
        lLay->setSpacing(8);

        m_linkTitle = new QLabel(tr("Liaison"));
        m_linkTitle->setStyleSheet(QStringLiteral("font-weight:700;"));
        m_linkTitle->setWordWrap(true);
        lLay->addWidget(m_linkTitle);

        auto* linkBox = new QGroupBox(tr("Cardinalités & Sémantique"));
        auto* lf = new QFormLayout(linkBox);
        const QStringList cards{QString(), QStringLiteral("0,1"), QStringLiteral("1,1"),
                                QStringLiteral("0,N"), QStringLiteral("1,N")};
        m_cardA = new QComboBox; m_cardA->setEditable(true); m_cardA->addItems(cards);
        m_cardB = new QComboBox; m_cardB->setEditable(true); m_cardB->addItems(cards);
        m_linkRole = new QLineEdit;
        m_linkRole->setPlaceholderText(tr("Ex. manager, subordonné…"));
        m_linkStyle = new QComboBox;
        m_linkStyle->addItem(tr("Standard"), int(LinkStyle::Standard));
        m_linkStyle->addItem(tr("Flèche orientée"), int(LinkStyle::Arrow));
        m_linkStyle->addItem(tr("Pointillés"), int(LinkStyle::Dashed));
        m_linkStyle->addItem(tr("Héritage (triangle)"), int(LinkStyle::Inheritance));
        m_linkStyle->addItem(tr("Identifiant relatif (||)"), int(LinkStyle::Relative));
        m_linkStyle->addItem(tr("CIF"), int(LinkStyle::Cif));
        m_linkRelative = new QCheckBox(tr("Identifiant relatif (entité faible)"));
        lf->addRow(tr("Côté A :"), m_cardA);
        lf->addRow(tr("Côté B :"), m_cardB);
        lf->addRow(tr("Rôle :"), m_linkRole);
        lf->addRow(tr("Style :"), m_linkStyle);
        lf->addRow(m_linkRelative);
        lLay->addWidget(linkBox);

        m_btnApplyLink = new QPushButton(tr("Appliquer"));
        lLay->addWidget(m_btnApplyLink);
        lLay->addStretch();
        m_stack->addWidget(linkPage);

        // Signals
        connect(m_btnApplyShape, &QPushButton::clicked, this, &PropertiesPanel::applyShape);
        connect(m_btnAddAttr, &QPushButton::clicked, this, [this]() {
            appendAttrRow(AttributeDef{tr("nouvel_attribut"), QStringLiteral("VARCHAR(100)"), false, false, false, false, {}});
        });
        connect(m_btnDelAttr, &QPushButton::clicked, this, [this]() {
            const int r = m_attrTable->currentRow();
            if (r >= 0) m_attrTable->removeRow(r);
        });
        connect(m_btnAttrUp, &QToolButton::clicked, this, [this]() { moveAttrRow(-1); });
        connect(m_btnAttrDn, &QToolButton::clicked, this, [this]() { moveAttrRow(1); });
        connect(m_btnAutoSize, &QPushButton::clicked, this, [this]() {
            if (!m_scene || !m_currentShape) return;
            m_scene->resetAutoSizeSelected();
            refresh();
        });
        connect(m_shapeLocked, &QCheckBox::toggled, this, [this](bool) {
            if (!m_updating) applyShape();
        });
        connect(m_shapeLayer, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
            if (!m_updating) applyShape();
        });
        connect(m_btnApplyLink, &QPushButton::clicked, this, &PropertiesPanel::applyLink);
        connect(m_cardA, &QComboBox::currentTextChanged, this, [this](const QString&) {
            if (!m_updating) applyLink();
        });
        connect(m_cardB, &QComboBox::currentTextChanged, this, [this](const QString&) {
            if (!m_updating) applyLink();
        });
        connect(m_linkStyle, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
            if (!m_updating) applyLink();
        });
        connect(m_linkRelative, &QCheckBox::toggled, this, [this](bool on) {
            if (m_updating) return;
            if (on) {
                const int idx = m_linkStyle->findData(int(LinkStyle::Relative));
                if (idx >= 0) {
                    m_updating = true;
                    m_linkStyle->setCurrentIndex(idx);
                    if (m_cardA->currentText().trimmed().isEmpty()) m_cardA->setCurrentText(QStringLiteral("1,1"));
                    m_updating = false;
                }
            }
            applyLink();
        });
    }

    void setScene(DiagramScene* scene)
    {
        if (m_scene == scene) {
            refresh();
            return;
        }
        if (m_scene) disconnect(m_scene, nullptr, this, nullptr);
        m_scene = scene;
        if (m_scene) {
            connect(m_scene, &DiagramScene::modelChanged, this, &PropertiesPanel::refresh);
            connect(m_scene, &DiagramScene::layersChanged, this, &PropertiesPanel::refresh);
        }
        refresh();
    }

public slots:
    void refresh()
    {
        m_updating = true;
        m_currentShape = nullptr;
        m_currentLink = nullptr;

        if (!m_scene) {
            m_summaryLabel->setText(tr("Aucun document ouvert."));
            m_stack->setCurrentIndex(0);
            m_updating = false;
            return;
        }

        const auto shapes = m_scene->selectedShapes();
        const auto links = m_scene->selectedLinks();

        if (shapes.size() == 1 && links.isEmpty()) {
            m_currentShape = shapes.first();
            m_shapeKindLabel->setText(QStringLiteral("%1 (#%2)").arg(kindLabel(m_currentShape->kind)).arg(m_currentShape->uid));

            const bool isStruct = m_currentShape->supportsStructuredAttrs();
            const bool isConstraint = (m_currentShape->kind == Kind::Inheritance || m_currentShape->kind == Kind::Constraint);
            m_structuredBox->setVisible(isStruct);
            m_constraintBox->setVisible(isConstraint);
            m_contentBox->setVisible(!isStruct && !isConstraint);

            if (isStruct) {
                m_shapeTitle->setText(m_currentShape->title());
                if (m_currentShape->attributes.isEmpty()) m_currentShape->syncAttributesFromText();
                m_attrTable->setRowCount(0);
                for (const auto& a : m_currentShape->attributes) appendAttrRow(a);
            } else if (isConstraint) {
                m_constraintCombo->setCurrentText(m_currentShape->constraintCode.isEmpty()
                    ? m_currentShape->text.trimmed().toUpper()
                    : m_currentShape->constraintCode);
            } else {
                m_shapeText->setPlainText(m_currentShape->text);
            }

            m_shapeDesc->setPlainText(m_currentShape->description);
            m_posX->setValue(m_currentShape->x());
            m_posY->setValue(m_currentShape->y());
            m_sizeW->setValue(m_currentShape->size.width());
            m_sizeH->setValue(m_currentShape->size.height());
            m_shapeLocked->setChecked(m_currentShape->locked);

            m_shapeLayer->clear();
            int selIdx = 0;
            for (int i = 0; i < m_scene->layers.size(); ++i) {
                const Layer& ly = m_scene->layers[i];
                m_shapeLayer->addItem(ly.name, ly.id);
                if (ly.id == m_currentShape->layerId) selIdx = i;
            }
            m_shapeLayer->setCurrentIndex(selIdx);
            m_stack->setCurrentIndex(1);
        } else if (links.size() == 1 && shapes.isEmpty()) {
            m_currentLink = links.first();
            const QString aName = m_currentLink->a ? m_currentLink->a->title() : QStringLiteral("?");
            const QString bName = m_currentLink->b ? m_currentLink->b->title() : QStringLiteral("?");
            m_linkTitle->setText(m_currentLink->isReflexive()
                ? tr("Liaison réflexive : %1").arg(aName)
                : tr("Liaison : %1 ↔ %2").arg(aName, bName));
            m_cardA->setCurrentText(m_currentLink->la);
            m_cardB->setCurrentText(m_currentLink->lb);
            m_linkRole->setText(m_currentLink->role);
            const int stIdx = m_linkStyle->findData(int(m_currentLink->style));
            m_linkStyle->setCurrentIndex(stIdx >= 0 ? stIdx : 0);
            m_linkRelative->setChecked(m_currentLink->relative);
            m_stack->setCurrentIndex(2);
        } else if (shapes.size() + links.size() > 1) {
            m_summaryLabel->setText(
                tr("%1 forme(s) et %2 liaison(s) sélectionnée(s).\n\n"
                   "Utilisez le menu Disposition pour aligner, distribuer ou uniformiser la taille.")
                    .arg(shapes.size()).arg(links.size()));
            m_stack->setCurrentIndex(0);
        } else {
            const auto& st = SettingsManager::instance().settings();
            m_summaryLabel->setText(
                tr("Page active : %1 forme(s), %2 liaison(s).\n"
                   "Grille : %3 px (%4)\n"
                   "Magnétisme : %5\n\n"
                   "Double-cliquez sur une forme ou une liaison pour la modifier rapidement.")
                    .arg(m_scene->allShapes().size())
                    .arg(m_scene->allLinks().size())
                    .arg(st.gridSize)
                    .arg(st.showGrid ? tr("visible") : tr("masquée"))
                    .arg(st.snapToGrid ? tr("actif") : tr("inactif")));
            m_stack->setCurrentIndex(0);
        }

        m_updating = false;
    }

private:
    QPointer<DiagramScene> m_scene;
    ShapeItem* m_currentShape = nullptr;
    LinkItem* m_currentLink = nullptr;
    bool m_updating = false;

    QStackedWidget* m_stack = nullptr;
    QLabel* m_summaryLabel = nullptr;

    QLabel* m_shapeKindLabel = nullptr;
    QGroupBox* m_structuredBox = nullptr;
    QLineEdit* m_shapeTitle = nullptr;
    QTableWidget* m_attrTable = nullptr;
    QPushButton* m_btnAddAttr = nullptr;
    QPushButton* m_btnDelAttr = nullptr;
    QToolButton* m_btnAttrUp = nullptr;
    QToolButton* m_btnAttrDn = nullptr;
    QGroupBox* m_constraintBox = nullptr;
    QComboBox* m_constraintCombo = nullptr;
    QGroupBox* m_contentBox = nullptr;
    QPlainTextEdit* m_shapeText = nullptr;
    QPlainTextEdit* m_shapeDesc = nullptr;
    QDoubleSpinBox* m_posX = nullptr;
    QDoubleSpinBox* m_posY = nullptr;
    QDoubleSpinBox* m_sizeW = nullptr;
    QDoubleSpinBox* m_sizeH = nullptr;
    QPushButton* m_btnAutoSize = nullptr;
    QComboBox* m_shapeLayer = nullptr;
    QCheckBox* m_shapeLocked = nullptr;
    QPushButton* m_btnApplyShape = nullptr;

    QLabel* m_linkTitle = nullptr;
    QComboBox* m_cardA = nullptr;
    QComboBox* m_cardB = nullptr;
    QLineEdit* m_linkRole = nullptr;
    QComboBox* m_linkStyle = nullptr;
    QCheckBox* m_linkRelative = nullptr;
    QPushButton* m_btnApplyLink = nullptr;

    static QDoubleSpinBox* makeSpin(double minV, double maxV)
    {
        auto* sp = new QDoubleSpinBox;
        sp->setRange(minV, maxV);
        sp->setDecimals(0);
        sp->setSingleStep(10.0);
        return sp;
    }

    void appendAttrRow(const AttributeDef& a)
    {
        const int r = m_attrTable->rowCount();
        m_attrTable->insertRow(r);
        m_attrTable->setItem(r, 0, new QTableWidgetItem(a.name));

        auto* typeCombo = new QComboBox;
        typeCombo->setEditable(true);
        typeCombo->addItems(commonSqlTypes());
        typeCombo->setCurrentText(a.type.isEmpty() ? QStringLiteral("VARCHAR(100)") : a.type);
        m_attrTable->setCellWidget(r, 1, typeCombo);

        auto addCheck = [&](int col, bool val) {
            auto* cb = new QCheckBox;
            cb->setChecked(val);
            auto* w = new QWidget;
            auto* l = new QHBoxLayout(w);
            l->setContentsMargins(0, 0, 0, 0);
            l->setAlignment(Qt::AlignCenter);
            l->addWidget(cb);
            m_attrTable->setCellWidget(r, col, w);
        };
        addCheck(2, a.primaryKey);
        addCheck(3, a.notNull);
        addCheck(4, a.unique);
        addCheck(5, a.autoIncrement);
        m_attrTable->setItem(r, 6, new QTableWidgetItem(a.defaultValue));
    }

    QList<AttributeDef> readAttrRows() const
    {
        QList<AttributeDef> out;
        for (int r = 0; r < m_attrTable->rowCount(); ++r) {
            AttributeDef a;
            if (auto* it = m_attrTable->item(r, 0)) a.name = it->text().trimmed();
            if (a.name.isEmpty()) continue;
            if (auto* cb = qobject_cast<QComboBox*>(m_attrTable->cellWidget(r, 1))) {
                a.type = cb->currentText().trimmed();
            }
            auto readCheck = [&](int col) {
                if (auto* w = m_attrTable->cellWidget(r, col)) {
                    if (auto* ck = w->findChild<QCheckBox*>()) return ck->isChecked();
                }
                return false;
            };
            a.primaryKey    = readCheck(2);
            a.notNull       = readCheck(3);
            a.unique        = readCheck(4);
            a.autoIncrement = readCheck(5);
            if (auto* it = m_attrTable->item(r, 6)) a.defaultValue = it->text().trimmed();
            out.append(a);
        }
        return out;
    }

    void moveAttrRow(int delta)
    {
        const int r = m_attrTable->currentRow();
        if (r < 0) return;
        const int nr = r + delta;
        if (nr < 0 || nr >= m_attrTable->rowCount()) return;
        QList<AttributeDef> list = readAttrRows();
        if (r >= list.size() || nr >= list.size()) return;
        list.swapItemsAt(r, nr);
        m_attrTable->setRowCount(0);
        for (const auto& a : list) appendAttrRow(a);
        m_attrTable->selectRow(nr);
    }

    void applyShape()
    {
        if (!m_scene || !m_currentShape || m_updating) return;
        const QString layerId = m_shapeLayer->currentData().toString();
        const QPointF pos(m_posX->value(), m_posY->value());
        const QSizeF sz(m_sizeW->value(), m_sizeH->value());
        const bool locked = m_shapeLocked->isChecked();
        const QString desc = m_shapeDesc->toPlainText();

        if (m_currentShape->supportsStructuredAttrs()) {
            const QString title = m_shapeTitle->text().trimmed();
            if (title.isEmpty()) return;
            m_scene->applyShapeStructuredProperties(
                m_currentShape, title, readAttrRows(), QString(), desc, pos, sz, locked, layerId, true);
        } else if (m_currentShape->kind == Kind::Inheritance || m_currentShape->kind == Kind::Constraint) {
            const QString cc = m_constraintCombo->currentText().trimmed().toUpper();
            m_scene->applyShapeStructuredProperties(
                m_currentShape, cc, {}, cc, desc, pos, sz, locked, layerId, true);
        } else {
            const QString text = m_shapeText->toPlainText().trimmed();
            if (text.isEmpty()) return;
            m_scene->applyShapeProperties(m_currentShape, text, desc, pos, sz, locked, layerId, true);
        }
    }

    void applyLink()
    {
        if (!m_scene || !m_currentLink || m_updating) return;
        const auto style = LinkStyle(m_linkStyle->currentData().toInt());
        m_scene->applyLinkExtendedProperties(
            m_currentLink,
            m_cardA->currentText(),
            m_cardB->currentText(),
            m_linkRole->text(),
            style,
            m_linkRelative->isChecked(),
            true);
    }
};

// ---------------------------------------------------------------- LayersPanel
class LayersPanel : public QWidget
{
    Q_OBJECT
public:
    explicit LayersPanel(QWidget* parent = nullptr)
        : QWidget(parent)
    {
        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(6, 6, 6, 6);
        root->setSpacing(6);

        auto* hint = new QLabel(tr("Les calques organisent vos formes (ex: Fond, Métier, Notes)."));
        hint->setWordWrap(true);
        QFont hf = hint->font();
        hf.setPixelSize(11);
        hint->setFont(hf);
        root->addWidget(hint);

        m_list = new QListWidget;
        m_list->setSpacing(2);
        root->addWidget(m_list, 1);

        auto* row1 = new QHBoxLayout;
        row1->setSpacing(4);
        m_btnAdd = makeBtn(tr("Ajouter un calque"));
        m_btnAdd->setText(tr("+ Calque"));
        m_btnAdd->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        m_btnDel = makeBtn(tr("Supprimer le calque"));
        m_btnDel->setText(tr("Suppr."));
        m_btnDel->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        m_btnEye = makeBtn(tr("Afficher / masquer le calque"));
        m_btnLock = makeBtn(tr("Verrouiller / déverrouiller le calque"));
        row1->addWidget(m_btnAdd);
        row1->addWidget(m_btnDel);
        row1->addWidget(m_btnEye);
        row1->addWidget(m_btnLock);
        row1->addStretch();
        root->addLayout(row1);

        auto* row2 = new QHBoxLayout;
        row2->setSpacing(4);
        m_btnRename = new QToolButton;
        m_btnRename->setText(tr("Renommer"));
        m_btnMove = new QToolButton;
        m_btnMove->setText(tr("Affecter sélection"));
        m_btnMove->setToolTip(tr("Déplacer les formes sélectionnées vers le calque actif"));
        m_btnIsolate = new QToolButton;
        m_btnIsolate->setText(tr("Isoler"));
        m_btnShowAll = new QToolButton;
        m_btnShowAll->setText(tr("Tout afficher"));
        row2->addWidget(m_btnRename);
        row2->addWidget(m_btnMove);
        row2->addWidget(m_btnIsolate);
        row2->addWidget(m_btnShowAll);
        row2->addStretch();
        root->addLayout(row2);

        connect(m_list, &QListWidget::currentItemChanged, this, [this](QListWidgetItem* cur, QListWidgetItem*) {
            if (m_updating || !m_scene || !cur) return;
            m_scene->setActiveLayer(cur->data(Qt::UserRole).toString());
        });
        connect(m_list, &QListWidget::itemChanged, this, [this](QListWidgetItem* it) {
            if (m_updating || !m_scene || !it) return;
            const QString id = it->data(Qt::UserRole).toString();
            const bool vis = (it->checkState() == Qt::Checked);
            if (Layer* ly = m_scene->findLayer(id); ly && ly->visible != vis) {
                m_scene->setLayerVisible(id, vis);
            }
        });
        connect(m_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* it) {
            if (!m_scene || !it) return;
            renameCurrent();
        });
        connect(m_btnAdd, &QToolButton::clicked, this, [this]() {
            if (!m_scene) return;
            bool ok = false;
            const QString def = tr("Calque %1").arg(m_scene->layers.size() + 1);
            const QString name = QInputDialog::getText(this, tr("Ajouter un calque"), tr("Nom :"),
                                                       QLineEdit::Normal, def, &ok);
            if (ok) m_scene->addLayer(name.trimmed().isEmpty() ? def : name.trimmed());
        });
        connect(m_btnDel, &QToolButton::clicked, this, [this]() {
            if (!m_scene || !m_list->currentItem()) return;
            if (m_scene->layers.size() <= 1) {
                QMessageBox::information(this, tr("Calques"), tr("Au moins un calque doit être conservé."));
                return;
            }
            const QString id = m_list->currentItem()->data(Qt::UserRole).toString();
            Layer* ly = m_scene->findLayer(id);
            if (!ly) return;
            int count = 0;
            for (ShapeItem* s : m_scene->allShapes()) if (s->layerId == id) ++count;
            if (count == 0) {
                m_scene->removeLayer(id, false);
                return;
            }
            QMessageBox box(this);
            box.setWindowTitle(tr("Supprimer le calque"));
            box.setText(tr("Le calque « %1 » contient %2 forme(s). Que faire de son contenu ?")
                            .arg(ly->name).arg(count));
            auto* bMove = box.addButton(tr("Déplacer vers un autre calque"), QMessageBox::AcceptRole);
            auto* bDel = box.addButton(tr("Supprimer aussi les formes"), QMessageBox::DestructiveRole);
            box.addButton(QMessageBox::Cancel);
            box.exec();
            if (box.clickedButton() == bMove) m_scene->removeLayer(id, false);
            else if (box.clickedButton() == bDel) m_scene->removeLayer(id, true);
        });
        connect(m_btnRename, &QToolButton::clicked, this, [this]() { renameCurrent(); });
        connect(m_btnEye, &QToolButton::clicked, this, [this]() {
            if (!m_scene || !m_list->currentItem()) return;
            const QString id = m_list->currentItem()->data(Qt::UserRole).toString();
            if (Layer* ly = m_scene->findLayer(id)) m_scene->setLayerVisible(id, !ly->visible);
        });
        connect(m_btnLock, &QToolButton::clicked, this, [this]() {
            if (!m_scene || !m_list->currentItem()) return;
            const QString id = m_list->currentItem()->data(Qt::UserRole).toString();
            if (Layer* ly = m_scene->findLayer(id)) m_scene->setLayerLocked(id, !ly->locked);
        });
        connect(m_btnMove, &QToolButton::clicked, this, [this]() {
            if (!m_scene || !m_list->currentItem()) return;
            if (m_scene->selectedShapes().isEmpty() && m_scene->selectedLinks().isEmpty()) {
                QMessageBox::information(this, tr("Calques"),
                    tr("Sélectionnez d'abord une ou plusieurs formes sur le schéma."));
                return;
            }
            m_scene->moveSelectedToLayer(m_list->currentItem()->data(Qt::UserRole).toString());
        });
        connect(m_btnIsolate, &QToolButton::clicked, this, [this]() {
            if (!m_scene || !m_list->currentItem()) return;
            m_scene->isolateLayer(m_list->currentItem()->data(Qt::UserRole).toString());
        });
        connect(m_btnShowAll, &QToolButton::clicked, this, [this]() {
            if (!m_scene) return;
            m_scene->showAllLayers();
        });

        refreshIcons();
    }

    void refreshIcons()
    {
        const QColor ic = SettingsManager::instance().activePalette().textPrimary;
        m_btnAdd->setIcon(icons::make(icons::Id::Add, ic, 15));
        m_btnDel->setIcon(icons::make(icons::Id::Remove, ic, 15));
        m_btnEye->setIcon(icons::make(icons::Id::Eye, ic, 15));
        m_btnLock->setIcon(icons::make(icons::Id::Lock, ic, 15));
    }

    void setScene(DiagramScene* scene)
    {
        if (m_scene == scene) {
            refresh();
            return;
        }
        if (m_scene) disconnect(m_scene, nullptr, this, nullptr);
        m_scene = scene;
        if (m_scene) {
            connect(m_scene, &DiagramScene::layersChanged, this, &LayersPanel::refresh);
            connect(m_scene, &DiagramScene::modelChanged, this, &LayersPanel::refresh);
        }
        refresh();
    }

public slots:
    void refresh()
    {
        m_updating = true;
        m_list->clear();
        if (m_scene) {
            int activeRow = 0;
            for (int i = 0; i < m_scene->layers.size(); ++i) {
                const Layer& ly = m_scene->layers[i];
                int count = 0;
                for (ShapeItem* s : m_scene->allShapes()) if (s->layerId == ly.id) ++count;
                const QString badge = QStringLiteral("%1 (%2)%3%4")
                    .arg(ly.name)
                    .arg(count)
                    .arg(ly.visible ? QString() : tr(" [masqué]"))
                    .arg(ly.locked ? tr(" [verrouillé]") : QString());
                auto* it = new QListWidgetItem(badge, m_list);
                it->setData(Qt::UserRole, ly.id);
                it->setFlags(it->flags() | Qt::ItemIsUserCheckable);
                it->setCheckState(ly.visible ? Qt::Checked : Qt::Unchecked);
                it->setSizeHint(QSize(0, 30));
                if (ly.id == m_scene->activeLayerId) {
                    activeRow = i;
                    QFont bf = it->font();
                    bf.setBold(true);
                    it->setFont(bf);
                }
            }
            if (m_list->count() > 0) m_list->setCurrentRow(activeRow);
        }
        m_btnDel->setEnabled(m_scene && m_scene->layers.size() > 1);
        m_updating = false;
    }

private:
    void renameCurrent()
    {
        if (!m_scene || !m_list->currentItem()) return;
        const QString id = m_list->currentItem()->data(Qt::UserRole).toString();
        Layer* ly = m_scene->findLayer(id);
        if (!ly) return;
        bool ok = false;
        const QString name = QInputDialog::getText(this, tr("Renommer le calque"), tr("Nom :"),
                                                   QLineEdit::Normal, ly->name, &ok);
        if (ok && !name.trimmed().isEmpty()) m_scene->renameLayer(id, name);
    }

    QPointer<DiagramScene> m_scene;
    QListWidget* m_list = nullptr;
    QToolButton* m_btnAdd = nullptr;
    QToolButton* m_btnDel = nullptr;
    QToolButton* m_btnEye = nullptr;
    QToolButton* m_btnLock = nullptr;
    QToolButton* m_btnRename = nullptr;
    QToolButton* m_btnMove = nullptr;
    QToolButton* m_btnIsolate = nullptr;
    QToolButton* m_btnShowAll = nullptr;
    bool m_updating = false;

    static QToolButton* makeBtn(const QString& tip)
    {
        auto* b = new QToolButton;
        b->setToolTip(tip);
        b->setIconSize(QSize(16, 16));
        return b;
    }
};

// ---------------------------------------------------------------- HistoryPanel
class HistoryPanel : public QWidget
{
    Q_OBJECT
public:
    explicit HistoryPanel(QWidget* parent = nullptr)
        : QWidget(parent)
    {
        auto* lay = new QVBoxLayout(this);
        lay->setContentsMargins(6, 6, 6, 6);
        m_view = new QUndoView;
        m_view->setEmptyLabel(tr("État initial"));
        lay->addWidget(m_view);
    }

    void setStack(QUndoStack* stack)
    {
        m_view->setStack(stack);
    }

private:
    QUndoView* m_view = nullptr;
};

} // namespace merise
