#include "diagram.h"

#include <QApplication>
#include <QClipboard>
#include <QDataStream>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QGraphicsSceneContextMenuEvent>
#include <QGraphicsSceneMouseEvent>
#include <QHash>
#include <QImage>
#include <QInputDialog>
#include <QJsonDocument>
#include <QKeyEvent>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPdfWriter>
#include <QResizeEvent>
#include <QScrollBar>
#include <QSet>
#include <QSvgGenerator>
#include <QUuid>
#include <QVector>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

namespace merise {

// ---------------------------------------------------------------- SnapshotCommand
SnapshotCommand::SnapshotCommand(DiagramScene* s, const QString& label,
                                 const QJsonObject& before, const QJsonObject& after)
    : QUndoCommand(label), m_scene(s), m_before(before), m_after(after)
{
}

void SnapshotCommand::undo()
{
    m_scene->fromJson(m_before);
}

void SnapshotCommand::redo()
{
    if (m_first) {
        m_first = false;
        return;
    }
    m_scene->fromJson(m_after);
}

// ---------------------------------------------------------------- DiagramScene
DiagramScene::DiagramScene(QObject* parent)
    : QGraphicsScene(parent), undo(new QUndoStack(this))
{
    undo->setUndoLimit(100);
    ensureDefaultLayer();
    refreshAppearance();

    connect(this, &QGraphicsScene::selectionChanged, this, [this]() {
        if (m_restoring || m_groupSelecting) return;
        selectGroupMembers();
        emit modelChanged();
    });
}

DiagramScene::~DiagramScene()
{
    cancelTransientStates();
}

void DiagramScene::ensureDefaultLayer()
{
    if (layers.isEmpty()) {
        layers.append(Layer{QStringLiteral("default"), tr("Calque principal"), true, false});
        activeLayerId = QStringLiteral("default");
    } else if (!findLayer(activeLayerId)) {
        activeLayerId = layers.first().id;
    }
}

QRectF DiagramScene::pageRect() const
{
    const QSizeF sz = SettingsManager::instance().settings().pageSizePixels(96.0);
    const qreal w = qMax<qreal>(400.0, qRound(sz.width() / 20.0) * 20.0);
    const qreal h = qMax<qreal>(300.0, qRound(sz.height() / 20.0) * 20.0);
    return QRectF(-w / 2.0, -h / 2.0, w, h);
}

QRectF DiagramScene::contentBounds(qreal margin) const
{
    QRectF b;
    for (QGraphicsItem* it : items()) {
        if (!it || !it->isVisible()) continue;
        if (auto* s = dynamic_cast<ShapeItem*>(it)) {
            const QRectF sb = s->sceneBody();
            b = b.isNull() ? sb : b.united(sb);
        } else if (auto* l = dynamic_cast<LinkItem*>(it)) {
            const QRectF lb = l->sceneBoundingRect();
            if (!lb.isEmpty()) b = b.isNull() ? lb : b.united(lb);
        }
    }
    if (b.isNull()) return pageRect();
    return b.adjusted(-margin, -margin, margin, margin);
}

QPair<int, int> DiagramScene::pageGridDimensions(QRectF* outGridRect) const
{
    const QRectF base = pageRect();
    const qreal pw = base.width();
    const qreal ph = base.height();
    if (items().isEmpty()) {
        if (outGridRect) *outGridRect = base;
        return {1, 1};
    }

    const QRectF cb = contentBounds(24.0);
    // Compute integer tile indices relative to base.left() / base.top()
    const int minCol = int(std::floor((cb.left() - base.left()) / pw));
    const int maxCol = int(std::floor((cb.right() - base.left() - 0.001) / pw));
    const int minRow = int(std::floor((cb.top() - base.top()) / ph));
    const int maxRow = int(std::floor((cb.bottom() - base.top() - 0.001) / ph));

    const int cols = qMax(1, maxCol - minCol + 1);
    const int rows = qMax(1, maxRow - minRow + 1);
    if (outGridRect) {
        *outGridRect = QRectF(base.left() + minCol * pw,
                              base.top() + minRow * ph,
                              cols * pw,
                              rows * ph);
    }
    return {cols, rows};
}

void DiagramScene::ensureSceneBounds(const QRectF& extraRect, qreal margin)
{
    const QRectF minWorld = pageRect().adjusted(-1200.0, -900.0, 1200.0, 900.0);
    QRectF needed = minWorld;

    if (!items().isEmpty()) {
        needed = needed.united(contentBounds(margin));
    }
    if (!extraRect.isNull()) {
        needed = needed.united(extraRect.adjusted(-margin, -margin, margin, margin));
    }

    QRectF gridRect;
    pageGridDimensions(&gridRect);
    needed = needed.united(gridRect.adjusted(-400.0, -300.0, 400.0, 300.0));

    // Only expand (never abruptly shrink while the user is dragging!)
    const QRectF cur = sceneRect();
    if (cur.isNull()) {
        setSceneRect(needed);
    } else {
        const QRectF grown = cur.united(needed);
        if (grown != cur) setSceneRect(grown);
    }
}

void DiagramScene::fitPageToContent()
{
    if (items().isEmpty()) {
        setSceneRect(pageRect().adjusted(-1200.0, -900.0, 1200.0, 900.0));
        invalidate(QRectF(), QGraphicsScene::BackgroundLayer);
        return;
    }
    const QJsonObject before = toJson();
    const QRectF cb = contentBounds(0.0);
    const QPointF delta = pageRect().center() - cb.center();

    // Snap shift to grid so alignments stay crisp
    const int g = qMax(1, SettingsManager::instance().settings().gridSize);
    const QPointF snappedDelta(qRound(delta.x() / g) * g, qRound(delta.y() / g) * g);

    const bool oldSnap = snapSuspended();
    snapSuspended() = true;
    for (LinkItem* l : allLinks()) {
        if (l) l->aboutToChange();
    }
    for (ShapeItem* s : allShapes()) {
        if (s) s->moveBy(snappedDelta.x(), snappedDelta.y());
    }
    for (LinkItem* l : allLinks()) {
        if (l) l->update();
    }
    snapSuspended() = oldSnap;

    QRectF gridRect;
    pageGridDimensions(&gridRect);
    setSceneRect(gridRect.adjusted(-1200.0, -900.0, 1200.0, 900.0));
    invalidate(QRectF(), QGraphicsScene::BackgroundLayer);
    commit(tr("Ajuster la page au contenu"), before);
    emit statusMessage(tr("Schéma recentré sur la page."));
}

void DiagramScene::refreshAppearance()
{
    ensureSceneBounds();
    for (ShapeItem* s : allShapes()) {
        if (!s->customSized) {
            for (LinkItem* l : s->links) {
                if (l) l->aboutToChange();
            }
            s->autoSize();
            for (LinkItem* l : s->links) {
                if (l) l->update();
            }
        }
        s->update();
    }
    for (LinkItem* l : allLinks()) l->update();
    invalidate(QRectF(), QGraphicsScene::BackgroundLayer | QGraphicsScene::ForegroundLayer);
    update();
}

void DiagramScene::setTool(Tool t, Kind k, bool arrow)
{
    cancelTransientStates();
    tool = t;
    placeKind = k;
    arrowLinks = arrow;
    if (t != Pointer) clearSelection();
    for (QGraphicsView* v : views()) {
        if (v && v->viewport()) {
            v->viewport()->setCursor(t == Pointer ? Qt::ArrowCursor : Qt::CrossCursor);
        }
    }
    emit toolChanged(int(t));
}

int DiagramScene::nextUid()
{
    return m_nextUid++;
}

QList<ShapeItem*> DiagramScene::allShapes() const
{
    QList<ShapeItem*> out;
    const auto all = items(Qt::AscendingOrder);
    for (QGraphicsItem* it : all) {
        if (auto* s = dynamic_cast<ShapeItem*>(it)) out << s;
    }
    return out;
}

QList<ShapeItem*> DiagramScene::selectedShapes() const
{
    QList<ShapeItem*> out;
    for (QGraphicsItem* it : selectedItems()) {
        if (auto* s = dynamic_cast<ShapeItem*>(it)) out << s;
    }
    return out;
}

QList<LinkItem*> DiagramScene::allLinks() const
{
    QList<LinkItem*> out;
    const auto all = items(Qt::AscendingOrder);
    for (QGraphicsItem* it : all) {
        if (auto* l = dynamic_cast<LinkItem*>(it)) out << l;
    }
    return out;
}

QList<LinkItem*> DiagramScene::selectedLinks() const
{
    QList<LinkItem*> out;
    for (QGraphicsItem* it : selectedItems()) {
        if (auto* l = dynamic_cast<LinkItem*>(it)) out << l;
    }
    return out;
}

ShapeItem* DiagramScene::addShapeAt(Kind k, const QPointF& scenePos, const QString& customText)
{
    ensureDefaultLayer();
    const QString t = customText.isEmpty() ? defaultText(k) : customText;
    auto* s = new ShapeItem(k, t, nextUid());
    s->layerId = activeLayerId;
    addItem(s);
    const auto& st = SettingsManager::instance().settings();
    QPointF p = scenePos;
    if (st.snapToGrid && st.gridSize > 0) {
        const auto target = st.snapTarget == SnapTarget::TopLeft
            ? geom::SnapTarget::TopLeft : geom::SnapTarget::Center;
        const auto sn = geom::snapCenterForRect(
            geom::PointD{p.x(), p.y()}, geom::SizeD{s->size.width(), s->size.height()},
            st.gridSize, target);
        p = QPointF(sn.x, sn.y);
    }
    const bool old = snapSuspended();
    snapSuspended() = true;
    s->setPos(p);
    snapSuspended() = old;
    applyLayerStates();
    ensureSceneBounds(s->sceneBody(), 500.0);
    return s;
}

LinkItem* DiagramScene::addLink(ShapeItem* a, ShapeItem* b, bool arrow,
                                const QString& la, const QString& lb)
{
    if (!a || !b) return nullptr;
    auto* l = new LinkItem(a, b, arrow);
    l->la = la;
    l->lb = lb;
    l->layerId = activeLayerId;
    addItem(l);
    applyLayerStates();
    return l;
}

QJsonObject DiagramScene::toJson() const
{
    QJsonArray layerArr;
    for (const Layer& ly : layers) {
        QJsonObject lo;
        lo[QStringLiteral("id")] = ly.id;
        lo[QStringLiteral("name")] = ly.name;
        lo[QStringLiteral("visible")] = ly.visible;
        lo[QStringLiteral("locked")] = ly.locked;
        layerArr.append(lo);
    }

    QList<ShapeItem*> shapeList = allShapes();
    QHash<ShapeItem*, int> idxMap;
    QJsonArray sh;
    for (int i = 0; i < shapeList.size(); ++i) {
        ShapeItem* s = shapeList[i];
        idxMap.insert(s, i);
        QJsonObject o;
        o[QStringLiteral("id")] = s->uid;
        o[QStringLiteral("k")] = int(s->kind);
        o[QStringLiteral("x")] = s->x();
        o[QStringLiteral("y")] = s->y();
        o[QStringLiteral("w")] = s->size.width();
        o[QStringLiteral("h")] = s->size.height();
        o[QStringLiteral("cs")] = s->customSized;
        o[QStringLiteral("t")] = s->text;
        o[QStringLiteral("desc")] = s->description;
        if (!s->constraintCode.isEmpty()) o[QStringLiteral("cc")] = s->constraintCode;
        if (s->supportsStructuredAttrs() && !s->attributes.isEmpty()) {
            QJsonArray attrArr;
            for (const auto& a : s->attributes) attrArr.append(a.toJson());
            o[QStringLiteral("attrs")] = attrArr;
        }
        o[QStringLiteral("layer")] = s->layerId;
        o[QStringLiteral("group")] = s->groupId;
        o[QStringLiteral("lock")] = s->locked;
        o[QStringLiteral("z")] = s->zValue();
        sh.append(o);
    }

    QJsonArray ln;
    for (LinkItem* l : allLinks()) {
        const int ia = idxMap.value(l->a, -1);
        const int ib = idxMap.value(l->b, -1);
        if (ia < 0 || ib < 0) continue; // allows reflexive ia == ib
        QJsonObject o;
        o[QStringLiteral("a")] = ia;
        o[QStringLiteral("b")] = ib;
        o[QStringLiteral("la")] = l->la;
        o[QStringLiteral("lb")] = l->lb;
        if (!l->role.isEmpty()) o[QStringLiteral("role")] = l->role;
        o[QStringLiteral("style")] = int(l->style);
        if (l->relative) o[QStringLiteral("rel")] = true;
        o[QStringLiteral("arrow")] = l->arrow;
        o[QStringLiteral("layer")] = l->layerId;
        o[QStringLiteral("lock")] = l->locked;
        o[QStringLiteral("z")] = l->zValue();
        ln.append(o);
    }

    QJsonObject root;
    root[QStringLiteral("app")] = QStringLiteral("MeriseStudio");
    root[QStringLiteral("version")] = 3;
    root[QStringLiteral("activeLayer")] = activeLayerId;
    if (!sqlScript.isEmpty()) root[QStringLiteral("sqlScript")] = sqlScript;
    root[QStringLiteral("layers")] = layerArr;
    root[QStringLiteral("shapes")] = sh;
    root[QStringLiteral("links")] = ln;
    return root;
}

void DiagramScene::fromJson(const QJsonObject& obj)
{
    m_restoring = true;
    wipe();
    if (obj.contains(QStringLiteral("sqlScript"))) {
        sqlScript = obj.value(QStringLiteral("sqlScript")).toString();
    }

    layers.clear();
    const QJsonArray layerArr = obj.value(QStringLiteral("layers")).toArray();
    for (const QJsonValue& v : layerArr) {
        const QJsonObject lo = v.toObject();
        const QString id = lo.value(QStringLiteral("id")).toString();
        if (id.isEmpty()) continue;
        layers.append(Layer{
            id,
            lo.value(QStringLiteral("name")).toString(id),
            lo.value(QStringLiteral("visible")).toBool(true),
            lo.value(QStringLiteral("locked")).toBool(false)
        });
    }
    ensureDefaultLayer();
    const QString act = obj.value(QStringLiteral("activeLayer")).toString();
    if (!act.isEmpty() && findLayer(act)) activeLayerId = act;

    QList<ShapeItem*> shapeList;
    int maxUid = 0;
    const bool oldSnap = snapSuspended();
    snapSuspended() = true;

    const QJsonArray sh = obj.value(QStringLiteral("shapes")).toArray();
    for (const QJsonValue& v : sh) {
        const QJsonObject j = v.toObject();
        const int uid = j.value(QStringLiteral("id")).toInt(0);
        const int assignedUid = uid > 0 ? uid : nextUid();
        maxUid = qMax(maxUid, assignedUid);

        auto* s = new ShapeItem(Kind(qBound(0, j.value(QStringLiteral("k")).toInt(0), int(Kind::Constraint))),
                                j.value(QStringLiteral("t")).toString(),
                                assignedUid);
        if (j.contains(QStringLiteral("cc"))) {
            s->setConstraintCode(j.value(QStringLiteral("cc")).toString());
        }
        if (j.contains(QStringLiteral("attrs")) && s->supportsStructuredAttrs()) {
            QList<AttributeDef> parsed;
            const QJsonArray attrArr = j.value(QStringLiteral("attrs")).toArray();
            for (const QJsonValue& av : attrArr) parsed.append(AttributeDef::fromJson(av.toObject()));
            if (!parsed.isEmpty()) {
                s->attributes = parsed;
                s->syncTextFromAttributes(s->title());
                s->autoSize();
            }
        }
        if (j.value(QStringLiteral("cs")).toBool(false)) {
            const qreal w = j.value(QStringLiteral("w")).toDouble(s->size.width());
            const qreal h = j.value(QStringLiteral("h")).toDouble(s->size.height());
            const QSizeF minSz = s->minimumSize();
            s->size = QSizeF(qMax(minSz.width(), w), qMax(minSz.height(), h));
            s->customSized = true;
        }
        s->description = j.value(QStringLiteral("desc")).toString();
        const QString lid = j.value(QStringLiteral("layer")).toString(QStringLiteral("default"));
        s->layerId = findLayer(lid) ? lid : layers.first().id;
        s->groupId = j.value(QStringLiteral("group")).toString();
        s->setLocked(j.value(QStringLiteral("lock")).toBool(false));
        s->setZValue(j.value(QStringLiteral("z")).toDouble(0.0));
        s->setPos(j.value(QStringLiteral("x")).toDouble(0.0), j.value(QStringLiteral("y")).toDouble(0.0));
        addItem(s);
        shapeList << s;
    }
    m_nextUid = qMax(m_nextUid, maxUid + 1);

    const QJsonArray ln = obj.value(QStringLiteral("links")).toArray();
    for (const QJsonValue& v : ln) {
        const QJsonObject j = v.toObject();
        const int a = j.value(QStringLiteral("a")).toInt(-1);
        const int b = j.value(QStringLiteral("b")).toInt(-1);
        if (a < 0 || b < 0 || a >= shapeList.size() || b >= shapeList.size()) continue;
        auto* l = new LinkItem(shapeList[a], shapeList[b], j.value(QStringLiteral("arrow")).toBool(false));
        l->la = j.value(QStringLiteral("la")).toString();
        l->lb = j.value(QStringLiteral("lb")).toString();
        l->role = j.value(QStringLiteral("role")).toString();
        if (j.contains(QStringLiteral("style"))) {
            l->style = LinkStyle(qBound(0, j.value(QStringLiteral("style")).toInt(0), int(LinkStyle::Cif)));
        }
        l->relative = j.value(QStringLiteral("rel")).toBool(false);
        const QString lid = j.value(QStringLiteral("layer")).toString(QStringLiteral("default"));
        l->layerId = findLayer(lid) ? lid : layers.first().id;
        l->locked = j.value(QStringLiteral("lock")).toBool(false);
        l->setZValue(j.value(QStringLiteral("z")).toDouble(-10.0));
        addItem(l);
    }

    snapSuspended() = oldSnap;
    applyLayerStates();
    m_restoring = false;
    ensureSceneBounds();
    invalidate(QRectF(), QGraphicsScene::BackgroundLayer);
    emit layersChanged();
    emit modelChanged();
}

QJsonObject DiagramScene::selectionToJson() const
{
    const QList<ShapeItem*> sel = selectedShapes();
    QHash<ShapeItem*, int> idxMap;
    QJsonArray sh;
    for (int i = 0; i < sel.size(); ++i) {
        ShapeItem* s = sel[i];
        idxMap.insert(s, i);
        QJsonObject o;
        o[QStringLiteral("k")] = int(s->kind);
        o[QStringLiteral("x")] = s->x();
        o[QStringLiteral("y")] = s->y();
        o[QStringLiteral("w")] = s->size.width();
        o[QStringLiteral("h")] = s->size.height();
        o[QStringLiteral("cs")] = s->customSized;
        o[QStringLiteral("t")] = s->text;
        o[QStringLiteral("desc")] = s->description;
        if (!s->constraintCode.isEmpty()) o[QStringLiteral("cc")] = s->constraintCode;
        if (s->supportsStructuredAttrs() && !s->attributes.isEmpty()) {
            QJsonArray attrArr;
            for (const auto& a : s->attributes) attrArr.append(a.toJson());
            o[QStringLiteral("attrs")] = attrArr;
        }
        o[QStringLiteral("group")] = s->groupId;
        o[QStringLiteral("z")] = s->zValue();
        sh.append(o);
    }
    QJsonArray ln;
    for (LinkItem* l : allLinks()) {
        if (!idxMap.contains(l->a) || !idxMap.contains(l->b)) continue;
        QJsonObject o;
        o[QStringLiteral("a")] = idxMap[l->a];
        o[QStringLiteral("b")] = idxMap[l->b];
        o[QStringLiteral("la")] = l->la;
        o[QStringLiteral("lb")] = l->lb;
        if (!l->role.isEmpty()) o[QStringLiteral("role")] = l->role;
        o[QStringLiteral("style")] = int(l->style);
        if (l->relative) o[QStringLiteral("rel")] = true;
        o[QStringLiteral("arrow")] = l->arrow;
        ln.append(o);
    }
    QJsonObject out;
    out[QStringLiteral("app")] = QStringLiteral("MeriseStudioSelection");
    out[QStringLiteral("shapes")] = sh;
    out[QStringLiteral("links")] = ln;
    return out;
}

void DiagramScene::pasteFromJson(const QJsonObject& obj, const QPointF& offset)
{
    const QJsonArray sh = obj.value(QStringLiteral("shapes")).toArray();
    if (sh.isEmpty()) return;

    const QJsonObject before = toJson();
    clearSelection();

    QHash<QString, QString> groupRemap;
    QList<ShapeItem*> created;
    const bool oldSnap = snapSuspended();
    snapSuspended() = true;

    for (const QJsonValue& v : sh) {
        const QJsonObject j = v.toObject();
        auto* s = new ShapeItem(Kind(qBound(0, j.value(QStringLiteral("k")).toInt(0), int(Kind::Constraint))),
                                j.value(QStringLiteral("t")).toString(),
                                nextUid());
        if (j.contains(QStringLiteral("cc"))) {
            s->setConstraintCode(j.value(QStringLiteral("cc")).toString());
        }
        if (j.contains(QStringLiteral("attrs")) && s->supportsStructuredAttrs()) {
            QList<AttributeDef> parsed;
            for (const QJsonValue& av : j.value(QStringLiteral("attrs")).toArray()) {
                parsed.append(AttributeDef::fromJson(av.toObject()));
            }
            if (!parsed.isEmpty()) {
                s->attributes = parsed;
                s->syncTextFromAttributes(s->title());
                s->autoSize();
            }
        }
        if (j.value(QStringLiteral("cs")).toBool(false)) {
            s->size = QSizeF(j.value(QStringLiteral("w")).toDouble(s->size.width()),
                             j.value(QStringLiteral("h")).toDouble(s->size.height()));
            s->customSized = true;
        }
        s->description = j.value(QStringLiteral("desc")).toString();
        s->layerId = activeLayerId;
        const QString oldGroup = j.value(QStringLiteral("group")).toString();
        if (!oldGroup.isEmpty()) {
            if (!groupRemap.contains(oldGroup)) {
                groupRemap.insert(oldGroup, QUuid::createUuid().toString(QUuid::WithoutBraces));
            }
            s->groupId = groupRemap[oldGroup];
        }
        s->setZValue(j.value(QStringLiteral("z")).toDouble(0.0));
        s->setPos(j.value(QStringLiteral("x")).toDouble(0.0) + offset.x(),
                  j.value(QStringLiteral("y")).toDouble(0.0) + offset.y());
        addItem(s);
        s->setSelected(true);
        created << s;
    }

    const QJsonArray ln = obj.value(QStringLiteral("links")).toArray();
    for (const QJsonValue& v : ln) {
        const QJsonObject j = v.toObject();
        const int a = j.value(QStringLiteral("a")).toInt(-1);
        const int b = j.value(QStringLiteral("b")).toInt(-1);
        if (a < 0 || b < 0 || a >= created.size() || b >= created.size()) continue;
        auto* l = new LinkItem(created[a], created[b], j.value(QStringLiteral("arrow")).toBool(false));
        l->la = j.value(QStringLiteral("la")).toString();
        l->lb = j.value(QStringLiteral("lb")).toString();
        l->role = j.value(QStringLiteral("role")).toString();
        if (j.contains(QStringLiteral("style"))) {
            l->style = LinkStyle(qBound(0, j.value(QStringLiteral("style")).toInt(0), int(LinkStyle::Cif)));
        }
        l->relative = j.value(QStringLiteral("rel")).toBool(false);
        l->layerId = activeLayerId;
        addItem(l);
        l->setSelected(true);
    }

    snapSuspended() = oldSnap;
    applyLayerStates();
    commit(tr("Coller"), before);
}

void DiagramScene::cancelTransientStates()
{
    m_pendingDrag = false;
    m_dragRecorded = false;
    m_dragLead = nullptr;
    m_activeGuides.clear();
    if (m_rubberLine) {
        delete m_rubberLine;
        m_rubberLine = nullptr;
    }
    m_connectFrom = nullptr;
    m_tempPortConnect = false;
    m_resizeTarget = nullptr;
    m_resizeHandle = HandlePos::None;
    m_dropPreviewActive = false;
}

void DiagramScene::wipe()
{
    cancelTransientStates();
    // Delete links first for deterministic teardown (even though ~ShapeItem is now null-safe)
    const QList<LinkItem*> ln = allLinks();
    for (LinkItem* l : ln) delete l;
    clear();
}

void DiagramScene::commit(const QString& label, const QJsonObject& before)
{
    const QJsonObject after = toJson();
    if (after == before) return;
    undo->push(new SnapshotCommand(this, label, before, after));
    ensureSceneBounds();
    invalidate(QRectF(), QGraphicsScene::BackgroundLayer);
    emit modelChanged();
}

void DiagramScene::removeSelected()
{
    const auto sel = selectedItems();
    if (sel.isEmpty()) return;
    const QJsonObject before = toJson();
    QSet<LinkItem*> deadLinks;
    QList<ShapeItem*> deadShapes;
    for (QGraphicsItem* it : sel) {
        if (auto* s = dynamic_cast<ShapeItem*>(it)) {
            if (s->locked) continue;
            deadShapes << s;
            for (LinkItem* l : s->links) {
                if (l) deadLinks << l;
            }
        } else if (auto* l = dynamic_cast<LinkItem*>(it)) {
            if (!l->locked) deadLinks << l;
        }
    }
    if (deadLinks.isEmpty() && deadShapes.isEmpty()) {
        emit statusMessage(tr("Les éléments sélectionnés sont verrouillés."));
        return;
    }
    for (LinkItem* l : deadLinks) delete l;
    qDeleteAll(deadShapes);
    commit(tr("Supprimer"), before);
}

void DiagramScene::copySelected()
{
    const QJsonObject sel = selectionToJson();
    if (sel.value(QStringLiteral("shapes")).toArray().isEmpty()) {
        emit statusMessage(tr("Sélectionnez au moins une forme à copier."));
        return;
    }
    const QByteArray bytes = QJsonDocument(sel).toJson(QJsonDocument::Compact);
    auto* mime = new QMimeData;
    mime->setData(QString::fromLatin1(kItemsMimeType), bytes);
    mime->setText(QString::fromUtf8(bytes));
    QApplication::clipboard()->setMimeData(mime);
    emit statusMessage(tr("%1 élément(s) copié(s).").arg(sel.value(QStringLiteral("shapes")).toArray().size()));
}

void DiagramScene::cutSelected()
{
    if (selectedShapes().isEmpty()) return;
    copySelected();
    removeSelected();
}

void DiagramScene::paste()
{
    const QMimeData* mime = QApplication::clipboard()->mimeData();
    if (!mime) return;
    QByteArray raw;
    if (mime->hasFormat(QString::fromLatin1(kItemsMimeType))) {
        raw = mime->data(QString::fromLatin1(kItemsMimeType));
    } else if (mime->hasText()) {
        raw = mime->text().toUtf8();
    }
    if (raw.isEmpty()) return;
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(raw, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) return;
    const QJsonObject obj = doc.object();
    if (obj.value(QStringLiteral("app")).toString() != QStringLiteral("MeriseStudioSelection")) return;
    pasteFromJson(obj, QPointF(24.0, 24.0));
}

void DiagramScene::duplicateSelected()
{
    const QJsonObject sel = selectionToJson();
    if (sel.value(QStringLiteral("shapes")).toArray().isEmpty()) return;
    pasteFromJson(sel, QPointF(30.0, 30.0));
}

void DiagramScene::selectAllItems()
{
    m_groupSelecting = true;
    for (QGraphicsItem* it : items()) {
        if (it->isVisible()) it->setSelected(true);
    }
    m_groupSelecting = false;
    emit modelChanged();
}

void DiagramScene::groupSelected()
{
    const QList<ShapeItem*> shapes = selectedShapes();
    if (shapes.size() < 2) {
        emit statusMessage(tr("Sélectionnez au moins 2 formes pour les grouper."));
        return;
    }
    const QJsonObject before = toJson();
    const QString gid = QUuid::createUuid().toString(QUuid::WithoutBraces);
    for (ShapeItem* s : shapes) s->groupId = gid;
    commit(tr("Grouper"), before);
    emit statusMessage(tr("%1 formes groupées.").arg(shapes.size()));
}

void DiagramScene::ungroupSelected()
{
    const QList<ShapeItem*> shapes = selectedShapes();
    bool any = false;
    const QJsonObject before = toJson();
    for (ShapeItem* s : shapes) {
        if (!s->groupId.isEmpty()) {
            s->groupId.clear();
            any = true;
        }
    }
    if (!any) {
        emit statusMessage(tr("Aucun groupe dans la sélection."));
        return;
    }
    commit(tr("Dégrouper"), before);
    emit statusMessage(tr("Sélection dégroupée."));
}

void DiagramScene::toggleLockSelected()
{
    const QList<ShapeItem*> shapes = selectedShapes();
    if (shapes.isEmpty()) return;
    const QJsonObject before = toJson();
    const bool newLock = !shapes.first()->locked;
    for (ShapeItem* s : shapes) s->setLocked(newLock);
    commit(newLock ? tr("Verrouiller") : tr("Déverrouiller"), before);
    emit statusMessage(newLock ? tr("Éléments verrouillés.") : tr("Éléments déverrouillés."));
}

void DiagramScene::resetAutoSizeSelected()
{
    const QList<ShapeItem*> shapes = selectedShapes();
    if (shapes.isEmpty()) return;
    const QJsonObject before = toJson();
    for (ShapeItem* s : shapes) {
        for (LinkItem* l : s->links) if (l) l->aboutToChange();
        s->autoSize();
        for (LinkItem* l : s->links) if (l) l->update();
    }
    commit(tr("Taille automatique"), before);
}

void DiagramScene::alignSelected(geom::AlignMode mode)
{
    QList<ShapeItem*> shapes;
    for (ShapeItem* s : selectedShapes()) if (!s->locked) shapes << s;
    if (shapes.size() < 2) {
        emit statusMessage(tr("Sélectionnez au moins 2 formes non verrouillées pour aligner."));
        return;
    }
    const QJsonObject before = toJson();
    std::vector<geom::RectD> rects;
    rects.reserve(size_t(shapes.size()));
    for (ShapeItem* s : shapes) {
        const QRectF b = s->sceneBody();
        rects.push_back(geom::RectD{b.x(), b.y(), b.width(), b.height()});
    }
    const auto centers = geom::computeAlignedCenters(rects, mode);
    const bool oldSnap = snapSuspended();
    snapSuspended() = true;
    for (int i = 0; i < shapes.size(); ++i) {
        shapes[i]->setPos(centers[size_t(i)].x, centers[size_t(i)].y);
    }
    snapSuspended() = oldSnap;
    commit(tr("Aligner"), before);
    emit statusMessage(tr("%1 formes alignées.").arg(shapes.size()));
}

void DiagramScene::distributeSelected(geom::DistributeMode mode)
{
    QList<ShapeItem*> shapes;
    for (ShapeItem* s : selectedShapes()) if (!s->locked) shapes << s;
    if (shapes.size() < 3) {
        emit statusMessage(tr("Sélectionnez au moins 3 formes non verrouillées pour distribuer."));
        return;
    }
    const QJsonObject before = toJson();
    std::vector<geom::RectD> rects;
    rects.reserve(size_t(shapes.size()));
    for (ShapeItem* s : shapes) {
        const QRectF b = s->sceneBody();
        rects.push_back(geom::RectD{b.x(), b.y(), b.width(), b.height()});
    }
    const auto centers = geom::computeDistributedCenters(rects, mode);
    const bool oldSnap = snapSuspended();
    snapSuspended() = true;
    for (int i = 0; i < shapes.size(); ++i) {
        shapes[i]->setPos(centers[size_t(i)].x, centers[size_t(i)].y);
    }
    snapSuspended() = oldSnap;
    commit(tr("Distribuer"), before);
    emit statusMessage(tr("%1 formes distribuées.").arg(shapes.size()));
}

void DiagramScene::matchSizeSelected(geom::MatchSizeMode mode)
{
    QList<ShapeItem*> shapes;
    for (ShapeItem* s : selectedShapes()) if (!s->locked) shapes << s;
    if (shapes.size() < 2) {
        emit statusMessage(tr("Sélectionnez au moins 2 formes non verrouillées."));
        return;
    }
    const QJsonObject before = toJson();
    std::vector<geom::RectD> rects;
    rects.reserve(size_t(shapes.size()));
    for (ShapeItem* s : shapes) {
        const QRectF b = s->sceneBody();
        rects.push_back(geom::RectD{b.x(), b.y(), b.width(), b.height()});
    }
    const auto sizes = geom::computeMatchedSizes(rects, mode);
    for (int i = 0; i < shapes.size(); ++i) {
        ShapeItem* s = shapes[i];
        s->aboutToChange();
        for (LinkItem* l : s->links) if (l) l->aboutToChange();
        s->size = QSizeF(sizes[size_t(i)].w, sizes[size_t(i)].h);
        s->customSized = true;
        s->update();
        for (LinkItem* l : s->links) if (l) l->update();
    }
    commit(tr("Uniformiser la taille"), before);
    emit statusMessage(tr("Taille uniformisée sur %1 formes.").arg(shapes.size()));
}

void DiagramScene::zOrderSelected(ZOrderMode mode)
{
    const QList<ShapeItem*> shapes = selectedShapes();
    if (shapes.isEmpty()) return;
    const QJsonObject before = toJson();
    qreal minZ = 0.0, maxZ = 0.0;
    for (ShapeItem* s : allShapes()) {
        minZ = qMin(minZ, s->zValue());
        maxZ = qMax(maxZ, s->zValue());
    }
    for (ShapeItem* s : shapes) {
        switch (mode) {
        case BringToFront: s->setZValue(maxZ + 1.0); break;
        case BringForward: s->setZValue(s->zValue() + 1.0); break;
        case SendBackward: s->setZValue(s->zValue() - 1.0); break;
        case SendToBack:   s->setZValue(minZ - 1.0); break;
        }
    }
    commit(tr("Ordre de superposition"), before);
}

void DiagramScene::autoLayout()
{
    const QList<ShapeItem*> shapes = allShapes();
    if (shapes.size() < 2) {
        emit statusMessage(tr("Il faut au moins 2 formes pour auto-agencer le schéma."));
        return;
    }
    const QJsonObject before = toJson();

    std::vector<layout::Node> nodes;
    nodes.reserve(size_t(shapes.size()));
    QHash<ShapeItem*, size_t> idxMap;
    for (int i = 0; i < shapes.size(); ++i) {
        ShapeItem* s = shapes[i];
        idxMap.insert(s, size_t(i));
        nodes.push_back(layout::Node{s->x(), s->y(), s->size.width(), s->size.height(),
                                     s->kind == Kind::Inheritance ? 1 : 0});
    }

    std::vector<layout::Edge> edges;
    for (LinkItem* l : allLinks()) {
        if (!l || !idxMap.contains(l->a) || !idxMap.contains(l->b) || l->a == l->b) continue;
        const bool directed = (l->style == LinkStyle::Inheritance || l->arrow
                               || l->a->kind == Kind::Inheritance || l->b->kind == Kind::Inheritance);
        edges.push_back(layout::Edge{idxMap[l->a], idxMap[l->b], directed});
    }

    layout::Options opts;
    opts.spacingX = 80.0;
    opts.spacingY = 70.0;
    const auto placed = layout::computeAutoLayout(nodes, edges, opts);

    const bool oldSnap = snapSuspended();
    snapSuspended() = true;
    for (int i = 0; i < shapes.size(); ++i) {
        if (!shapes[i]->locked) {
            shapes[i]->setPos(qRound(placed[size_t(i)].x / 10.0) * 10.0,
                              qRound(placed[size_t(i)].y / 10.0) * 10.0);
        }
    }
    snapSuspended() = oldSnap;
    commit(tr("Auto-agencer"), before);
    emit statusMessage(tr("Schéma réorganisé automatiquement (%1 formes).").arg(shapes.size()));
}

// ---------------------------------------------------------------- Layers
Layer* DiagramScene::findLayer(const QString& id)
{
    for (Layer& ly : layers) if (ly.id == id) return &ly;
    return nullptr;
}

const Layer* DiagramScene::findLayer(const QString& id) const
{
    for (const Layer& ly : layers) if (ly.id == id) return &ly;
    return nullptr;
}

QString DiagramScene::addLayer(const QString& name)
{
    const QJsonObject before = toJson();
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString finalName = name.trimmed().isEmpty()
        ? tr("Calque %1").arg(layers.size() + 1) : name.trimmed();
    layers.append(Layer{id, finalName, true, false});
    activeLayerId = id;
    commit(tr("Ajouter un calque"), before);
    emit layersChanged();
    return id;
}

bool DiagramScene::removeLayer(const QString& id, bool deleteShapes)
{
    if (layers.size() <= 1) return false;
    int idx = -1;
    for (int i = 0; i < layers.size(); ++i) if (layers[i].id == id) idx = i;
    if (idx < 0) return false;

    const QJsonObject before = toJson();
    const QString fallback = layers[idx == 0 ? 1 : 0].id;
    if (deleteShapes) {
        QSet<ShapeItem*> victims;
        for (ShapeItem* s : allShapes()) {
            if (s->layerId == id) victims.insert(s);
        }
        for (LinkItem* l : allLinks()) {
            if (l->layerId == id || victims.contains(l->a) || victims.contains(l->b)) {
                if (l->a) l->a->links.removeAll(l);
                if (l->b) l->b->links.removeAll(l);
                removeItem(l);
                delete l;
            }
        }
        for (ShapeItem* s : victims) {
            removeItem(s);
            delete s;
        }
    } else {
        for (ShapeItem* s : allShapes()) if (s->layerId == id) s->layerId = fallback;
        for (LinkItem* l : allLinks()) if (l->layerId == id) l->layerId = fallback;
    }
    layers.removeAt(idx);
    if (activeLayerId == id) activeLayerId = fallback;
    applyLayerStates();
    commit(tr("Supprimer un calque"), before);
    emit layersChanged();
    return true;
}

void DiagramScene::renameLayer(const QString& id, const QString& newName)
{
    Layer* ly = findLayer(id);
    if (!ly || newName.trimmed().isEmpty()) return;
    const QJsonObject before = toJson();
    ly->name = newName.trimmed();
    commit(tr("Renommer le calque"), before);
    emit layersChanged();
}

void DiagramScene::setLayerVisible(const QString& id, bool visible)
{
    Layer* ly = findLayer(id);
    if (!ly || ly->visible == visible) return;
    const QJsonObject before = toJson();
    ly->visible = visible;
    applyLayerStates();
    commit(visible ? tr("Afficher le calque") : tr("Masquer le calque"), before);
    emit layersChanged();
}

void DiagramScene::setLayerLocked(const QString& id, bool locked)
{
    Layer* ly = findLayer(id);
    if (!ly || ly->locked == locked) return;
    const QJsonObject before = toJson();
    ly->locked = locked;
    applyLayerStates();
    commit(locked ? tr("Verrouiller le calque") : tr("Déverrouiller le calque"), before);
    emit layersChanged();
}

void DiagramScene::isolateLayer(const QString& id)
{
    if (!findLayer(id)) return;
    const QJsonObject before = toJson();
    for (Layer& ly : layers) ly.visible = (ly.id == id);
    activeLayerId = id;
    applyLayerStates();
    commit(tr("Isoler le calque"), before);
    emit layersChanged();
}

void DiagramScene::showAllLayers()
{
    const QJsonObject before = toJson();
    for (Layer& ly : layers) ly.visible = true;
    applyLayerStates();
    commit(tr("Afficher tous les calques"), before);
    emit layersChanged();
}

void DiagramScene::moveSelectedToLayer(const QString& layerId)
{
    if (!findLayer(layerId)) return;
    const QList<ShapeItem*> shapes = selectedShapes();
    const QList<LinkItem*> selLinks = selectedLinks();
    if (shapes.isEmpty() && selLinks.isEmpty()) return;
    const QJsonObject before = toJson();
    QSet<ShapeItem*> moved(shapes.begin(), shapes.end());
    for (ShapeItem* s : shapes) s->layerId = layerId;
    for (LinkItem* l : allLinks()) {
        if (selLinks.contains(l) || (moved.contains(l->a) && moved.contains(l->b))) {
            l->layerId = layerId;
        }
    }
    applyLayerStates();
    commit(tr("Déplacer vers le calque"), before);
    emit layersChanged();
}

void DiagramScene::setActiveLayer(const QString& layerId)
{
    if (!findLayer(layerId)) return;
    activeLayerId = layerId;
    emit layersChanged();
}

void DiagramScene::applyLayerStates()
{
    for (ShapeItem* s : allShapes()) {
        const Layer* ly = findLayer(s->layerId);
        const bool vis = ly ? ly->visible : true;
        const bool lock = s->locked || (ly ? ly->locked : false);
        s->setVisible(vis);
        s->setFlag(QGraphicsItem::ItemIsMovable, !lock);
        if (!vis && s->isSelected()) s->setSelected(false);
    }
    for (LinkItem* l : allLinks()) {
        const Layer* ly = findLayer(l->layerId);
        const bool vis = (ly ? ly->visible : true) && l->a && l->b && l->a->isVisible() && l->b->isVisible();
        l->setVisible(vis);
        if (!vis && l->isSelected()) l->setSelected(false);
    }
    update();
}

void DiagramScene::applyShapeProperties(ShapeItem* s, const QString& text, const QString& description,
                                        const QPointF& pos, const QSizeF& size, bool locked,
                                        const QString& layerId, bool recordUndo)
{
    if (!s) return;
    const QJsonObject before = recordUndo ? toJson() : QJsonObject();
    const bool textChanged = (s->text != text);
    s->aboutToChange();
    for (LinkItem* l : s->links) if (l) l->aboutToChange();
    s->text = text;
    if (s->supportsStructuredAttrs()) s->syncAttributesFromText();
    if (s->kind == Kind::Inheritance || s->kind == Kind::Constraint) s->constraintCode = text.trimmed().toUpper();
    s->description = description;
    const QSizeF minSz = s->minimumSize();
    if (size != s->size) {
        s->size = QSizeF(qMax(minSz.width(), size.width()), qMax(minSz.height(), size.height()));
        s->customSized = true;
    } else if (textChanged && !s->customSized) {
        s->autoSize();
    }
    const bool oldSnap = snapSuspended();
    snapSuspended() = true;
    s->setPos(pos);
    snapSuspended() = oldSnap;
    s->setLocked(locked);
    if (findLayer(layerId)) s->layerId = layerId;
    applyLayerStates();
    s->update();
    for (LinkItem* l : s->links) if (l) l->update();
    if (recordUndo) commit(tr("Modifier les propriétés"), before);
    else emit modelChanged();
}

void DiagramScene::applyLinkProperties(LinkItem* l, const QString& la, const QString& lb,
                                       bool arrow, bool recordUndo)
{
    if (!l) return;
    const QJsonObject before = recordUndo ? toJson() : QJsonObject();
    l->la = la.trimmed();
    l->lb = lb.trimmed();
    l->arrow = arrow;
    l->update();
    if (recordUndo) commit(tr("Modifier la liaison"), before);
    else emit modelChanged();
}

void DiagramScene::applyShapeStructuredProperties(ShapeItem* s, const QString& title,
                                                  const QList<AttributeDef>& attrs,
                                                  const QString& constraintCode,
                                                  const QString& description,
                                                  const QPointF& pos, const QSizeF& size,
                                                  bool locked, const QString& layerId,
                                                  bool recordUndo)
{
    if (!s) return;
    const QJsonObject before = recordUndo ? toJson() : QJsonObject();
    s->aboutToChange();
    for (LinkItem* l : s->links) if (l) l->aboutToChange();

    const QString prevText = s->text;
    s->description = description;
    if (s->kind == Kind::Inheritance || s->kind == Kind::Constraint) {
        s->setConstraintCode(constraintCode);
    } else if (s->supportsStructuredAttrs()) {
        s->attributes = attrs;
        s->syncTextFromAttributes(title);
    } else {
        s->text = title.trimmed().isEmpty() ? s->text : title;
    }

    const QSizeF minSz = s->minimumSize();
    if (size != s->size) {
        s->size = QSizeF(qMax(minSz.width(), size.width()), qMax(minSz.height(), size.height()));
        s->customSized = true;
    } else if (s->text != prevText && !s->customSized) {
        s->autoSize();
    }

    const bool oldSnap = snapSuspended();
    snapSuspended() = true;
    s->setPos(pos);
    snapSuspended() = oldSnap;
    s->setLocked(locked);
    if (findLayer(layerId)) s->layerId = layerId;
    applyLayerStates();
    s->update();
    for (LinkItem* l : s->links) if (l) l->update();
    if (recordUndo) commit(tr("Modifier les propriétés"), before);
    else emit modelChanged();
}

void DiagramScene::applyLinkExtendedProperties(LinkItem* l, const QString& la, const QString& lb,
                                               const QString& role, LinkStyle style, bool relative,
                                               bool recordUndo)
{
    if (!l) return;
    const QJsonObject before = recordUndo ? toJson() : QJsonObject();
    l->aboutToChange();
    l->la = la.trimmed();
    l->lb = lb.trimmed();
    l->role = role.trimmed();
    l->style = style;
    l->relative = relative;
    l->arrow = (style == LinkStyle::Arrow || style == LinkStyle::Inheritance);
    l->update();
    if (recordUndo) commit(tr("Modifier la liaison"), before);
    else emit modelChanged();
}

// ---------------------------------------------------------------- Exports
bool DiagramScene::exportToPng(const QString& path)
{
    if (items().isEmpty()) return false;
    clearSelection();
    const QRectF r = contentBounds(24.0);
    QImage img((r.size() * 2).toSize(), QImage::Format_ARGB32);
    img.fill(Qt::white);
    exporting = true;
    ShapeItem::isExportingFlag() = true;
    {
        QPainter pt(&img);
        pt.setRenderHint(QPainter::Antialiasing);
        render(&pt, QRectF(), r);
    }
    ShapeItem::isExportingFlag() = false;
    exporting = false;
    return img.save(path);
}

bool DiagramScene::exportToPdf(const QString& path, PdfExportMode mode)
{
    if (items().isEmpty()) return false;
    clearSelection();
    const QRectF r = contentBounds(24.0);
    if (r.isEmpty()) return false;

    exporting = true;
    ShapeItem::isExportingFlag() = true;
    bool ok = false;
    {
        QPdfWriter writer(path);
        const auto& st = SettingsManager::instance().settings();
        writer.setPageLayout(st.pageLayout());
        writer.setResolution(300); // Crisp 300 DPI with pixelSize fonts (Bug 1 FIX)
        writer.setTitle(QStringLiteral("Schéma Merise"));
        writer.setCreator(QStringLiteral("Merise Studio"));

        QPainter pt(&writer);
        if (pt.isActive()) {
            pt.setRenderHint(QPainter::Antialiasing, true);
            pt.setRenderHint(QPainter::TextAntialiasing, true);
            const QRectF target(0, 0, writer.width(), writer.height());

            if (mode == PdfExportMode::MultiPage) {
                QRectF gridRect;
                const QPair<int, int> dims = pageGridDimensions(&gridRect);
                const QRectF base = pageRect();
                const qreal pw = base.width();
                const qreal ph = base.height();
                bool firstPage = true;
                for (int row = 0; row < dims.second; ++row) {
                    for (int col = 0; col < dims.first; ++col) {
                        if (!firstPage) writer.newPage();
                        firstPage = false;
                        const QRectF tile(gridRect.left() + col * pw,
                                          gridRect.top() + row * ph,
                                          pw, ph);
                        render(&pt, target, tile, Qt::KeepAspectRatio);
                    }
                }
            } else {
                render(&pt, target, r, Qt::KeepAspectRatio);
            }
            ok = true;
        }
    }
    ShapeItem::isExportingFlag() = false;
    exporting = false;
    return ok;
}

bool DiagramScene::exportToSvg(const QString& path)
{
    if (items().isEmpty()) return false;
    clearSelection();
    const QRectF r = contentBounds(24.0);
    if (r.isEmpty()) return false;

    exporting = true;
    ShapeItem::isExportingFlag() = true;
    {
        QSvgGenerator gen;
        gen.setFileName(path);
        const QSize sz(qMax(1, qRound(r.width())), qMax(1, qRound(r.height())));
        gen.setSize(sz);
        gen.setViewBox(QRectF(0, 0, sz.width(), sz.height()));
        gen.setTitle(QStringLiteral("Schéma Merise"));
        gen.setDescription(QStringLiteral("Exporté depuis Merise Studio"));
        gen.setResolution(96);

        QPainter pt(&gen);
        pt.setRenderHint(QPainter::Antialiasing, true);
        pt.setRenderHint(QPainter::TextAntialiasing, true);
        render(&pt, QRectF(0, 0, sz.width(), sz.height()), r, Qt::KeepAspectRatio);
    }
    ShapeItem::isExportingFlag() = false;
    exporting = false;
    return true;
}

void DiagramScene::setDropPreview(bool active, Kind kind, const QPointF& pos)
{
    m_dropPreviewActive = active;
    m_dropPreviewKind = kind;
    m_dropPreviewPos = snapPoint(pos);
    invalidate(QRectF(), QGraphicsScene::ForegroundLayer);
}

// ---------------------------------------------------------------- Events
ShapeItem* DiagramScene::shapeAt(const QPointF& pt) const
{
    const auto list = items(pt);
    for (QGraphicsItem* it : list) {
        if (auto* s = dynamic_cast<ShapeItem*>(it)) {
            if (s->isVisible()) return s;
        }
    }
    return nullptr;
}

QPointF DiagramScene::snapPoint(const QPointF& p) const
{
    const auto& st = SettingsManager::instance().settings();
    if (!st.snapToGrid || st.gridSize <= 0) return p;
    return QPointF(geom::snapValue(p.x(), st.gridSize), geom::snapValue(p.y(), st.gridSize));
}

QWidget* DiagramScene::dlgParent() const
{
    return views().value(0);
}

void DiagramScene::selectGroupMembers()
{
    QSet<QString> gids;
    for (ShapeItem* s : selectedShapes()) {
        if (!s->groupId.isEmpty()) gids.insert(s->groupId);
    }
    if (gids.isEmpty()) return;
    m_groupSelecting = true;
    for (ShapeItem* s : allShapes()) {
        if (s->isVisible() && gids.contains(s->groupId) && !s->isSelected()) {
            s->setSelected(true);
        }
    }
    m_groupSelecting = false;
}

void DiagramScene::updateCursorForPos(const QPointF& scenePos)
{
    QGraphicsView* v = views().value(0);
    if (!v || !v->viewport()) return;
    if (tool != Pointer) {
        v->viewport()->setCursor(Qt::CrossCursor);
        return;
    }
    for (ShapeItem* s : selectedShapes()) {
        const HandlePos hp = s->hitResizeHandle(scenePos);
        if (hp != HandlePos::None) {
            Qt::CursorShape cur = Qt::ArrowCursor;
            switch (hp) {
            case HandlePos::TopLeft:
            case HandlePos::BottomRight: cur = Qt::SizeFDiagCursor; break;
            case HandlePos::TopRight:
            case HandlePos::BottomLeft:  cur = Qt::SizeBDiagCursor; break;
            case HandlePos::Top:
            case HandlePos::Bottom:      cur = Qt::SizeVerCursor; break;
            case HandlePos::Left:
            case HandlePos::Right:       cur = Qt::SizeHorCursor; break;
            case HandlePos::None:        break;
            }
            v->viewport()->setCursor(cur);
            return;
        }
    }
    for (ShapeItem* s : allShapes()) {
        if (s->isVisible() && s->hitPort(scenePos) != PortPos::None) {
            v->viewport()->setCursor(Qt::CrossCursor);
            return;
        }
    }
    v->viewport()->setCursor(Qt::ArrowCursor);
}

void DiagramScene::mousePressEvent(QGraphicsSceneMouseEvent* e)
{
    if (e->button() != Qt::LeftButton) {
        QGraphicsScene::mousePressEvent(e);
        return;
    }

    if (tool == Place) {
        const QJsonObject before = toJson();
        ShapeItem* s = addShapeAt(placeKind, e->scenePos());
        commit(tr("Ajouter %1").arg(kindLabel(placeKind)), before);
        setTool(Pointer);
        s->setSelected(true);
        return;
    }

    if (tool == Connect) {
        m_connectFrom = shapeAt(e->scenePos());
        if (m_connectFrom) {
            const ThemePalette pal = SettingsManager::instance().activePalette();
            m_rubberLine = addLine(QLineF(m_connectFrom->pos(), e->scenePos()),
                                   QPen(pal.accent, 1.8, Qt::DashLine));
            m_rubberLine->setZValue(1000.0);
        }
        return;
    }

    // Check resize handles on selected shapes first
    for (ShapeItem* s : selectedShapes()) {
        const HandlePos hp = s->hitResizeHandle(e->scenePos());
        if (hp != HandlePos::None) {
            m_resizeTarget = s;
            m_resizeHandle = hp;
            m_resizeStartRect = s->sceneBody();
            m_resizeStartMouse = e->scenePos();
            m_beforeAction = toJson();
            return;
        }
    }

    // Check connection ports (always-accessible Liaison directly from shapes!)
    for (ShapeItem* s : allShapes()) {
        if (!s->isVisible()) continue;
        if (s->hitPort(e->scenePos()) != PortPos::None) {
            m_connectFrom = s;
            m_tempPortConnect = true;
            const ThemePalette pal = SettingsManager::instance().activePalette();
            m_rubberLine = addLine(QLineF(s->pos(), e->scenePos()),
                                   QPen(pal.accent, 1.8, Qt::DashLine));
            m_rubberLine->setZValue(1000.0);
            return;
        }
    }

    // Prepare lazy drag tracking (Bug 4 fix: DO NOT serialize graph on empty clicks!)
    m_pendingDrag = (shapeAt(e->scenePos()) != nullptr);
    m_dragRecorded = false;
    m_dragLead = shapeAt(e->scenePos());
    m_dragStartMouse = e->scenePos();

    QGraphicsScene::mousePressEvent(e);
}

void DiagramScene::mouseMoveEvent(QGraphicsSceneMouseEvent* e)
{
    emit cursorMoved(e->scenePos());

    // Live connection rubber band
    if (m_rubberLine && m_connectFrom) {
        m_rubberLine->setLine(QLineF(m_connectFrom->pos(), e->scenePos()));
        return;
    }

    // Live shape resize via handles
    if (m_resizeTarget && m_resizeHandle != HandlePos::None) {
        QPointF cur = e->scenePos();
        if (SettingsManager::instance().settings().snapToGrid) cur = snapPoint(cur);
        QRectF r = m_resizeStartRect;
        switch (m_resizeHandle) {
        case HandlePos::TopLeft:     r.setTopLeft(cur); break;
        case HandlePos::Top:         r.setTop(cur.y()); break;
        case HandlePos::TopRight:    r.setTopRight(cur); break;
        case HandlePos::Right:       r.setRight(cur.x()); break;
        case HandlePos::BottomRight: r.setBottomRight(cur); break;
        case HandlePos::Bottom:      r.setBottom(cur.y()); break;
        case HandlePos::BottomLeft:  r.setBottomLeft(cur); break;
        case HandlePos::Left:        r.setLeft(cur.x()); break;
        case HandlePos::None:        break;
        }
        r = r.normalized();
        const QSizeF minSz = m_resizeTarget->minimumSize();
        if (r.width() < minSz.width()) {
            if (m_resizeHandle == HandlePos::Left || m_resizeHandle == HandlePos::TopLeft || m_resizeHandle == HandlePos::BottomLeft)
                r.setLeft(r.right() - minSz.width());
            else
                r.setRight(r.left() + minSz.width());
        }
        if (r.height() < minSz.height()) {
            if (m_resizeHandle == HandlePos::Top || m_resizeHandle == HandlePos::TopLeft || m_resizeHandle == HandlePos::TopRight)
                r.setTop(r.bottom() - minSz.height());
            else
                r.setBottom(r.top() + minSz.height());
        }
        m_resizeTarget->aboutToChange();
        for (LinkItem* l : m_resizeTarget->links) if (l) l->aboutToChange();
        const bool oldSnap = snapSuspended();
        snapSuspended() = true;
        m_resizeTarget->size = r.size();
        m_resizeTarget->customSized = true;
        m_resizeTarget->setPos(r.center());
        snapSuspended() = oldSnap;
        for (LinkItem* l : m_resizeTarget->links) if (l) l->update();
        m_resizeTarget->update();
        ensureSceneBounds(m_resizeTarget->sceneBody(), 400.0);
        return;
    }

    // Lazy undo snapshot before first actual pixel of movement
    if (m_pendingDrag && !m_dragRecorded && (e->buttons() & Qt::LeftButton)) {
        if ((e->scenePos() - m_dragStartMouse).manhattanLength() > 2.0) {
            m_beforeAction = toJson();
            m_dragRecorded = true;
        }
    }

    QGraphicsScene::mouseMoveEvent(e);

    // Smart alignment guides while dragging a single shape
    if (m_dragRecorded && m_dragLead && (e->buttons() & Qt::LeftButton)
        && SettingsManager::instance().settings().showSmartGuides) {
        const auto& st = SettingsManager::instance().settings();
        const QRectF mb = m_dragLead->sceneBody();
        const geom::RectD moving{mb.x(), mb.y(), mb.width(), mb.height()};
        std::vector<geom::RectD> others;
        const auto selSet = selectedShapes();
        for (ShapeItem* s : allShapes()) {
            if (!s->isVisible() || selSet.contains(s)) continue;
            const QRectF ob = s->sceneBody();
            others.push_back(geom::RectD{ob.x(), ob.y(), ob.width(), ob.height()});
        }
        const auto guideRes = geom::computeAlignmentGuides(moving, others, st.guideTolerance);
        m_activeGuides = guideRes.guides;
        if (!m_activeGuides.empty() && selectedShapes().size() == 1) {
            const bool oldSnap = snapSuspended();
            snapSuspended() = true;
            m_dragLead->setPos(guideRes.snappedCenter.x, guideRes.snappedCenter.y);
            snapSuspended() = oldSnap;
        }
        invalidate(QRectF(), QGraphicsScene::ForegroundLayer);
    } else if (tool == Pointer && !(e->buttons() & Qt::LeftButton)) {
        updateCursorForPos(e->scenePos());
    }

    if (m_dragRecorded && m_dragLead && (e->buttons() & Qt::LeftButton)) {
        const QRectF sb = m_dragLead->sceneBody();
        const QRectF sr = sceneRect();
        if (sb.left() < sr.left() + 260.0 || sb.right() > sr.right() - 260.0
            || sb.top() < sr.top() + 260.0 || sb.bottom() > sr.bottom() - 260.0) {
            ensureSceneBounds(sb, 600.0);
        }
    }
}

void DiagramScene::mouseReleaseEvent(QGraphicsSceneMouseEvent* e)
{
    if (m_rubberLine) {
        ShapeItem* from = m_connectFrom;
        ShapeItem* to = shapeAt(e->scenePos());
        const bool wasTemp = m_tempPortConnect;
        delete m_rubberLine;
        m_rubberLine = nullptr;
        m_connectFrom = nullptr;
        m_tempPortConnect = false;
        if (from && to) {
            // Supports reflexive links (from == to)!
            const QJsonObject before = toJson();
            LinkItem* l = addLink(from, to, arrowLinks);
            if (l && from == to) {
                l->la = QStringLiteral("0,N");
                l->lb = QStringLiteral("0,1");
            }
            commit(from == to ? tr("Ajouter une liaison réflexive") : tr("Ajouter une liaison"), before);
            if (wasTemp) emit statusMessage(tr("Liaison créée. Double-cliquez pour modifier les cardinalités."));
        }
        return;
    }

    if (m_resizeTarget) {
        m_resizeTarget = nullptr;
        m_resizeHandle = HandlePos::None;
        commit(tr("Redimensionner"), m_beforeAction);
        m_beforeAction = QJsonObject();
        return;
    }

    QGraphicsScene::mouseReleaseEvent(e);

    if (!m_activeGuides.empty()) {
        m_activeGuides.clear();
        invalidate(QRectF(), QGraphicsScene::ForegroundLayer);
    }

    if (m_dragRecorded) {
        commit(tr("Déplacer"), m_beforeAction);
        m_beforeAction = QJsonObject();
    }
    m_pendingDrag = false;
    m_dragRecorded = false;
    m_dragLead = nullptr;
}

void DiagramScene::mouseDoubleClickEvent(QGraphicsSceneMouseEvent* e)
{
    if (tool != Pointer) return;
    const auto list = items(e->scenePos());
    for (QGraphicsItem* it : list) {
        if (auto* s = dynamic_cast<ShapeItem*>(it)) {
            if (!s->locked) editShapeDialog(s);
            return;
        }
        if (auto* l = dynamic_cast<LinkItem*>(it)) {
            if (!l->locked) editLinkDialog(l);
            return;
        }
    }
}

void DiagramScene::contextMenuEvent(QGraphicsSceneContextMenuEvent* e)
{
    QMenu menu;
    ShapeItem* hitShape = shapeAt(e->scenePos());
    LinkItem* hitLink = nullptr;
    if (!hitShape) {
        for (QGraphicsItem* it : items(e->scenePos())) {
            if (auto* l = dynamic_cast<LinkItem*>(it)) {
                hitLink = l;
                break;
            }
        }
    }

    if (hitShape) {
        if (!hitShape->isSelected()) {
            clearSelection();
            hitShape->setSelected(true);
        }
        menu.addAction(tr("Modifier le texte…"), [this, hitShape] { editShapeDialog(hitShape); });
        menu.addAction(tr("Créer une liaison depuis cette forme"), [this, hitShape] {
            setTool(Connect, Kind::Entity, false);
            m_connectFrom = hitShape;
            const ThemePalette pal = SettingsManager::instance().activePalette();
            m_rubberLine = addLine(QLineF(hitShape->pos(), hitShape->pos()), QPen(pal.accent, 1.8, Qt::DashLine));
            m_rubberLine->setZValue(1000.0);
        });
        menu.addSeparator();
        menu.addAction(tr("Couper"), [this] { cutSelected(); });
        menu.addAction(tr("Copier"), [this] { copySelected(); });
        menu.addAction(tr("Dupliquer"), [this] { duplicateSelected(); });
        menu.addAction(tr("Supprimer"), [this] { removeSelected(); });
        menu.addSeparator();
        if (selectedShapes().size() >= 2) {
            menu.addAction(tr("Grouper"), [this] { groupSelected(); });
        }
        if (!hitShape->groupId.isEmpty()) {
            menu.addAction(tr("Dégrouper"), [this] { ungroupSelected(); });
        }
        menu.addAction(hitShape->locked ? tr("Déverrouiller") : tr("Verrouiller"), [this] { toggleLockSelected(); });
        if (hitShape->customSized) {
            menu.addAction(tr("Revenir à la taille automatique"), [this] { resetAutoSizeSelected(); });
        }
        menu.addSeparator();
        menu.addAction(tr("Premier plan"), [this] { zOrderSelected(BringToFront); });
        menu.addAction(tr("Arrière-plan"), [this] { zOrderSelected(SendToBack); });
        if (layers.size() > 1) {
            QMenu* lm = menu.addMenu(tr("Déplacer vers le calque"));
            for (const Layer& ly : layers) {
                lm->addAction(ly.name, [this, id = ly.id] { moveSelectedToLayer(id); });
            }
        }
    } else if (hitLink) {
        if (!hitLink->isSelected()) {
            clearSelection();
            hitLink->setSelected(true);
        }
        menu.addAction(tr("Modifier les cardinalités…"), [this, hitLink] { editLinkDialog(hitLink); });
        menu.addAction(hitLink->relative ? tr("Retirer l'identifiant relatif (1,1)") : tr("Marquer identifiant relatif (1,1)"), [this, hitLink] {
            applyLinkExtendedProperties(hitLink, hitLink->la, hitLink->lb, hitLink->role,
                                        hitLink->relative ? LinkStyle::Standard : LinkStyle::Relative,
                                        !hitLink->relative, true);
        });
        menu.addAction(hitLink->arrow ? tr("Retirer la flèche") : tr("Afficher une flèche"), [this, hitLink] {
            applyLinkExtendedProperties(hitLink, hitLink->la, hitLink->lb, hitLink->role,
                                        hitLink->arrow ? LinkStyle::Standard : LinkStyle::Arrow,
                                        hitLink->relative, true);
        });
        menu.addSeparator();
        menu.addAction(tr("Supprimer la liaison"), [this] { removeSelected(); });
    } else {
        const QPointF pt = e->scenePos();
        menu.addAction(tr("Coller"), [this] { paste(); });
        menu.addSeparator();
        QMenu* ins = menu.addMenu(tr("Insérer ici"));
        const Kind kinds[] = {Kind::Entity, Kind::Association, Kind::Inheritance, Kind::CIF,
                              Kind::Constraint, Kind::Table, Kind::Event, Kind::Operation,
                              Kind::Synchronization, Kind::Actor, Kind::Text};
        for (Kind k : kinds) {
            ins->addAction(kindLabel(k), [this, k, pt] {
                const QJsonObject before = toJson();
                ShapeItem* s = addShapeAt(k, pt);
                commit(tr("Ajouter %1").arg(kindLabel(k)), before);
                clearSelection();
                s->setSelected(true);
            });
        }
        menu.addSeparator();
        menu.addAction(tr("Tout sélectionner"), [this] { selectAllItems(); });
        menu.addAction(tr("Ajuster la page au contenu"), [this] { fitPageToContent(); });
        menu.addAction(SettingsManager::instance().settings().showGrid ? tr("Masquer la grille") : tr("Afficher la grille"), [] {
            auto& sm = SettingsManager::instance();
            sm.setShowGrid(!sm.settings().showGrid);
        });
        menu.addAction(SettingsManager::instance().settings().snapToGrid ? tr("Désactiver le magnétisme") : tr("Activer le magnétisme"), [] {
            auto& sm = SettingsManager::instance();
            sm.setSnapToGrid(!sm.settings().snapToGrid);
        });
    }

    menu.exec(e->screenPos());
}

void DiagramScene::keyPressEvent(QKeyEvent* e)
{
    if (e->key() == Qt::Key_Delete || e->key() == Qt::Key_Backspace) {
        removeSelected();
        return;
    }
    if (e->key() == Qt::Key_Escape) {
        setTool(Pointer);
        return;
    }
    // Fine keyboard nudging with arrow keys
    const int key = e->key();
    if (key == Qt::Key_Left || key == Qt::Key_Right || key == Qt::Key_Up || key == Qt::Key_Down) {
        const QList<ShapeItem*> shapes = selectedShapes();
        if (!shapes.isEmpty()) {
            const qreal step = (e->modifiers() & Qt::ShiftModifier) ? 10.0 : 1.0;
            QPointF delta;
            if (key == Qt::Key_Left) delta.setX(-step);
            else if (key == Qt::Key_Right) delta.setX(step);
            else if (key == Qt::Key_Up) delta.setY(-step);
            else if (key == Qt::Key_Down) delta.setY(step);
            const QJsonObject before = toJson();
            const bool oldSnap = snapSuspended();
            snapSuspended() = true;
            for (ShapeItem* s : shapes) {
                if (!s->locked) s->setPos(s->pos() + delta);
            }
            snapSuspended() = oldSnap;
            commit(tr("Déplacer"), before);
            return;
        }
    }
    QGraphicsScene::keyPressEvent(e);
}

void DiagramScene::drawBackground(QPainter* p, const QRectF& rect)
{
    if (exporting) {
        p->fillRect(rect, Qt::white);
        return;
    }

    const auto& st = SettingsManager::instance().settings();
    const ThemePalette pal = SettingsManager::instance().activePalette();

    // Workspace outer canvas
    p->fillRect(rect, pal.workspaceBg);

    const QRectF basePage = pageRect();
    QRectF gridRect;
    const QPair<int, int> dims = pageGridDimensions(&gridRect);
    const int cols = dims.first;
    const int rows = dims.second;
    const qreal pw = basePage.width();
    const qreal ph = basePage.height();

    // Subtle drop shadow around the active printable page grid
    if (st.showPageShadow) {
        p->fillRect(gridRect.translated(5.0, 5.0).intersected(rect), QColor(0, 0, 0, pal.isDark ? 85 : 32));
    }

    // Crisp paper surface covering all printable tiles needed by the diagram
    const QRectF paperHit = rect.intersected(gridRect);
    if (!paperHit.isEmpty()) {
        p->fillRect(paperHit, pal.pageBg);
    }

    // Draw.io style: grid covers the ENTIRE visible workspace (both inside and outside page bounds)
    if (st.showGrid && st.gridSize >= 5) {
        const int g = st.gridSize;
        const qreal startX = std::floor(rect.left() / g) * g;
        const qreal startY = std::floor(rect.top() / g) * g;

        if (st.gridStyle == GridStyle::Dots) {
            QVector<QPointF> minorPts, majorPts;
            for (qreal x = startX; x <= rect.right(); x += g) {
                const bool majX = (qRound(x / g) % 5 == 0);
                for (qreal y = startY; y <= rect.bottom(); y += g) {
                    if (majX && qRound(y / g) % 5 == 0) majorPts.append(QPointF(x, y));
                    else minorPts.append(QPointF(x, y));
                }
            }
            if (!minorPts.isEmpty()) {
                p->setPen(QPen(pal.gridMinor, 1.5, Qt::SolidLine, Qt::RoundCap));
                p->drawPoints(minorPts.constData(), int(minorPts.size()));
            }
            if (!majorPts.isEmpty()) {
                p->setPen(QPen(pal.gridMajor, 2.2, Qt::SolidLine, Qt::RoundCap));
                p->drawPoints(majorPts.constData(), int(majorPts.size()));
            }
        } else {
            // Batched lines for buttery 60fps dragging (Bug 2 + Bug 4 fix!)
            QVector<QLineF> minorLines, majorLines;
            for (qreal x = startX; x <= rect.right(); x += g) {
                const QLineF line(x, rect.top(), x, rect.bottom());
                if (qRound(x / g) % 5 == 0) majorLines.append(line);
                else minorLines.append(line);
            }
            for (qreal y = startY; y <= rect.bottom(); y += g) {
                const QLineF line(rect.left(), y, rect.right(), y);
                if (qRound(y / g) % 5 == 0) majorLines.append(line);
                else minorLines.append(line);
            }
            if (!minorLines.isEmpty()) {
                p->setPen(QPen(pal.gridMinor, 0));
                p->drawLines(minorLines.constData(), int(minorLines.size()));
            }
            if (!majorLines.isEmpty()) {
                p->setPen(QPen(pal.gridMajor, 0));
                p->drawLines(majorLines.constData(), int(majorLines.size()));
            }
        }
    }

    // Outer boundary of the active page grid
    p->setPen(QPen(pal.pageBorder, 1.2));
    p->setBrush(Qt::NoBrush);
    p->drawRect(gridRect);

    // Visible dashed page breaks (A4 / A3 / Letter / Legal, portrait or landscape)
    if (cols > 1 || rows > 1) {
        QPen breakPen(pal.pageBorder, 1.2, Qt::DashLine);
        p->setPen(breakPen);
        for (int c = 1; c < cols; ++c) {
            const qreal x = gridRect.left() + c * pw;
            if (x >= rect.left() - 2 && x <= rect.right() + 2) {
                p->drawLine(QLineF(x, gridRect.top(), x, gridRect.bottom()));
            }
        }
        for (int r = 1; r < rows; ++r) {
            const qreal y = gridRect.top() + r * ph;
            if (y >= rect.top() - 2 && y <= rect.bottom() + 2) {
                p->drawLine(QLineF(gridRect.left(), y, gridRect.right(), y));
            }
        }

        // Subtle page number label in top-left of each tile
        QFont pf;
        pf.setPixelSize(11);
        pf.setBold(true);
        p->setFont(pf);
        p->setPen(pal.textSecondary);
        int pageNum = 1;
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                const QPointF pt(gridRect.left() + c * pw + 10.0,
                                 gridRect.top() + r * ph + 18.0);
                if (rect.contains(pt) || rect.intersects(QRectF(pt.x() - 10, pt.y() - 18, 90, 26))) {
                    p->drawText(pt, tr("Page %1").arg(pageNum));
                }
                ++pageNum;
            }
        }
    }
}

