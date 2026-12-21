#pragma once

#include "../core/geometry.h"
#include "../core/settings.h"

#include <QFontMetricsF>
#include <QGraphicsItem>
#include <QGraphicsSceneHoverEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPainterPathStroker>
#include <QPen>
#include <QPolygonF>
#include <QStyleOptionGraphicsItem>
#include <QUuid>
#include <QtMath>
#include <cmath>

namespace merise {

enum class Kind {
    Entity = 0,
    Association = 1,
    Table = 2,
    Event = 3,
    Operation = 4,
    Actor = 5,
    Decision = 6,
    Rect = 7,
    Ellipse = 8,
    Text = 9
};

enum class HandlePos {
    None = -1,
    TopLeft = 0, Top = 1, TopRight = 2, Right = 3,
    BottomRight = 4, Bottom = 5, BottomLeft = 6, Left = 7
};

enum class PortPos {
    None = -1,
    North = 0, East = 1, South = 2, West = 3
};

inline QString defaultText(Kind k)
{
    switch (k) {
    case Kind::Entity:      return QStringLiteral("ENTITÉ\n#identifiant\nattribut 1\nattribut 2");
    case Kind::Association: return QStringLiteral("ASSOCIATION\nattribut");
    case Kind::Table:       return QStringLiteral("TABLE\n#clé_primaire\nattribut\nclé_étrangère");
    case Kind::Event:       return QStringLiteral("Événement");
    case Kind::Operation:   return QStringLiteral("OPÉRATION\nRègle d'émission");
    case Kind::Actor:       return QStringLiteral("Acteur");
    case Kind::Decision:    return QStringLiteral("Condition");
    case Kind::Rect:        return QStringLiteral("Rectangle");
    case Kind::Ellipse:     return QStringLiteral("Ellipse");
    case Kind::Text:        return QStringLiteral("Texte");
    }
    return QStringLiteral("Texte");
}

inline QString kindLabel(Kind k)
{
    switch (k) {
    case Kind::Entity:      return QStringLiteral("Entité");
    case Kind::Association: return QStringLiteral("Association");
    case Kind::Table:       return QStringLiteral("Table");
    case Kind::Event:       return QStringLiteral("Événement");
    case Kind::Operation:   return QStringLiteral("Opération");
    case Kind::Actor:       return QStringLiteral("Acteur / domaine");
    case Kind::Decision:    return QStringLiteral("Condition");
    case Kind::Rect:        return QStringLiteral("Rectangle");
    case Kind::Ellipse:     return QStringLiteral("Ellipse");
    case Kind::Text:        return QStringLiteral("Texte");
    }
    return QStringLiteral("Élément");
}

class LinkItem;

// ---------------------------------------------------------------- ShapeItem
class ShapeItem : public QGraphicsItem
{
public:
    int uid = 0;
    Kind kind = Kind::Entity;
    QString text;
    QString description;
    QString layerId = QStringLiteral("default");
    QString groupId;
    bool locked = false;
    bool customSized = false;
    bool showHandles = true;
    bool hovered = false;
    QSizeF size;
    QList<LinkItem*> links;

    ShapeItem(Kind k, const QString& t, int id = 0)
        : uid(id), kind(k), text(t)
    {
        setFlags(ItemIsMovable | ItemIsSelectable | ItemSendsGeometryChanges);
        setAcceptHoverEvents(true);
        autoSize();
    }

    ~ShapeItem() override;

    static QFont baseFont(bool bold = false)
    {
        // Strictly pixelSize (Bug 1 fix: identical sizing on Screen, PNG, SVG, PDF)
        return SettingsManager::instance().settings().shapeFont(bold);
    }

    static QFont cardFont()
    {
        return SettingsManager::instance().settings().cardFont();
    }

    bool compartment() const
    {
        return kind == Kind::Entity || kind == Kind::Association
            || kind == Kind::Table || kind == Kind::Operation;
    }

    bool roundish() const
    {
        return kind == Kind::Ellipse || kind == Kind::Event;
    }

