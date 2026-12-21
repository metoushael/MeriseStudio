#pragma once
#include <QGraphicsItem>
#include <QPainter>
#include <QPainterPath>
#include <QPainterPathStroker>
#include <QFontMetricsF>
#include <QStyleOptionGraphicsItem>
#include <QtMath>
#include <cmath>

inline int& gridSize() { static int g = 20; return g; }
inline bool& snapOn() { static bool s = true; return s; }

enum class Kind { Entity, Association, Table, Event, Operation, Actor, Decision, Rect, Ellipse, Text };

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
    default:                return QStringLiteral("Texte");
    }
}

class LinkItem;

// ---------------------------------------------------------------- Forme
class ShapeItem : public QGraphicsItem
{
public:
    Kind kind;
    QString text;
    QSizeF size;
    QList<LinkItem*> links;

    ShapeItem(Kind k, const QString& t) : kind(k), text(t)
    {
        setFlags(ItemIsMovable | ItemIsSelectable | ItemSendsGeometryChanges);
        autoSize();
    }

    static QFont baseFont() { return QFont(QStringLiteral("Segoe UI"), 9); }
    bool compartment() const { return kind == Kind::Entity || kind == Kind::Association || kind == Kind::Table || kind == Kind::Operation; }
    bool roundish() const { return kind == Kind::Ellipse || kind == Kind::Event; }
    QString title() const { return text.section('\n', 0, 0); }
    QRectF body() const { return QRectF(-size.width() / 2, -size.height() / 2, size.width(), size.height()); }
    QRectF boundingRect() const override { return body().adjusted(-3, -3, 3, 3); }
    QPainterPath shape() const override { QPainterPath p; p.addRect(body()); return p; }

    void autoSize()
    {
        prepareGeometryChange();
        QFontMetricsF fm(baseFont());
        const QStringList lines = text.split('\n');
        qreal maxw = 0;
        for (const QString& l : lines) maxw = qMax(maxw, fm.horizontalAdvance(l));
        const qreal lh = fm.height() + 4;
        const int n = lines.size();
        qreal w, h;
        if (compartment()) {
            w = qMax<qreal>(130, maxw * 1.1 + 30);
            h = (lh + 10) + (n > 1 ? (n - 1) * lh + 12 : 0);
            h = qMax<qreal>(h, 44);
        } else if (kind == Kind::Text) {
            w = maxw + 12; h = n * lh + 8;
        } else {
            const bool r = roundish() || kind == Kind::Decision;
            w = qMax<qreal>(r ? 120 : 110, maxw + (r ? 50 : 30));
            h = qMax<qreal>(r ? 60 : 46, n * lh + (r ? 30 : 18));
        }
        size = QSizeF(qCeil(w / 10) * 10, qCeil(h / 10) * 10);
    }

    // Point où une liaison touche le contour de la forme, en direction de "toward".
    QPointF anchor(const QPointF& toward) const
    {
        const QPointF d = toward - pos();
        if (d.isNull()) return pos();
        const qreal hw = size.width() / 2, hh = size.height() / 2;
        qreal t;
        if (roundish())                    t = 1.0 / std::sqrt(d.x() * d.x() / (hw * hw) + d.y() * d.y() / (hh * hh));
        else if (kind == Kind::Decision)   t = 1.0 / (qAbs(d.x()) / hw + qAbs(d.y()) / hh);
        else                               t = 1.0 / qMax(qAbs(d.x()) / hw, qAbs(d.y()) / hh);
        return pos() + d * t;
    }

    QColor headerColor() const
    {
        switch (kind) {
        case Kind::Entity:      return QColor("#DCE6F4");
        case Kind::Association: return QColor("#FBE5D6");
        case Kind::Table:       return QColor("#E2EFDA");
        default:                return QColor("#FFF2CC");
        }
    }