void DiagramScene::drawForeground(QPainter* p, const QRectF&)
{
    if (exporting) return;
    const ThemePalette pal = SettingsManager::instance().activePalette();

    // Smart alignment guides
    if (!m_activeGuides.empty()) {
        p->save();
        p->setPen(QPen(pal.guideColor, 1.2, Qt::DashLine));
        for (const auto& g : m_activeGuides) {
            if (g.vertical) p->drawLine(QLineF(g.pos, g.start, g.pos, g.end));
            else p->drawLine(QLineF(g.start, g.pos, g.end, g.pos));
        }
        p->restore();
    }

    // Drag-and-drop ghost preview from Palette
    if (m_dropPreviewActive) {
        ShapeItem ghost(m_dropPreviewKind, defaultText(m_dropPreviewKind));
        ghost.showHandles = false;
        p->save();
        p->translate(m_dropPreviewPos);
        p->setOpacity(0.55);
        ghost.paintWithPalette(p, pal, true);
        p->restore();
    }
}

void DiagramScene::editShapeDialog(ShapeItem* s)
{
    if (!s) return;
    bool ok = false;
    const QString hint = (s->kind == Kind::Inheritance || s->kind == Kind::Constraint)
        ? tr("Code de contrainte Merise : XT, X, T, I, E, S (ou libre)")
        : tr("1re ligne = titre, puis une ligne par attribut.\n"
             "Préfixe « # » = identifiant souligné. Exemple : #id_client : INT");
    const QString t = QInputDialog::getMultiLineText(
        dlgParent(),
        tr("Modifier : %1").arg(kindLabel(s->kind)),
        hint,
        s->text,
        &ok);
    if (!ok || t.trimmed().isEmpty()) return;
    const QJsonObject before = toJson();
    s->aboutToChange();
    for (LinkItem* l : s->links) if (l) l->aboutToChange();
    s->text = t.trimmed();
    if (s->supportsStructuredAttrs()) s->syncAttributesFromText();
    if (s->kind == Kind::Inheritance || s->kind == Kind::Constraint) {
        s->setConstraintCode(t.trimmed());
    }
    if (!s->customSized) s->autoSize();
    s->update();
    for (LinkItem* l : s->links) if (l) l->update();
    update();
    commit(tr("Modifier le texte"), before);
}