    QString title() const { return text.section('\n', 0, 0); }

    QRectF body() const
    {
        return QRectF(-size.width() / 2.0, -size.height() / 2.0, size.width(), size.height());
    }

    QRectF sceneBody() const
    {
        const QRectF b = body();
        return QRectF(pos() + b.topLeft(), b.size());
    }

    QRectF boundingRect() const override
    {
        // Extra margin to encompass resize handles and connection ports
        return body().adjusted(-18.0, -18.0, 18.0, 18.0);
    }

    QPainterPath shape() const override
    {
        QPainterPath p;
        p.addRect(body().adjusted(-2.0, -2.0, 2.0, 2.0));
        return p;
    }

    void setLocked(bool on)
    {
        locked = on;
        setFlag(ItemIsMovable, !on);
        update();
    }

    void aboutToChange() { prepareGeometryChange(); }

    void autoSize()
    {
        prepareGeometryChange();
        QFontMetricsF fm(baseFont(false));
        QFontMetricsF fmb(baseFont(true));
        const QStringList lines = text.split('\n');
        qreal maxw = 0.0;
        for (int i = 0; i < lines.size(); ++i) {
            const QString line = lines[i].startsWith('#') && i > 0 ? lines[i].mid(1) : lines[i];
            const qreal w = (i == 0 ? fmb : fm).horizontalAdvance(line);
            maxw = qMax(maxw, w);
        }
        const qreal lh = fm.height() + 5.0;
        const int n = qMax(1, int(lines.size()));
        qreal w = 0.0, h = 0.0;
        if (compartment()) {
            w = qMax<qreal>(140.0, maxw + 36.0);
            h = (lh + 10.0) + (n > 1 ? (n - 1) * lh + 14.0 : 0.0);
            h = qMax<qreal>(h, 48.0);
        } else if (kind == Kind::Text) {
            w = qMax<qreal>(60.0, maxw + 18.0);
            h = qMax<qreal>(28.0, n * lh + 10.0);
        } else {
            const bool r = roundish() || kind == Kind::Decision;
            w = qMax<qreal>(r ? 120.0 : 120.0, maxw + (r ? 52.0 : 32.0));
            h = qMax<qreal>(r ? 60.0 : 46.0, n * lh + (r ? 28.0 : 18.0));
        }
        const int snap = 10;
        size = QSizeF(qCeil(w / snap) * snap, qCeil(h / snap) * snap);
        customSized = false;
    }

    QSizeF minimumSize() const
    {
        if (kind == Kind::Text) return QSizeF(40.0, 22.0);
        if (compartment()) return QSizeF(90.0, 44.0);
        return QSizeF(60.0, 36.0);
    }

    QPointF handleScenePos(HandlePos hp) const
    {
        const QRectF r = sceneBody();
        switch (hp) {
        case HandlePos::TopLeft:     return r.topLeft();
        case HandlePos::Top:         return QPointF(r.center().x(), r.top());
        case HandlePos::TopRight:    return r.topRight();
        case HandlePos::Right:       return QPointF(r.right(), r.center().y());
        case HandlePos::BottomRight: return r.bottomRight();
        case HandlePos::Bottom:      return QPointF(r.center().x(), r.bottom());
        case HandlePos::BottomLeft:  return r.bottomLeft();
        case HandlePos::Left:        return QPointF(r.left(), r.center().y());
        case HandlePos::None:        break;
        }
        return pos();
    }

    HandlePos hitResizeHandle(const QPointF& scenePt, qreal tol = 7.0) const
    {
        if (!isSelected() || locked || !showHandles) return HandlePos::None;
        for (int i = 0; i < 8; ++i) {
            const HandlePos hp = static_cast<HandlePos>(i);
            if (QLineF(scenePt, handleScenePos(hp)).length() <= tol) return hp;
        }
        return HandlePos::None;
    }

