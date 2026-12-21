#pragma once
#include "shapes.h"
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsLineItem>
#include <QUndoStack>
#include <QUndoCommand>
#include <QInputDialog>
#include <QKeyEvent>
#include <QWheelEvent>
#include <QJsonObject>
#include <QJsonArray>
#include <QSet>

class DiagramScene;

// Annuler/rétablir par instantanés : simple et fiable pour de petits schémas.
class SnapshotCommand : public QUndoCommand
{
public:
    SnapshotCommand(DiagramScene* s, const QString& label, const QJsonObject& before, const QJsonObject& after)
        : QUndoCommand(label), m_scene(s), m_before(before), m_after(after) {}
    void undo() override;
    void redo() override;
private:
    DiagramScene* m_scene;
    QJsonObject m_before, m_after;
    bool m_first = true;
};

class DiagramScene : public QGraphicsScene
{
    Q_OBJECT
public:
    enum Tool { Pointer, Place, Connect };
    QUndoStack* undo;
    bool exporting = false;
    bool showGrid = true;
    Tool tool = Pointer;
    Kind placeKind = Kind::Entity;
    bool arrowLinks = false;

    explicit DiagramScene(QObject* parent = nullptr) : QGraphicsScene(parent), undo(new QUndoStack(this))
    {
        setSceneRect(-2000, -1400, 4000, 2800);
    }

    void setTool(Tool t, Kind k = Kind::Entity, bool arrow = false)
    {
        tool = t; placeKind = k; arrowLinks = arrow;
        clearSelection();
        for (QGraphicsView* v : views())
            v->viewport()->setCursor(t == Pointer ? Qt::ArrowCursor : Qt::CrossCursor);
        emit toolChanged(int(t));
    }

    // ---------- (dé)sérialisation
    QJsonObject toJson() const
    {
        QList<ShapeItem*> list;
        const auto all = items(Qt::AscendingOrder);
        for (QGraphicsItem* it : all) if (auto* s = dynamic_cast<ShapeItem*>(it)) list << s;
        QJsonArray sh, ln;
        for (ShapeItem* s : list) {
            QJsonObject o;
            o["k"] = int(s->kind); o["x"] = s->x(); o["y"] = s->y(); o["t"] = s->text;
            sh.append(o);
        }
        for (QGraphicsItem* it : all) if (auto* l = dynamic_cast<LinkItem*>(it)) {
            QJsonObject o;
            o["a"] = list.indexOf(l->a); o["b"] = list.indexOf(l->b);
            o["la"] = l->la; o["lb"] = l->lb; o["arrow"] = l->arrow;
            ln.append(o);
        }
        QJsonObject root;
        root["app"] = QStringLiteral("MeriseStudio");
        root["version"] = 1;
        root["shapes"] = sh;
        root["links"] = ln;
        return root;
    }

    void fromJson(const QJsonObject& o)
    {
        wipe();
        QList<ShapeItem*> list;
        const QJsonArray sh = o["shapes"].toArray();
        for (const QJsonValue& v : sh) {
            const QJsonObject j = v.toObject();
            auto* s = new ShapeItem(Kind(j["k"].toInt()), j["t"].toString());
            s->setPos(j["x"].toDouble(), j["y"].toDouble());
            addItem(s);
            list << s;
        }
        const QJsonArray ln = o["links"].toArray();
        for (const QJsonValue& v : ln) {
            const QJsonObject j = v.toObject();
            const int a = j["a"].toInt(-1), b = j["b"].toInt(-1);
            if (a < 0 || b < 0 || a >= list.size() || b >= list.size() || a == b) continue;
            auto* l = new LinkItem(list[a], list[b], j["arrow"].toBool());
            l->la = j["la"].toString(); l->lb = j["lb"].toString();
            addItem(l);
        }
    }

    void wipe()
    {
        const auto all = items();
        for (QGraphicsItem* it : all) if (dynamic_cast<LinkItem*>(it)) delete it;   // liaisons d'abord
        clear();
    }

    void commit(const QString& label, const QJsonObject& before)
    {
        const QJsonObject after = toJson();
        if (after == before) return;
        undo->push(new SnapshotCommand(this, label, before, after));
    }