void DiagramScene::editLinkDialog(LinkItem* l)
{
    if (!l || !l->a || !l->b) return;
    const QStringList cards{QString(), QStringLiteral("0,1"), QStringLiteral("1,1"),
                            QStringLiteral("0,N"), QStringLiteral("1,N")};
    bool ok = false;
    const QString aLabel = l->isReflexive()
        ? tr("Côté départ (%1) :").arg(l->a->title())
        : tr("Côté « %1 » :").arg(l->a->title());
    const QString a = QInputDialog::getItem(dlgParent(), tr("Cardinalité"), aLabel,
                                            cards, qMax(0, cards.indexOf(l->la)), true, &ok);
    if (!ok) return;
    const QString bLabel = l->isReflexive()
        ? tr("Côté arrivée (%1) :").arg(l->b->title())
        : tr("Côté « %1 » :").arg(l->b->title());
    const QString b = QInputDialog::getItem(dlgParent(), tr("Cardinalité"), bLabel,
                                            cards, qMax(0, cards.indexOf(l->lb)), true, &ok);
    if (!ok) return;
    applyLinkProperties(l, a, b, l->arrow, true);
}

// ---------------------------------------------------------------- DiagramView
DiagramView::DiagramView(DiagramScene* scene, QWidget* parent)
    : QGraphicsView(scene, parent), m_scene(scene)
{
    setRenderHint(QPainter::Antialiasing, true);
    setRenderHint(QPainter::TextAntialiasing, true);
    setDragMode(RubberBandDrag);
    // CRITICAL FIX (Bug 2): DO NOT call setBackgroundBrush() here!
    // Setting a brush overrides DiagramScene::drawBackground(), hiding the page & grid.
    setViewportUpdateMode(QGraphicsView::SmartViewportUpdate); // Bug 4 perf fix!
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setFrameShape(QFrame::NoFrame);
    setAcceptDrops(true);
    setMouseTracking(true);
    centerOn(0, 0);
}