    QPointF portScenePos(PortPos pp) const
    {
        const QRectF r = sceneBody();
        constexpr qreal offset = 12.0;
        switch (pp) {
        case PortPos::North: return QPointF(r.center().x(), r.top() - offset);
        case PortPos::East:  return QPointF(r.right() + offset, r.center().y());
        case PortPos::South: return QPointF(r.center().x(), r.bottom() + offset);
        case PortPos::West:  return QPointF(r.left() - offset, r.center().y());
        case PortPos::None:  break;
        }
        return pos();
    }

    PortPos hitPort(const QPointF& scenePt, qreal tol = 8.0) const
    {
        if (locked || !showHandles || !(isSelected() || hovered)) return PortPos::None;
        for (int i = 0; i < 4; ++i) {
            const PortPos pp = static_cast<PortPos>(i);
            if (QLineF(scenePt, portScenePos(pp)).length() <= tol) return pp;
        }
        return PortPos::None;
    }

    QPointF anchor(const QPointF& toward) const
    {
        const QPointF d = toward - pos();
        if (qFuzzyIsNull(d.x()) && qFuzzyIsNull(d.y())) return pos();
        const qreal hw = qMax<qreal>(1.0, size.width() / 2.0);
        const qreal hh = qMax<qreal>(1.0, size.height() / 2.0);
        qreal t = 1.0;
        if (roundish()) {
            t = 1.0 / std::sqrt((d.x() * d.x()) / (hw * hw) + (d.y() * d.y()) / (hh * hh));
        } else if (kind == Kind::Decision) {
            t = 1.0 / (qAbs(d.x()) / hw + qAbs(d.y()) / hh);
        } else {
            t = 1.0 / qMax(qAbs(d.x()) / hw, qAbs(d.y()) / hh);
        }
        return pos() + d * t;
    }

    QColor headerColor(const ThemePalette& pal) const
    {
        switch (kind) {
        case Kind::Entity:      return pal.entityHeader;
        case Kind::Association: return pal.assocHeader;
        case Kind::Table:       return pal.tableHeader;
        case Kind::Operation:   return pal.operationHeader;
        default:                return pal.entityHeader;
        }
    }

    QColor fillColor(const ThemePalette& pal) const
    {
        switch (kind) {
        case Kind::Entity:      return pal.entityFill;
        case Kind::Association: return pal.assocFill;
        case Kind::Table:       return pal.tableFill;
        case Kind::Event:       return pal.eventFill;
        case Kind::Operation:   return pal.operationFill;
        case Kind::Actor:       return pal.actorFill;
        case Kind::Decision:    return pal.decisionFill;
        default:                return pal.generalFill;
        }
    }