    // ---------- actions
    void removeSelected()
    {
        const auto sel = selectedItems();
        if (sel.isEmpty()) return;
        const QJsonObject before = toJson();
        QSet<LinkItem*> dead;
        QList<ShapeItem*> shapes;
        for (QGraphicsItem* it : sel) {
            if (auto* s = dynamic_cast<ShapeItem*>(it)) { shapes << s; for (LinkItem* l : s->links) dead << l; }
            else if (auto* l = dynamic_cast<LinkItem*>(it)) dead << l;
        }
        for (LinkItem* l : dead) delete l;
        qDeleteAll(shapes);
        commit(tr("Supprimer"), before);
    }

    // mode : 0 gauche, 1 haut, 2 centrer horizontalement, 3 centrer verticalement
    void alignSelected(int mode)
    {
        QList<ShapeItem*> v;
        for (QGraphicsItem* it : selectedItems()) if (auto* s = dynamic_cast<ShapeItem*>(it)) v << s;
        if (v.size() < 2) return;
        const QJsonObject before = toJson();
        qreal ref = 0;
        if (mode == 0 || mode == 1) {
            ref = 1e9;
            for (ShapeItem* s : v) ref = qMin(ref, mode == 0 ? s->x() - s->size.width() / 2 : s->y() - s->size.height() / 2);
        } else {
            for (ShapeItem* s : v) ref += (mode == 2 ? s->x() : s->y());
            ref /= v.size();
        }
        const bool old = snapOn();
        snapOn() = false;
        for (ShapeItem* s : v) {
            QPointF p = s->pos();
            if (mode == 0) p.setX(ref + s->size.width() / 2);
            else if (mode == 1) p.setY(ref + s->size.height() / 2);
            else if (mode == 2) p.setX(ref);
            else p.setY(ref);
            s->setPos(p);
        }
        snapOn() = old;
        commit(tr("Aligner"), before);
    }

signals:
    void toolChanged(int);

protected:
    ShapeItem* shapeAt(const QPointF& pt) const
    {
        const auto list = items(pt);
        for (QGraphicsItem* it : list) if (auto* s = dynamic_cast<ShapeItem*>(it)) return s;
        return nullptr;
    }
    QPointF snapPoint(const QPointF& p) const
    {
        if (!snapOn()) return p;
        const int g = gridSize();
        return QPointF(qRound(p.x() / g) * g, qRound(p.y() / g) * g);
    }
    QWidget* dlgParent() const { return views().value(0); }

    void mousePressEvent(QGraphicsSceneMouseEvent* e) override
    {
        if (e->button() != Qt::LeftButton) { QGraphicsScene::mousePressEvent(e); return; }
        if (tool == Place) {
            const QJsonObject before = toJson();
            auto* s = new ShapeItem(placeKind, defaultText(placeKind));
            addItem(s);
            s->setPos(snapPoint(e->scenePos()));
            commit(tr("Ajouter une forme"), before);
            setTool(Pointer);
            s->setSelected(true);
            return;
        }
        if (tool == Connect) {
            m_from = shapeAt(e->scenePos());
            if (m_from) m_rubber = addLine(QLineF(m_from->pos(), e->scenePos()), QPen(QColor("#2B579A"), 1.5, Qt::DashLine));
            return;
        }
        m_before = toJson();
        QGraphicsScene::mousePressEvent(e);
    }

    void mouseMoveEvent(QGraphicsSceneMouseEvent* e) override
    {
        if (tool == Connect) {
            if (m_rubber && m_from) m_rubber->setLine(QLineF(m_from->pos(), e->scenePos()));
            return;
        }
        QGraphicsScene::mouseMoveEvent(e);
    }