void DiagramView::zoomBy(qreal factor)
{
    setZoom(zoomFactor() * factor);
}

void DiagramView::setZoom(qreal factor)
{
    const qreal clamped = qBound<qreal>(0.15, factor, 5.0);
    const qreal cur = transform().m11();
    if (qFuzzyIsNull(cur)) return;
    scale(clamped / cur, clamped / cur);
    emit zoomChanged(clamped);
    emit viewTransformChanged();
}

void DiagramView::zoomReset()
{
    resetTransform();
    emit zoomChanged(1.0);
    emit viewTransformChanged();
}

void DiagramView::fitContent()
{
    if (!m_scene) return;
    m_scene->ensureSceneBounds();
    const QRectF target = m_scene->items().isEmpty()
        ? m_scene->pageRect().adjusted(-30, -30, 30, 30)
        : m_scene->contentBounds(50.0);
    fitInView(target, Qt::KeepAspectRatio);
    emit zoomChanged(zoomFactor());
    emit viewTransformChanged();
}

void DiagramView::centerOnContent()
{
    if (!m_scene) return;
    m_scene->ensureSceneBounds();
    const QRectF target = m_scene->items().isEmpty()
        ? m_scene->pageRect()
        : m_scene->contentBounds(50.0);
    centerOn(target.center());
    emit viewTransformChanged();
}