    // Renders shape using active theme palette (or an override light palette during export)
    void paintWithPalette(QPainter* p, const ThemePalette& pal, bool exporting) const
    {
        p->setRenderHint(QPainter::Antialiasing, true);
        const QRectF r = body();
        const QFont f = baseFont(false);
        const QFont b = baseFont(true);
        const qreal lh = QFontMetricsF(f).height() + 5.0;
        const qreal hh = lh + 10.0;
        const bool sel = isSelected() && !exporting;
        const QPen pen(sel ? pal.selection : pal.shapeBorder, sel ? 2.1 : 1.3);

        if (kind == Kind::Text) {
            p->setFont(f);
            p->setPen(pal.shapeText);
            p->drawText(r.adjusted(6, 2, -6, -2), Qt::AlignVCenter | Qt::AlignLeft | Qt::TextWordWrap, text);
            if (sel) {
                p->setPen(QPen(pal.selection, 1.1, Qt::DashLine));
                p->setBrush(Qt::NoBrush);
                p->drawRect(r);
            }
        } else {
            QPainterPath path;
            if (compartment()) {
                const qreal rad = (kind == Kind::Association || kind == Kind::Operation) ? 12.0 : 3.0;
                path.addRoundedRect(r, rad, rad);
            } else if (roundish()) {
                path.addEllipse(r);
            } else if (kind == Kind::Decision) {
                QPolygonF poly;
                poly << QPointF(r.center().x(), r.top())
                     << QPointF(r.right(), r.center().y())
                     << QPointF(r.center().x(), r.bottom())
                     << QPointF(r.left(), r.center().y());
                path.addPolygon(poly);
                path.closeSubpath();
            } else {
                path.addRect(r);
            }

            p->fillPath(path, fillColor(pal));

            if (compartment()) {
                p->save();
                p->setClipPath(path);
                p->fillRect(QRectF(r.left(), r.top(), r.width(), hh), headerColor(pal));
                p->restore();
            }

            p->setPen(pen);
            p->setBrush(Qt::NoBrush);
            p->drawPath(path);

            if (compartment()) {
                p->setPen(QPen(sel ? pal.selection : pal.shapeBorder, 1.0));
                p->drawLine(QPointF(r.left(), r.top() + hh), QPointF(r.right(), r.top() + hh));
                const QStringList lines = text.split('\n');
                p->setFont(b);
                p->setPen(pal.shapeText);
                p->drawText(QRectF(r.left() + 6, r.top(), r.width() - 12, hh),
                            Qt::AlignCenter | Qt::TextSingleLine, lines.value(0));
                qreal y = r.top() + hh + 6.0;
                for (int i = 1; i < lines.size(); ++i) {
                    if (y + lh * 0.5 > r.bottom() - 2.0) break;
                    QFont fi = f;
                    QString t = lines[i];
                    if (t.startsWith('#')) {
                        fi.setUnderline(true);
                        t = t.mid(1);
                    }
                    p->setFont(fi);
                    p->drawText(QRectF(r.left() + 12, y, r.width() - 20, lh),
                                Qt::AlignVCenter | Qt::AlignLeft, t);
                    y += lh;
                }
            } else {
                p->setFont(kind == Kind::Actor ? b : f);
                p->setPen(pal.shapeText);
                p->drawText(r.adjusted(8, 4, -8, -4), Qt::AlignCenter | Qt::TextWordWrap, text);
            }
        }

        if (exporting || !showHandles) return;

        // Subtle lock indicator in top-right corner
        if (locked) {
            p->save();
            p->setPen(QPen(pal.textSecondary, 1.2));
            p->setBrush(pal.uiPanelBg);
            const QRectF badge(r.right() - 14, r.top() + 3, 11, 11);
            p->drawRoundedRect(badge, 2, 2);
            p->setFont(cardFont());
            p->drawText(badge, Qt::AlignCenter, QStringLiteral("L"));
            p->restore();
        }

        // Resize handles when selected and unlocked
        if (sel && !locked) {
            p->save();
            p->setPen(QPen(pal.handleColor, 1.2));
            p->setBrush(pal.pageBg);
            const qreal hs = 6.0;
            const QPointF pts[8] = {
                r.topLeft(), QPointF(r.center().x(), r.top()), r.topRight(),
                QPointF(r.right(), r.center().y()), r.bottomRight(),
                QPointF(r.center().x(), r.bottom()), r.bottomLeft(),
                QPointF(r.left(), r.center().y())
            };
            for (const QPointF& pt : pts) {
                p->drawRect(QRectF(pt.x() - hs / 2.0, pt.y() - hs / 2.0, hs, hs));
            }
            p->restore();
        }

        // Quick connection ports on hover or selection (always accessible Liaison tool!)
        if ((sel || hovered) && !locked) {
            p->save();
            p->setPen(QPen(pal.accent, 1.2));
            p->setBrush(pal.accent);
            const qreal off = 12.0;
            const QPointF ports[4] = {
                QPointF(r.center().x(), r.top() - off),
                QPointF(r.right() + off, r.center().y()),
                QPointF(r.center().x(), r.bottom() + off),
                QPointF(r.left() - off, r.center().y())
            };
            for (const QPointF& pt : ports) {
                p->setOpacity(hovered || sel ? 0.85 : 0.0);
                p->drawEllipse(pt, 4.0, 4.0);
            }
            p->restore();
        }
    }