    void paint(QPainter* p, const QStyleOptionGraphicsItem*, QWidget*) override
    {
        p->setRenderHint(QPainter::Antialiasing);
        const QRectF r = body();
        QFont f = baseFont(), b = f;
        b.setBold(true);
        const qreal lh = QFontMetricsF(f).height() + 4;
        const qreal hh = lh + 10;
        const bool sel = isSelected();
        const QPen pen(sel ? QColor("#2B579A") : QColor("#3B3B3B"), sel ? 2.0 : 1.3);

        if (kind == Kind::Text) {
            p->setFont(f);
            p->setPen(QColor("#222222"));
            p->drawText(r.adjusted(6, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft, text);
            if (sel) {
                p->setPen(QPen(QColor("#2B579A"), 1, Qt::DashLine));
                p->setBrush(Qt::NoBrush);
                p->drawRect(r);
            }
            return;
        }

        QPainterPath path;
        if (compartment()) {
            const qreal rad = (kind == Kind::Association || kind == Kind::Operation) ? 12 : 2;
            path.addRoundedRect(r, rad, rad);
        } else if (roundish()) {
            path.addEllipse(r);
        } else if (kind == Kind::Decision) {
            path.addPolygon(QPolygonF() << QPointF(r.center().x(), r.top()) << QPointF(r.right(), r.center().y())
                                        << QPointF(r.center().x(), r.bottom()) << QPointF(r.left(), r.center().y()));
            path.closeSubpath();
        } else {
            path.addRect(r);
        }

        QColor fill = Qt::white;
        if (kind == Kind::Event) fill = QColor("#FFF2CC");
        else if (kind == Kind::Actor) fill = QColor("#EDEDED");
        else if (kind == Kind::Decision) fill = QColor("#F4F4F4");
        p->fillPath(path, fill);

        if (compartment()) {
            p->save();
            p->setClipPath(path);
            p->fillRect(QRectF(r.left(), r.top(), r.width(), hh), headerColor());
            p->restore();
        }
        p->setPen(pen);
        p->setBrush(Qt::NoBrush);
        p->drawPath(path);

        if (compartment()) {
            p->drawLine(QPointF(r.left(), r.top() + hh), QPointF(r.right(), r.top() + hh));
            const QStringList lines = text.split('\n');
            p->setFont(b);
            p->setPen(QColor("#1F1F1F"));
            p->drawText(QRectF(r.left(), r.top(), r.width(), hh), Qt::AlignCenter, lines.value(0));
            qreal y = r.top() + hh + 6;
            for (int i = 1; i < lines.size(); ++i) {
                QFont fi = f;
                QString t = lines[i];
                if (t.startsWith('#')) { fi.setUnderline(true); t = t.mid(1); }   // identifiant souligné
                p->setFont(fi);
                p->drawText(QRectF(r.left() + 12, y, r.width() - 20, lh), Qt::AlignVCenter | Qt::AlignLeft, t);
                y += lh;
            }
        } else {
            p->setFont(kind == Kind::Actor ? b : f);
            p->setPen(QColor("#1F1F1F"));
            p->drawText(r.adjusted(8, 4, -8, -4), Qt::AlignCenter | Qt::TextWordWrap, text);
        }
    }

protected:
    QVariant itemChange(GraphicsItemChange c, const QVariant& v) override;
};

// ---------------------------------------------------------------- Liaison
class LinkItem : public QGraphicsItem
{
public:
    ShapeItem *a, *b;
    QString la, lb;      // cardinalités (côté a / côté b)
    bool arrow;

    LinkItem(ShapeItem* A, ShapeItem* B, bool arr = false) : a(A), b(B), arrow(arr)
    {
        setFlag(ItemIsSelectable);
        setZValue(-1);
        a->links << this;
        b->links << this;
    }
    ~LinkItem() override { a->links.removeAll(this); b->links.removeAll(this); }

    void aboutToChange() { prepareGeometryChange(); }
    QLineF line() const { return QLineF(a->anchor(b->pos()), b->anchor(a->pos())); }

    QPainterPath shape() const override
    {
        const QLineF l = line();
        QPainterPath p;
        p.moveTo(l.p1());
        p.lineTo(l.p2());
        QPainterPathStroker s;
        s.setWidth(12);
        return s.createStroke(p);
    }
    QRectF boundingRect() const override { return shape().boundingRect().adjusted(-45, -45, 45, 45); }

    void paint(QPainter* p, const QStyleOptionGraphicsItem*, QWidget*) override
    {
        p->setRenderHint(QPainter::Antialiasing);
        const QLineF l = line();
        if (l.length() < 1) return;
        const QColor c = isSelected() ? QColor("#2B579A") : QColor("#3B3B3B");
        p->setPen(QPen(c, isSelected() ? 2.0 : 1.3));
        p->drawLine(l);
        const QPointF u = (l.p2() - l.p1()) / l.length();
        const QPointF n(-u.y(), u.x());
        if (arrow) {
            QPolygonF h;
            h << l.p2() << l.p2() - u * 11 + n * 5 << l.p2() - u * 11 - n * 5;
            p->setBrush(c);
            p->drawPolygon(h);
        }
        QFont f = ShapeItem::baseFont();
        f.setBold(true);
        f.setPointSize(8);
        p->setFont(f);
        p->setPen(QColor("#1F3864"));
        auto label = [&](const QPointF& at, const QString& t) {
            p->drawText(QRectF(at.x() - 24, at.y() - 9, 48, 18), Qt::AlignCenter, t);
        };
        label(l.p1() + u * 24 + n * 12, la);
        label(l.p2() - u * 24 + n * 12, lb);
    }
};

inline QVariant ShapeItem::itemChange(GraphicsItemChange c, const QVariant& v)
{
    if (c == ItemPositionChange) {
        for (LinkItem* l : links) l->aboutToChange();
        if (scene() && snapOn()) {
            const QPointF p = v.toPointF();
            const int g = gridSize();
            return QPointF(qRound(p.x() / g) * g, qRound(p.y() / g) * g);
        }
    } else if (c == ItemPositionHasChanged) {
        for (LinkItem* l : links) l->update();
    }
    return QGraphicsItem::itemChange(c, v);
}