void DiagramView::wheelEvent(QWheelEvent* e)
{
    if (e->modifiers() & Qt::ControlModifier) {
        zoomBy(e->angleDelta().y() > 0 ? 1.15 : 1.0 / 1.15);
        e->accept();
        return;
    }
    QGraphicsView::wheelEvent(e);
    emit viewTransformChanged();
}

void DiagramView::mousePressEvent(QMouseEvent* e)
{
    if (e->button() == Qt::MiddleButton || (e->button() == Qt::LeftButton && m_spacePressed)) {
        m_panning = true;
        m_panStart = e->pos();
        viewport()->setCursor(Qt::ClosedHandCursor);
        e->accept();
        return;
    }
    QGraphicsView::mousePressEvent(e);
}

void DiagramView::mouseMoveEvent(QMouseEvent* e)
{
    if (m_panning) {
        const QPoint delta = e->pos() - m_panStart;
        m_panStart = e->pos();
        horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
        verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
        emit viewTransformChanged();
        e->accept();
        return;
    }
    emit cursorScenePosChanged(mapToScene(e->pos()));
    QGraphicsView::mouseMoveEvent(e);
}

void DiagramView::mouseReleaseEvent(QMouseEvent* e)
{
    if (m_panning) {
        m_panning = false;
        viewport()->setCursor(m_spacePressed ? Qt::OpenHandCursor : Qt::ArrowCursor);
        e->accept();
        return;
    }
    QGraphicsView::mouseReleaseEvent(e);
}