    void paint(QPainter* p, const QStyleOptionGraphicsItem*, QWidget*) override;

    // Public flag so scene tells items cleanly when exporting
    static inline bool& isExportingFlag()
    {
        static bool f = false;
        return f;
    }

protected:
    void hoverEnterEvent(QGraphicsSceneHoverEvent* e) override
    {
        hovered = true;
        update();
        QGraphicsItem::hoverEnterEvent(e);
    }

    void hoverLeaveEvent(QGraphicsSceneHoverEvent* e) override
    {
        hovered = false;
        update();
        QGraphicsItem::hoverLeaveEvent(e);
    }

    QVariant itemChange(GraphicsItemChange c, const QVariant& v) override;
};

// ---------------------------------------------------------------- LinkItem
class LinkItem : public QGraphicsItem
{
public:
    ShapeItem* a = nullptr;
    ShapeItem* b = nullptr;
    QString la; // cardinality near a
    QString lb; // cardinality near b
    QString layerId = QStringLiteral("default");
    bool arrow = false;
    bool locked = false;

    LinkItem(ShapeItem* A, ShapeItem* B, bool arr = false)
        : a(A), b(B), arrow(arr)
    {
        setFlag(ItemIsSelectable);
        setZValue(-10.0);
        if (a) a->links << this;
        if (b && b != a) b->links << this;
    }

    ~LinkItem() override
    {
        if (a) a->links.removeAll(this);
        if (b && b != a) b->links.removeAll(this);
    }

    bool isReflexive() const { return a && a == b; }

    void detach(ShapeItem* s)
    {
        if (a == s) a = nullptr;
        if (b == s) b = nullptr;
    }

    void aboutToChange() { prepareGeometryChange(); }

    QLineF line() const
    {
        if (!a || !b || a == b) return QLineF();
        return QLineF(a->anchor(b->pos()), b->anchor(a->pos()));
    }

    QPainterPath reflexivePath() const
    {
        QPainterPath path;
        if (!a) return path;
        const QRectF r = a->sceneBody();
        const QPointF start(r.right() - 18.0, r.top());
        const QPointF end(r.right(), r.top() + 20.0);
        const QPointF c1(r.right() - 18.0, r.top() - 56.0);
        const QPointF c2(r.right() + 56.0, r.top() + 20.0);
        path.moveTo(start);
        path.cubicTo(c1, c2, end);
        return path;
    }

    QPainterPath shape() const override
    {
        if (!a || !b) return QPainterPath();
        QPainterPath p;
        if (isReflexive()) {
            p = reflexivePath();
        } else {
            const QLineF l = line();
            p.moveTo(l.p1());
            p.lineTo(l.p2());
        }
        QPainterPathStroker s;
        s.setWidth(14.0);
        return s.createStroke(p);
    }

    QRectF boundingRect() const override
    {
        if (!a || !b) return QRectF();
        return shape().boundingRect().adjusted(-48.0, -48.0, 48.0, 48.0);
    }