    void mouseReleaseEvent(QGraphicsSceneMouseEvent* e) override
    {
        if (tool == Connect) {
            if (m_rubber) {
                ShapeItem* to = shapeAt(e->scenePos());
                delete m_rubber;
                m_rubber = nullptr;
                if (m_from && to && to != m_from) {
                    const QJsonObject before = toJson();
                    addItem(new LinkItem(m_from, to, arrowLinks));
                    commit(tr("Ajouter une liaison"), before);
                }
            }
            m_from = nullptr;
            return;
        }
        QGraphicsScene::mouseReleaseEvent(e);
        if (tool == Pointer && !m_before.isEmpty()) {
            commit(tr("Déplacer"), m_before);
            m_before = QJsonObject();
        }
    }

    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent* e) override
    {
        if (tool != Pointer) return;
        const auto list = items(e->scenePos());
        for (QGraphicsItem* it : list) {
            if (auto* s = dynamic_cast<ShapeItem*>(it)) { editShape(s); return; }
            if (auto* l = dynamic_cast<LinkItem*>(it)) { editLink(l); return; }
        }
    }

    void keyPressEvent(QKeyEvent* e) override
    {
        if (e->key() == Qt::Key_Delete || e->key() == Qt::Key_Backspace) removeSelected();
        else if (e->key() == Qt::Key_Escape) setTool(Pointer);
        else QGraphicsScene::keyPressEvent(e);
    }

    void drawBackground(QPainter* p, const QRectF& rect) override
    {
        if (exporting) { p->fillRect(rect, Qt::white); return; }
        p->fillRect(rect, QColor("#D4D7DC"));
        const QRectF page = sceneRect();
        const QRectF r = rect.intersected(page);
        p->fillRect(r, Qt::white);
        if (!showGrid) return;
        const int g = gridSize();
        const QPen minor(QColor("#E6E9ED"), 0), major(QColor("#D3D8DF"), 0);
        for (qreal x = std::floor(r.left() / g) * g; x <= r.right(); x += g) {
            p->setPen(qRound(x / g) % 5 == 0 ? major : minor);
            p->drawLine(QLineF(x, r.top(), x, r.bottom()));
        }
        for (qreal y = std::floor(r.top() / g) * g; y <= r.bottom(); y += g) {
            p->setPen(qRound(y / g) % 5 == 0 ? major : minor);
            p->drawLine(QLineF(r.left(), y, r.right(), y));
        }
    }

private:
    QJsonObject m_before;
    ShapeItem* m_from = nullptr;
    QGraphicsLineItem* m_rubber = nullptr;

    void editShape(ShapeItem* s)
    {
        bool ok = false;
        const QString t = QInputDialog::getMultiLineText(dlgParent(), tr("Modifier la forme"),
            tr("1re ligne = titre, puis une ligne par attribut.\nUn « # » devant un attribut le souligne (identifiant)."),
            s->text, &ok);
        if (!ok || t.trimmed().isEmpty()) return;
        const QJsonObject before = toJson();
        for (LinkItem* l : s->links) l->aboutToChange();
        s->text = t.trimmed();
        s->autoSize();
        for (LinkItem* l : s->links) l->update();
        update();
        commit(tr("Modifier le texte"), before);
    }

    void editLink(LinkItem* l)
    {
        const QStringList cards{QString(), "0,1", "1,1", "0,N", "1,N"};
        bool ok = false;
        const QString a = QInputDialog::getItem(dlgParent(), tr("Cardinalité"),
            tr("Côté « %1 » :").arg(l->a->title()), cards, qMax(0, cards.indexOf(l->la)), true, &ok);
        if (!ok) return;
        const QString b = QInputDialog::getItem(dlgParent(), tr("Cardinalité"),
            tr("Côté « %1 » :").arg(l->b->title()), cards, qMax(0, cards.indexOf(l->lb)), true, &ok);
        if (!ok) return;
        const QJsonObject before = toJson();
        l->la = a.trimmed(); l->lb = b.trimmed();
        l->update();
        commit(tr("Modifier les cardinalités"), before);
    }
};

inline void SnapshotCommand::undo() { m_scene->fromJson(m_before); }
inline void SnapshotCommand::redo()
{
    if (m_first) { m_first = false; return; }   // l'action est déjà appliquée au premier push
    m_scene->fromJson(m_after);
}

class DiagramView : public QGraphicsView
{
public:
    explicit DiagramView(QGraphicsScene* s, QWidget* parent = nullptr) : QGraphicsView(s, parent)
    {
        setRenderHint(QPainter::Antialiasing);
        setDragMode(RubberBandDrag);
        setBackgroundBrush(QColor("#D4D7DC"));
        setViewportUpdateMode(FullViewportUpdate);
        setTransformationAnchor(AnchorUnderMouse);
        setFrameShape(QFrame::NoFrame);
        centerOn(0, 0);
    }
    void zoomBy(qreal f)
    {
        const qreal cur = transform().m11();
        const qreal n = qBound<qreal>(0.2, cur * f, 4.0);
        scale(n / cur, n / cur);
    }
    void zoomReset() { resetTransform(); }
protected:
    void wheelEvent(QWheelEvent* e) override
    {
        if (e->modifiers() & Qt::ControlModifier) { zoomBy(e->angleDelta().y() > 0 ? 1.15 : 1 / 1.15); e->accept(); }
        else QGraphicsView::wheelEvent(e);
    }
};