void DiagramView::keyPressEvent(QKeyEvent* e)
{
    if (e->key() == Qt::Key_Space && !e->isAutoRepeat()) {
        m_spacePressed = true;
        viewport()->setCursor(Qt::OpenHandCursor);
        e->accept();
        return;
    }
    QGraphicsView::keyPressEvent(e);
}

void DiagramView::keyReleaseEvent(QKeyEvent* e)
{
    if (e->key() == Qt::Key_Space && !e->isAutoRepeat()) {
        m_spacePressed = false;
        if (!m_panning) viewport()->setCursor(Qt::ArrowCursor);
        e->accept();
        return;
    }
    QGraphicsView::keyReleaseEvent(e);
}

void DiagramView::scrollContentsBy(int dx, int dy)
{
    QGraphicsView::scrollContentsBy(dx, dy);
    emit viewTransformChanged();
}

void DiagramView::resizeEvent(QResizeEvent* e)
{
    QGraphicsView::resizeEvent(e);
    emit viewTransformChanged();
}

void DiagramView::dragEnterEvent(QDragEnterEvent* e)
{
    if (e->mimeData() && e->mimeData()->hasFormat(QString::fromLatin1(kShapeMimeType))) {
        e->acceptProposedAction();
        return;
    }
    QGraphicsView::dragEnterEvent(e);
}