    void paintWithPalette(QPainter* p, const ThemePalette& pal, bool exporting) const
    {
        if (!a || !b) return;
        p->setRenderHint(QPainter::Antialiasing, true);
        const bool sel = isSelected() && !exporting;
        const QColor c = sel ? pal.selection : pal.linkColor;
        p->setPen(QPen(c, sel ? 2.2 : 1.4, Qt::SolidLine, Qt::RoundCap));
        p->setBrush(Qt::NoBrush);

        auto drawCardBadge = [&](const QPointF& at, const QString& t) {
            if (t.trimmed().isEmpty()) return;
            const QFont f = ShapeItem::cardFont();
            QFontMetricsF fm(f);
            const qreal w = fm.horizontalAdvance(t) + 8.0;
            const qreal h = fm.height() + 2.0;
            const QRectF box(at.x() - w / 2.0, at.y() - h / 2.0, w, h);
            p->save();
            p->setPen(Qt::NoPen);
            p->setBrush(pal.cardBg);
            p->drawRoundedRect(box, 3.0, 3.0);
            p->setFont(f);
            p->setPen(pal.cardColor);
            p->drawText(box, Qt::AlignCenter, t);
            p->restore();
        };

        if (isReflexive()) {
            const QPainterPath rp = reflexivePath();
            p->drawPath(rp);
            const QRectF r = a->sceneBody();
            if (arrow) {
                const QPointF tip = rp.pointAtPercent(1.0);
                const QPointF prev = rp.pointAtPercent(0.95);
                const QLineF seg(prev, tip);
                if (seg.length() > 0.1) {
                    const QPointF u = (seg.p2() - seg.p1()) / seg.length();
                    const QPointF n(-u.y(), u.x());
                    QPolygonF h;
                    h << tip << tip - u * 11.0 + n * 5.0 << tip - u * 11.0 - n * 5.0;
                    p->setBrush(c);
                    p->drawPolygon(h);
                }
            }
            drawCardBadge(QPointF(r.right() - 18.0, r.top() - 22.0), la);
            drawCardBadge(QPointF(r.right() + 28.0, r.top() + 20.0), lb);
            return;
        }

        const QLineF l = line();
        if (l.length() < 1.0) return;
        p->drawLine(l);
        const QPointF u = (l.p2() - l.p1()) / l.length();
        const QPointF n(-u.y(), u.x());
        if (arrow) {
            QPolygonF h;
            h << l.p2() << l.p2() - u * 11.0 + n * 5.0 << l.p2() - u * 11.0 - n * 5.0;
            p->save();
            p->setBrush(c);
            p->drawPolygon(h);
            p->restore();
        }
        drawCardBadge(l.p1() + u * 26.0 + n * 13.0, la);
        drawCardBadge(l.p2() - u * 26.0 + n * 13.0, lb);
    }

    void paint(QPainter* p, const QStyleOptionGraphicsItem*, QWidget*) override
    {
        const bool exp = ShapeItem::isExportingFlag();
        const ThemePalette pal = exp ? themeById(QStringLiteral("light_neutral"))
                                     : SettingsManager::instance().activePalette();
        paintWithPalette(p, pal, exp);
    }
};

// Out-of-class inline definitions now that LinkItem is complete
inline ShapeItem::~ShapeItem()
{
    const auto copy = links;
    links.clear();
    for (LinkItem* l : copy) {
        if (l) l->detach(this);
    }
}

inline void ShapeItem::paint(QPainter* p, const QStyleOptionGraphicsItem*, QWidget*)
{
    const bool exp = isExportingFlag();
    const ThemePalette pal = exp ? themeById(QStringLiteral("light_neutral"))
                                 : SettingsManager::instance().activePalette();
    paintWithPalette(p, pal, exp);
}

inline bool& snapSuspended()
{
    static bool s = false;
    return s;
}

inline QVariant ShapeItem::itemChange(GraphicsItemChange c, const QVariant& v)
{
    if (c == ItemPositionChange) {
        QPointF next = v.toPointF();
        if (scene() && !snapSuspended()) {
            const auto& st = SettingsManager::instance().settings();
            if (st.snapToGrid && st.gridSize > 0) {
                const auto target = st.snapTarget == SnapTarget::TopLeft
                    ? geom::SnapTarget::TopLeft
                    : geom::SnapTarget::Center;
                const auto snapped = geom::snapCenterForRect(
                    geom::PointD{next.x(), next.y()},
                    geom::SizeD{size.width(), size.height()},
                    st.gridSize,
                    target);
                next = QPointF(snapped.x, snapped.y);
            }
        }
        // Only invalidate attached links if position genuinely changed (Bug 4 perf fix)
        if (next != pos()) {
            for (LinkItem* l : links) {
                if (l) l->aboutToChange();
            }
        }
        return next;
    } else if (c == ItemPositionHasChanged) {
        for (LinkItem* l : links) {
            if (l) l->update();
        }
    }
    return QGraphicsItem::itemChange(c, v);
}

} // namespace merise
