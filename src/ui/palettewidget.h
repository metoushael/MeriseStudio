#pragma once

#include "../canvas/diagram.h"
#include "../core/icons.h"
#include "../core/settings.h"

#include <QApplication>
#include <QDrag>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QPolygonF>
#include <QToolBox>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

namespace merise {

inline QPixmap renderShapeThumbnail(Kind k)
{
    ShapeItem s(k, defaultText(k));
    s.showHandles = false;
    const int dpr = 2;
    QPixmap pm(68 * dpr, 40 * dpr);
    pm.fill(Qt::transparent);
    pm.setDevicePixelRatio(dpr);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF b = s.body();
    const qreal sc = qMin(58.0 / b.width(), 32.0 / b.height());
    p.translate(34.0, 20.0);
    p.scale(sc, sc);
    const ThemePalette pal = SettingsManager::instance().activePalette();
    s.paintWithPalette(&p, pal, true);
    return pm;
}

inline QPixmap renderLinkThumbnail(bool arrow)
{
    const int dpr = 2;
    QPixmap pm(68 * dpr, 40 * dpr);
    pm.fill(Qt::transparent);
    pm.setDevicePixelRatio(dpr);
    const ThemePalette pal = SettingsManager::instance().activePalette();
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(pal.linkColor, 1.8, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(10, 20), QPointF(58, 20));
    if (arrow) {
        p.setBrush(pal.linkColor);
        p.setPen(Qt::NoPen);
        p.drawPolygon(QPolygonF() << QPointF(58, 20) << QPointF(48, 15) << QPointF(48, 25));
    }
    return pm;
}

class DraggableShapeList : public QListWidget
{
    Q_OBJECT
public:
    explicit DraggableShapeList(QWidget* parent = nullptr)
        : QListWidget(parent)
    {
        setIconSize(QSize(68, 40));
        setDragEnabled(true);
        setSelectionMode(QAbstractItemView::SingleSelection);
        setFocusPolicy(Qt::NoFocus);
        setSpacing(2);
    }

protected:
    void mousePressEvent(QMouseEvent* e) override
    {
        if (e->button() == Qt::LeftButton) m_dragStartPos = e->pos();
        QListWidget::mousePressEvent(e);
    }

    void mouseMoveEvent(QMouseEvent* e) override
    {
        if (!(e->buttons() & Qt::LeftButton)) return;
        if ((e->pos() - m_dragStartPos).manhattanLength() < QApplication::startDragDistance()) return;
        QListWidgetItem* it = currentItem();
        if (!it) return;
        const int id = it->data(Qt::UserRole).toInt();

        auto* mime = new QMimeData;
        mime->setData(QString::fromLatin1(kShapeMimeType), QByteArray::number(id));

        auto* drag = new QDrag(this);
        drag->setMimeData(mime);
        const QPixmap pm = id >= 0 ? renderShapeThumbnail(Kind(id)) : renderLinkThumbnail(id == -2);
        drag->setPixmap(pm);
        drag->setHotSpot(QPoint(pm.width() / (2 * qMax(1, int(pm.devicePixelRatio()))),
                                pm.height() / (2 * qMax(1, int(pm.devicePixelRatio())))));
        drag->exec(Qt::CopyAction);
    }

private:
    QPoint m_dragStartPos;
};

class PaletteWidget : public QWidget
{
    Q_OBJECT
public:
    explicit PaletteWidget(QWidget* parent = nullptr)
        : QWidget(parent)
    {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(6, 6, 6, 6);
        layout->setSpacing(6);

        // Quick always-accessible tools bar (Pointer, Liaison, Liaison fléchée)
        auto* quickRow = new QHBoxLayout;
        quickRow->setSpacing(3);
        m_btnPointer = makeQuickBtn(tr("Pointeur (V)"), true);
        m_btnLink = makeQuickBtn(tr("Liaison (L)"), true);
        m_btnArrow = makeQuickBtn(tr("Flèche (Shift+L)"), true);
        m_btnPointer->setChecked(true);
        quickRow->addWidget(m_btnPointer);
        quickRow->addWidget(m_btnLink);
        quickRow->addWidget(m_btnArrow);
        layout->addLayout(quickRow);

        connect(m_btnPointer, &QToolButton::clicked, this, [this] { emit toolChosen(DiagramScene::Pointer, Kind::Entity, false); });
        connect(m_btnLink, &QToolButton::clicked, this, [this] { emit toolChosen(DiagramScene::Connect, Kind::Entity, false); });
        connect(m_btnArrow, &QToolButton::clicked, this, [this] { emit toolChosen(DiagramScene::Connect, Kind::Entity, true); });

        // Search filter
        m_search = new QLineEdit;
        m_search->setPlaceholderText(tr("Filtrer les formes…"));
        m_search->setClearButtonEnabled(true);
        layout->addWidget(m_search);
        connect(m_search, &QLineEdit::textChanged, this, &PaletteWidget::filterItems);

        m_box = new QToolBox;
        layout->addWidget(m_box, 1);

        struct Entry { QString name; int id; QString tip; };
        auto addGroup = [&](const QString& title, const QList<Entry>& entries) {
            auto* list = new DraggableShapeList;
            for (const Entry& e : entries) {
                auto* it = new QListWidgetItem(e.name, list);
                it->setData(Qt::UserRole, e.id);
                it->setToolTip(e.tip);
            }
            connect(list, &QListWidget::itemClicked, this, [this](QListWidgetItem* it) {
                const int id = it->data(Qt::UserRole).toInt();
                if (id >= 0) emit toolChosen(DiagramScene::Place, Kind(id), false);
                else emit toolChosen(DiagramScene::Connect, Kind::Entity, id == -2);
            });
            m_lists << list;
            m_box->addItem(list, title);
        };

        addGroup(tr("MCD / Merise 2"), {
            {tr("Entité"), int(Kind::Entity), tr("Glissez sur la page ou cliquez pour placer une entité (E)")},
            {tr("Association"), int(Kind::Association), tr("Association binaire, réflexive ou ternaire (A)")},
            {tr("Héritage (XT)"), int(Kind::Inheritance), tr("Spécialisation / généralisation (parent → sous-entités)")},
            {tr("CIF"), int(Kind::CIF), tr("Contrainte d'intégrité fonctionnelle")},
            {tr("Contrainte"), int(Kind::Constraint), tr("Contrainte ensembliste : X, T, XT, I, E, S")},
            {tr("Liaison"), -1, tr("Relier deux formes ou une forme à elle-même (L)")}
        });
        addGroup(tr("MLD / MPD"), {
            {tr("Table"), int(Kind::Table), tr("Table relationnelle / physique (T)")},
            {tr("Liaison fléchée"), -2, tr("Clé étrangère ou flux orienté (Shift+L)")}
        });
        addGroup(tr("MCT / MOT"), {
            {tr("Événement"), int(Kind::Event), tr("Événement déclencheur ou résultat")},
            {tr("Opération"), int(Kind::Operation), tr("Opération avec règles d'émission")},
            {tr("Synchronisation"), int(Kind::Synchronization), tr("Barre de synchronisation ET / OU (MCT/MOT)")},
            {tr("Acteur / domaine"), int(Kind::Actor), tr("Acteur externe ou domaine organisationnel")},
            {tr("Condition"), int(Kind::Decision), tr("Condition / aiguillage")},
            {tr("Flux"), -2, tr("Flux d'information orienté")}
        });
        addGroup(tr("Général"), {
            {tr("Rectangle"), int(Kind::Rect), tr("Rectangle libre")},
            {tr("Ellipse"), int(Kind::Ellipse), tr("Ellipse libre")},
            {tr("Texte"), int(Kind::Text), tr("Annotation ou titre libre (X)")},
            {tr("Ligne"), -1, tr("Ligne simple")},
            {tr("Flèche"), -2, tr("Flèche simple")}
        });

        refreshIcons();
    }