void DiagramView::dragMoveEvent(QDragMoveEvent* e)
{
    if (e->mimeData() && e->mimeData()->hasFormat(QString::fromLatin1(kShapeMimeType))) {
        const QByteArray raw = e->mimeData()->data(QString::fromLatin1(kShapeMimeType));
        int id = raw.toInt();
        if (m_scene && id >= 0) {
            m_scene->setDropPreview(true, Kind(qBound(0, id, int(Kind::Constraint))),
                                    mapToScene(e->position().toPoint()));
        }
        e->acceptProposedAction();
        return;
    }
    QGraphicsView::dragMoveEvent(e);
}

void DiagramView::dragLeaveEvent(QDragLeaveEvent* e)
{
    if (m_scene) m_scene->setDropPreview(false);
    QGraphicsView::dragLeaveEvent(e);
}

void DiagramView::dropEvent(QDropEvent* e)
{
    if (m_scene) m_scene->setDropPreview(false);
    if (e->mimeData() && e->mimeData()->hasFormat(QString::fromLatin1(kShapeMimeType)) && m_scene) {
        const int id = e->mimeData()->data(QString::fromLatin1(kShapeMimeType)).toInt();
        const QPointF pt = mapToScene(e->position().toPoint());
        if (id >= 0) {
            const QJsonObject before = m_scene->toJson();
            ShapeItem* s = m_scene->addShapeAt(Kind(qBound(0, id, int(Kind::Constraint))), pt);
            m_scene->commit(tr("Insérer %1").arg(kindLabel(s->kind)), before);
            m_scene->clearSelection();
            s->setSelected(true);
            setFocus();
        } else {
            m_scene->setTool(DiagramScene::Connect, Kind::Entity, id == -2);
        }
        e->acceptProposedAction();
        return;
    }
    QGraphicsView::dropEvent(e);
}

