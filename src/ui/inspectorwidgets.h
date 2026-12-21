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
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QStackedWidget>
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

        // Page 1: Shape properties
        auto* shapePage = new QWidget;
        auto* sLay = new QVBoxLayout(shapePage);
        sLay->setContentsMargins(2, 2, 2, 2);
        sLay->setSpacing(8);

        m_shapeKindLabel = new QLabel;
        m_shapeKindLabel->setStyleSheet(QStringLiteral("font-weight:700;"));
        sLay->addWidget(m_shapeKindLabel);

        auto* contentBox = new QGroupBox(tr("Contenu"));
        auto* cLay = new QVBoxLayout(contentBox);
        m_shapeText = new QPlainTextEdit;
        m_shapeText->setMinimumHeight(96);
        m_shapeText->setPlaceholderText(tr("1re ligne : titre\nLignes suivantes : attributs (# = identifiant)"));
        cLay->addWidget(m_shapeText);
        m_shapeDesc = new QPlainTextEdit;
        m_shapeDesc->setMaximumHeight(64);
        m_shapeDesc->setPlaceholderText(tr("Description / notes pédagogiques…"));
        cLay->addWidget(m_shapeDesc);
        sLay->addWidget(contentBox);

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
        m_stack->addWidget(shapePage);

        // Page 2: Link properties
        auto* linkPage = new QWidget;
        auto* lLay = new QVBoxLayout(linkPage);
        lLay->setContentsMargins(2, 2, 2, 2);
        lLay->setSpacing(8);

        m_linkTitle = new QLabel(tr("Liaison"));
        m_linkTitle->setStyleSheet(QStringLiteral("font-weight:700;"));
        m_linkTitle->setWordWrap(true);
        lLay->addWidget(m_linkTitle);

        auto* linkBox = new QGroupBox(tr("Cardinalités"));
        auto* lf = new QFormLayout(linkBox);
        const QStringList cards{QString(), QStringLiteral("0,1"), QStringLiteral("1,1"),
                                QStringLiteral("0,N"), QStringLiteral("1,N")};
        m_cardA = new QComboBox; m_cardA->setEditable(true); m_cardA->addItems(cards);
        m_cardB = new QComboBox; m_cardB->setEditable(true); m_cardB->addItems(cards);
        m_linkArrow = new QCheckBox(tr("Afficher une flèche"));
        lf->addRow(tr("Côté A :"), m_cardA);
        lf->addRow(tr("Côté B :"), m_cardB);
        lf->addRow(m_linkArrow);
        lLay->addWidget(linkBox);

        m_btnApplyLink = new QPushButton(tr("Appliquer"));
        lLay->addWidget(m_btnApplyLink);
        lLay->addStretch();
        m_stack->addWidget(linkPage);

        // Signals
        connect(m_btnApplyShape, &QPushButton::clicked, this, &PropertiesPanel::applyShape);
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
        connect(m_linkArrow, &QCheckBox::toggled, this, [this](bool) {
            if (!m_updating) applyLink();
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
            m_shapeText->setPlainText(m_currentShape->text);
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
            m_linkArrow->setChecked(m_currentLink->arrow);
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
    QCheckBox* m_linkArrow = nullptr;
    QPushButton* m_btnApplyLink = nullptr;

    static QDoubleSpinBox* makeSpin(double minV, double maxV)
    {
        auto* sp = new QDoubleSpinBox;
        sp->setRange(minV, maxV);
        sp->setDecimals(0);
        sp->setSingleStep(10.0);
        return sp;
    }

    void applyShape()
    {
        if (!m_scene || !m_currentShape || m_updating) return;
        const QString text = m_shapeText->toPlainText().trimmed();
        if (text.isEmpty()) return;
        const QString layerId = m_shapeLayer->currentData().toString();
        m_scene->applyShapeProperties(
            m_currentShape,
            text,
            m_shapeDesc->toPlainText(),
            QPointF(m_posX->value(), m_posY->value()),
            QSizeF(m_sizeW->value(), m_sizeH->value()),
            m_shapeLocked->isChecked(),
            layerId,
            true);
    }

    void applyLink()
    {
        if (!m_scene || !m_currentLink || m_updating) return;
        m_scene->applyLinkProperties(
            m_currentLink,
            m_cardA->currentText(),
            m_cardB->currentText(),
            m_linkArrow->isChecked(),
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

        m_list = new QListWidget;
        root->addWidget(m_list, 1);

        auto* row = new QHBoxLayout;
        row->setSpacing(4);
        m_btnAdd = makeBtn(tr("Ajouter un calque"));
        m_btnDel = makeBtn(tr("Supprimer le calque"));
        m_btnEye = makeBtn(tr("Afficher / masquer le calque"));
        m_btnLock = makeBtn(tr("Verrouiller / déverrouiller le calque"));
        m_btnMove = new QToolButton;
        m_btnMove->setText(tr("Affecter"));
        m_btnMove->setToolTip(tr("Déplacer les formes sélectionnées vers le calque actif"));
        row->addWidget(m_btnAdd);
        row->addWidget(m_btnDel);
        row->addWidget(m_btnEye);
        row->addWidget(m_btnLock);
        row->addStretch();
        row->addWidget(m_btnMove);
        root->addLayout(row);

        connect(m_list, &QListWidget::currentItemChanged, this, [this](QListWidgetItem* cur, QListWidgetItem*) {
            if (m_updating || !m_scene || !cur) return;
            m_scene->setActiveLayer(cur->data(Qt::UserRole).toString());
        });
        connect(m_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* it) {
            if (!m_scene || !it) return;
            const QString id = it->data(Qt::UserRole).toString();
            Layer* ly = m_scene->findLayer(id);
            if (!ly) return;
            bool ok = false;
            const QString name = QInputDialog::getText(this, tr("Renommer le calque"), tr("Nom :"),
                                                       QLineEdit::Normal, ly->name, &ok);
            if (ok && !name.trimmed().isEmpty()) m_scene->renameLayer(id, name);
        });
        connect(m_btnAdd, &QToolButton::clicked, this, [this]() {
            if (!m_scene) return;
            m_scene->addLayer(QString());
        });
        connect(m_btnDel, &QToolButton::clicked, this, [this]() {
            if (!m_scene || !m_list->currentItem()) return;
            m_scene->removeLayer(m_list->currentItem()->data(Qt::UserRole).toString());
        });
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
            m_scene->moveSelectedToLayer(m_list->currentItem()->data(Qt::UserRole).toString());
        });

        refreshIcons();
    }

    void refreshIcons()
    {
        const QColor ic = SettingsManager::instance().activePalette().textPrimary;
        m_btnAdd->setIcon(icons::make(icons::Id::Add, ic, 16));
        m_btnDel->setIcon(icons::make(icons::Id::Remove, ic, 16));
        m_btnEye->setIcon(icons::make(icons::Id::Eye, ic, 16));
        m_btnLock->setIcon(icons::make(icons::Id::Lock, ic, 16));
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
                const QString badge = QStringLiteral("%1%2  %3 (%4)")
                    .arg(ly.visible ? QStringLiteral("●") : QStringLiteral("○"))
                    .arg(ly.locked ? QStringLiteral(" 🔒") : QString())
                    .arg(ly.name)
                    .arg(count);
                auto* it = new QListWidgetItem(badge, m_list);
                it->setData(Qt::UserRole, ly.id);
                if (ly.id == m_scene->activeLayerId) activeRow = i;
            }
            if (m_list->count() > 0) m_list->setCurrentRow(activeRow);
        }
        m_btnDel->setEnabled(m_scene && m_scene->layers.size() > 1);
        m_updating = false;
    }

private:
    QPointer<DiagramScene> m_scene;
    QListWidget* m_list = nullptr;
    QToolButton* m_btnAdd = nullptr;
    QToolButton* m_btnDel = nullptr;
    QToolButton* m_btnEye = nullptr;
    QToolButton* m_btnLock = nullptr;
    QToolButton* m_btnMove = nullptr;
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