    void refreshIcons()
    {
        const QColor ic = SettingsManager::instance().activePalette().textPrimary;
        m_btnPointer->setIcon(icons::make(icons::Id::Pointer, ic, 18));
        m_btnLink->setIcon(icons::make(icons::Id::Connect, ic, 18));
        m_btnArrow->setIcon(icons::make(icons::Id::ConnectArrow, ic, 18));
        for (DraggableShapeList* list : m_lists) {
            for (int i = 0; i < list->count(); ++i) {
                QListWidgetItem* it = list->item(i);
                const int id = it->data(Qt::UserRole).toInt();
                it->setIcon(QIcon(id >= 0 ? renderShapeThumbnail(Kind(id)) : renderLinkThumbnail(id == -2)));
            }
        }
    }

    void syncToolState(int tool, bool arrowLinks)
    {
        m_btnPointer->setChecked(tool == DiagramScene::Pointer);
        m_btnLink->setChecked(tool == DiagramScene::Connect && !arrowLinks);
        m_btnArrow->setChecked(tool == DiagramScene::Connect && arrowLinks);
    }

signals:
    void toolChosen(DiagramScene::Tool tool, Kind kind, bool arrow);

private:
    QToolButton* m_btnPointer = nullptr;
    QToolButton* m_btnLink = nullptr;
    QToolButton* m_btnArrow = nullptr;
    QLineEdit* m_search = nullptr;
    QToolBox* m_box = nullptr;
    QList<DraggableShapeList*> m_lists;

    static QToolButton* makeQuickBtn(const QString& tip, bool checkable)
    {
        auto* b = new QToolButton;
        b->setToolTip(tip);
        b->setCheckable(checkable);
        b->setIconSize(QSize(18, 18));
        b->setAutoRaise(false);
        b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        return b;
    }

    void filterItems(const QString& query)
    {
        const QString q = query.trimmed();
        for (int g = 0; g < m_lists.size(); ++g) {
            DraggableShapeList* list = m_lists[g];
            bool anyVisible = false;
            for (int i = 0; i < list->count(); ++i) {
                QListWidgetItem* it = list->item(i);
                const bool match = q.isEmpty() || it->text().contains(q, Qt::CaseInsensitive);
                it->setHidden(!match);
                if (match) anyVisible = true;
            }
            if (!q.isEmpty() && anyVisible) m_box->setCurrentIndex(g);
        }
    }
};

} // namespace merise