// ---------------------------------------------------------------- RulerWidget
RulerWidget::RulerWidget(Qt::Orientation orientation, DiagramView* view, QWidget* parent)
    : QWidget(parent), m_orientation(orientation)
{
    if (orientation == Qt::Horizontal) setFixedHeight(22);
    else setFixedWidth(22);
    setView(view);
}

void RulerWidget::setView(DiagramView* view)
{
    if (m_view == view) return;
    if (m_view) disconnect(m_view, nullptr, this, nullptr);
    m_view = view;
    if (m_view) {
        connect(m_view, &DiagramView::viewTransformChanged, this, [this]() { update(); });
        connect(m_view, &DiagramView::zoomChanged, this, [this](qreal) { update(); });
    }
    update();
}

void RulerWidget::setCursorScenePos(const QPointF& scenePos)
{
    m_cursorScene = scenePos;
    update();
}

void RulerWidget::paintEvent(QPaintEvent*)
{
    const ThemePalette pal = SettingsManager::instance().activePalette();
    QPainter p(this);
    p.fillRect(rect(), pal.rulerBg);

    if (!m_view) return;

    QFont f = SettingsManager::instance().settings().shapeFont(false);
    f.setPixelSize(9);
    p.setFont(f);

    const qreal scale = qMax<qreal>(0.15, m_view->zoomFactor());
    int step = 50;
    if (scale < 0.4) step = 200;
    else if (scale < 0.75) step = 100;
    else if (scale > 2.0) step = 20;

    const int subStep = step / 5;
    const QRectF visible = m_view->mapToScene(m_view->viewport()->rect()).boundingRect();

    if (m_orientation == Qt::Horizontal) {
        p.setPen(QPen(pal.uiBorder, 1));
        p.drawLine(0, height() - 1, width(), height() - 1);
        const qreal start = std::floor(visible.left() / subStep) * subStep;
        for (qreal x = start; x <= visible.right(); x += subStep) {
            const int sx = m_view->mapFromScene(QPointF(x, 0)).x();
            if (sx < 0 || sx > width()) continue;
            const bool major = (qRound(x) % step == 0);
            p.setPen(pal.rulerTick);
            p.drawLine(sx, major ? 6 : height() - 5, sx, height() - 1);
            if (major) {
                p.setPen(pal.rulerText);
                p.drawText(sx + 3, 12, QString::number(qRound(x)));
            }
        }
        const int cx = m_view->mapFromScene(m_cursorScene).x();
        if (cx >= 0 && cx <= width()) {
            p.setPen(QPen(pal.accent, 1.5));
            p.drawLine(cx, 0, cx, height());
        }
    } else {
        p.setPen(QPen(pal.uiBorder, 1));
        p.drawLine(width() - 1, 0, width() - 1, height());
        const qreal start = std::floor(visible.top() / subStep) * subStep;
        for (qreal y = start; y <= visible.bottom(); y += subStep) {
            const int sy = m_view->mapFromScene(QPointF(0, y)).y();
            if (sy < 0 || sy > height()) continue;
            const bool major = (qRound(y) % step == 0);
            p.setPen(pal.rulerTick);
            p.drawLine(major ? 6 : width() - 5, sy, width() - 1, sy);
            if (major) {
                p.save();
                p.translate(12, sy - 3);
                p.rotate(-90);
                p.setPen(pal.rulerText);
                p.drawText(0, 0, QString::number(qRound(y)));
                p.restore();
            }
        }
        const int cy = m_view->mapFromScene(m_cursorScene).y();
        if (cy >= 0 && cy <= height()) {
            p.setPen(QPen(pal.accent, 1.5));
            p.drawLine(0, cy, width(), cy);
        }
    }
}

// ---------------------------------------------------------------- MinimapWidget
MinimapWidget::MinimapWidget(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(180, 120);
    setCursor(Qt::PointingHandCursor);
}

void MinimapWidget::setView(DiagramView* view)
{
    if (m_view == view) return;
    if (m_view) {
        disconnect(m_view, nullptr, this, nullptr);
        if (m_view->diagramScene()) disconnect(m_view->diagramScene(), nullptr, this, nullptr);
    }
    m_view = view;
    if (m_view) {
        connect(m_view, &DiagramView::viewTransformChanged, this, [this]() { update(); });
        if (m_view->diagramScene()) {
            connect(m_view->diagramScene(), &DiagramScene::modelChanged, this, [this]() { update(); });
            connect(m_view->diagramScene(), &QGraphicsScene::changed, this, [this](const QList<QRectF>&) { update(); });
        }
    }
    update();
}

QRectF MinimapWidget::overviewRect() const
{
    if (!m_view || !m_view->diagramScene()) return QRectF(-600, -400, 1200, 800);
    QRectF r = m_view->diagramScene()->pageRect();
    if (!m_view->diagramScene()->items().isEmpty()) {
        r = r.united(m_view->diagramScene()->itemsBoundingRect().adjusted(-60, -60, 60, 60));
    }
    return r.adjusted(-40, -40, 40, 40);
}

QTransform MinimapWidget::mapTransform(const QRectF& target, const QRectF& source) const
{
    QTransform tr;
    if (source.isEmpty() || target.isEmpty()) return tr;
    const qreal sx = target.width() / source.width();
    const qreal sy = target.height() / source.height();
    const qreal s = qMin(sx, sy);
    const qreal dx = target.center().x() - source.center().x() * s;
    const qreal dy = target.center().y() - source.center().y() * s;
    tr.translate(dx, dy);
    tr.scale(s, s);
    return tr;
}

void MinimapWidget::paintEvent(QPaintEvent*)
{
    const ThemePalette pal = SettingsManager::instance().activePalette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(rect(), pal.workspaceBg);

    if (!m_view || !m_view->diagramScene()) return;

    const QRectF src = overviewRect();
    const QRectF tgt = rect().adjusted(6, 6, -6, -6);
    const QTransform tf = mapTransform(tgt, src);
    p.save();
    p.setTransform(tf);

    // Draw page rectangle
    const QRectF page = m_view->diagramScene()->pageRect();
    p.fillRect(page, pal.pageBg);
    p.setPen(QPen(pal.pageBorder, 0));
    p.drawRect(page);

    // Draw links
    p.setPen(QPen(pal.linkColor, 0));
    for (LinkItem* l : m_view->diagramScene()->allLinks()) {
        if (!l->isVisible() || !l->a || !l->b) continue;
        if (l->isReflexive()) p.drawPath(l->reflexivePath());
        else p.drawLine(l->line());
    }

    // Draw shapes
    for (ShapeItem* s : m_view->diagramScene()->allShapes()) {
        if (!s->isVisible()) continue;
        p.fillRect(s->sceneBody(), s->compartment() ? s->headerColor(pal) : s->fillColor(pal));
        p.setPen(QPen(s->isSelected() ? pal.selection : pal.shapeBorder, 0));
        p.drawRect(s->sceneBody());
    }

    // Draw current viewport rectangle
    const QRectF vp = m_view->mapToScene(m_view->viewport()->rect()).boundingRect();
    QColor overlay = pal.accent;
    overlay.setAlpha(35);
    p.fillRect(vp, overlay);
    p.setPen(QPen(pal.accent, 0));
    p.drawRect(vp);
    p.restore();
}

void MinimapWidget::panToWidgetPos(const QPointF& pt)
{
    if (!m_view) return;
    const QTransform tf = mapTransform(rect().adjusted(6, 6, -6, -6), overviewRect());
    bool ok = false;
    const QTransform inv = tf.inverted(&ok);
    if (!ok) return;
    m_view->centerOn(inv.map(pt));
    update();
}

void MinimapWidget::mousePressEvent(QMouseEvent* e)
{
    if (e->button() == Qt::LeftButton) {
        m_dragging = true;
        panToWidgetPos(e->position());
    }
}

void MinimapWidget::mouseMoveEvent(QMouseEvent* e)
{
    if (m_dragging) panToWidgetPos(e->position());
}

void MinimapWidget::mouseReleaseEvent(QMouseEvent*)
{
    m_dragging = false;
}

} // namespace merise
