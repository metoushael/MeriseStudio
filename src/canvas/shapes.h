#pragma once

#include "../core/geometry.h"
#include "../core/settings.h"

#include <QFontMetricsF>
#include <QGraphicsItem>
#include <QGraphicsSceneHoverEvent>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QPair>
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
    Text = 9,
    CIF = 10,
    Inheritance = 11,
    Synchronization = 12,
    Constraint = 13
};

enum class LinkStyle {
    Standard = 0,
    Arrow = 1,
    Dashed = 2,
    Inheritance = 3,
    Relative = 4,
    Cif = 5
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

struct AttributeDef {
    QString name;
    QString type;
    bool primaryKey = false;
    bool notNull = false;
    bool unique = false;
    bool autoIncrement = false;
    QString defaultValue;
    QString description;

    QString toDisplayLine() const
    {
        QString line = primaryKey ? QStringLiteral("#") : QString();
        line += name.trimmed();
        if (!type.trimmed().isEmpty()) {
            line += QStringLiteral(" : ") + type.trimmed();
        }
        return line;
    }

    static AttributeDef fromDisplayLine(QString raw)
    {
        AttributeDef a;
        raw = raw.trimmed();
        if (raw.startsWith('#')) {
            a.primaryKey = true;
            a.notNull = true;
            raw = raw.mid(1).trimmed();
        }
        if (raw.contains(':')) {
            a.name = raw.section(':', 0, 0).trimmed();
            a.type = raw.section(':', 1).trimmed();
        } else {
            a.name = raw;
        }
        return a;
    }

    QJsonObject toJson() const
    {
        QJsonObject o;
        o[QStringLiteral("n")] = name;
        o[QStringLiteral("t")] = type;
        o[QStringLiteral("pk")] = primaryKey;
        o[QStringLiteral("nn")] = notNull;
        o[QStringLiteral("uq")] = unique;
        o[QStringLiteral("ai")] = autoIncrement;
        if (!defaultValue.isEmpty()) o[QStringLiteral("def")] = defaultValue;
        if (!description.isEmpty()) o[QStringLiteral("d")] = description;
        return o;
    }

    static AttributeDef fromJson(const QJsonObject& o)
    {
        AttributeDef a;
        a.name = o.value(QStringLiteral("n")).toString();
        a.type = o.value(QStringLiteral("t")).toString();
        a.primaryKey = o.value(QStringLiteral("pk")).toBool(false);
        a.notNull = o.value(QStringLiteral("nn")).toBool(a.primaryKey);
        a.unique = o.value(QStringLiteral("uq")).toBool(false);
        a.autoIncrement = o.value(QStringLiteral("ai")).toBool(false);
        a.defaultValue = o.value(QStringLiteral("def")).toString();
        a.description = o.value(QStringLiteral("d")).toString();
        return a;
    }
};

inline QStringList commonSqlTypes()
{
    return {
        QString(),
        QStringLiteral("INT"),
        QStringLiteral("BIGINT"),
        QStringLiteral("SMALLINT"),
        QStringLiteral("VARCHAR(50)"),
        QStringLiteral("VARCHAR(100)"),
        QStringLiteral("VARCHAR(255)"),
        QStringLiteral("TEXT"),
        QStringLiteral("CHAR(1)"),
        QStringLiteral("DECIMAL(10,2)"),
        QStringLiteral("FLOAT"),
        QStringLiteral("BOOLEAN"),
        QStringLiteral("DATE"),
        QStringLiteral("TIME"),
        QStringLiteral("DATETIME"),
        QStringLiteral("TIMESTAMP"),
        QStringLiteral("UUID"),
        QStringLiteral("BLOB")
    };
}

inline QString constraintLabel(const QString& code)
{
    const QString c = code.trimmed().toUpper();
    if (c == QStringLiteral("XT")) return QStringLiteral("XT — Partition (Exclusion + Totalité)");
    if (c == QStringLiteral("T"))  return QStringLiteral("T — Totalité");
    if (c == QStringLiteral("X"))  return QStringLiteral("X — Exclusion");
    if (c == QStringLiteral("I"))  return QStringLiteral("I — Inclusion");
    if (c == QStringLiteral("S"))  return QStringLiteral("S — Simultanéité");
    if (c == QStringLiteral("="))  return QStringLiteral("= — Égalité");
    return QStringLiteral("(Libre / aucune contrainte)");
}

inline QString defaultText(Kind k)
{
    switch (k) {
    case Kind::Entity:          return QStringLiteral("ENTITÉ\n#identifiant : INT\nattribut_1 : VARCHAR(50)\nattribut_2 : VARCHAR(100)");
    case Kind::Association:     return QStringLiteral("ASSOCIATION\nattribut : VARCHAR(50)");
    case Kind::Table:           return QStringLiteral("TABLE\n#cle_primaire : INT\nattribut : VARCHAR(100)\ncle_etrangere : INT");
    case Kind::Event:           return QStringLiteral("Événement");
    case Kind::Operation:       return QStringLiteral("OPÉRATION\nRègle d'émission");
    case Kind::Actor:           return QStringLiteral("Acteur");
    case Kind::Decision:        return QStringLiteral("Condition");
    case Kind::Rect:            return QStringLiteral("Rectangle");
    case Kind::Ellipse:         return QStringLiteral("Ellipse");
    case Kind::Text:            return QStringLiteral("Texte");
    case Kind::CIF:             return QStringLiteral("CIF");
    case Kind::Inheritance:     return QStringLiteral("XT");
    case Kind::Synchronization: return QStringLiteral("ET");
    case Kind::Constraint:      return QStringLiteral("X");
    }
    return QStringLiteral("Texte");
}

inline QString kindLabel(Kind k)
{
    switch (k) {
    case Kind::Entity:          return QStringLiteral("Entité");
    case Kind::Association:     return QStringLiteral("Association");
    case Kind::Table:           return QStringLiteral("Table");
    case Kind::Event:           return QStringLiteral("Événement");
    case Kind::Operation:       return QStringLiteral("Opération");
    case Kind::Actor:           return QStringLiteral("Acteur / domaine");
    case Kind::Decision:        return QStringLiteral("Condition");
    case Kind::Rect:            return QStringLiteral("Rectangle");
    case Kind::Ellipse:         return QStringLiteral("Ellipse");
    case Kind::Text:            return QStringLiteral("Texte");
    case Kind::CIF:             return QStringLiteral("CIF");
    case Kind::Inheritance:     return QStringLiteral("Héritage");
    case Kind::Synchronization: return QStringLiteral("Synchronisation");
    case Kind::Constraint:      return QStringLiteral("Contrainte");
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
    QString constraintCode; // For Inheritance / Constraint ("XT", "T", "X", "I", "S", "=", "")
    QList<AttributeDef> attributes;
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
        if (k == Kind::Inheritance || k == Kind::Constraint) {
            constraintCode = t.trimmed().toUpper();
        }
        syncAttributesFromText();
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

    bool supportsStructuredAttrs() const
    {
        return kind == Kind::Entity || kind == Kind::Association || kind == Kind::Table;
    }

    bool roundish() const
    {
        return kind == Kind::Ellipse || kind == Kind::Event || kind == Kind::CIF || kind == Kind::Constraint;
    }

    bool isSymbolNode() const
    {
        return kind == Kind::CIF || kind == Kind::Inheritance || kind == Kind::Constraint;
    }

    QString title() const
    {
        if (kind == Kind::Inheritance || kind == Kind::Constraint) return constraintCode;
        return text.section('\n', 0, 0).trimmed();
    }

    void syncAttributesFromText()
    {
        if (!supportsStructuredAttrs()) return;
        QList<AttributeDef> parsed;
        const QStringList lines = text.split('\n').mid(1);
        for (const QString& ln : lines) {
            if (ln.trimmed().isEmpty()) continue;
            parsed.append(AttributeDef::fromDisplayLine(ln));
        }
        attributes = parsed;
    }

    void syncTextFromAttributes(const QString& newTitle)
    {
        QStringList lines;
        lines << (newTitle.trimmed().isEmpty() ? title() : newTitle.trimmed());
        for (const auto& a : attributes) {
            if (a.name.trimmed().isEmpty()) continue;
            lines << a.toDisplayLine();
        }
        text = lines.join(QLatin1Char('\n'));
    }

    void setConstraintCode(const QString& code)
    {
        constraintCode = code.trimmed().toUpper();
        text = constraintCode;
        update();
    }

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
        if (kind == Kind::CIF) {
            size = QSizeF(58.0, 38.0);
            customSized = false;
            return;
        }
        if (kind == Kind::Inheritance) {
            size = QSizeF(58.0, 48.0);
            customSized = false;
            return;
        }
        if (kind == Kind::Constraint) {
            size = QSizeF(42.0, 42.0);
            customSized = false;
            return;
        }
        if (kind == Kind::Synchronization) {
            QFontMetricsF fm(baseFont(true));
            const qreal w = qMax<qreal>(96.0, fm.horizontalAdvance(title()) + 36.0);
            size = QSizeF(qCeil(w / 10.0) * 10.0, 30.0);
            customSized = false;
            return;
        }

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
            w = qMax<qreal>(120.0, maxw + (r ? 52.0 : 32.0));
            h = qMax<qreal>(r ? 60.0 : 46.0, n * lh + (r ? 28.0 : 18.0));
        }
        const int snap = 10;
        size = QSizeF(qCeil(w / snap) * snap, qCeil(h / snap) * snap);
        customSized = false;
    }

    QSizeF minimumSize() const
    {
        if (kind == Kind::Constraint) return QSizeF(32.0, 32.0);
        if (kind == Kind::Inheritance || kind == Kind::CIF) return QSizeF(44.0, 32.0);
        if (kind == Kind::Synchronization) return QSizeF(60.0, 24.0);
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
        case Kind::Entity:          return pal.entityFill;
        case Kind::Association:     return pal.assocFill;
        case Kind::Table:           return pal.tableFill;
        case Kind::Event:           return pal.eventFill;
        case Kind::Operation:       return pal.operationFill;
        case Kind::Actor:           return pal.actorFill;
        case Kind::Decision:        return pal.decisionFill;
        case Kind::CIF:             return pal.assocHeader;
        case Kind::Inheritance:     return pal.pageBg;
        case Kind::Synchronization: return pal.uiHeaderBg;
        case Kind::Constraint:      return pal.eventFill;
        default:                    return pal.generalFill;
        }
    }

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
        } else if (kind == Kind::Inheritance) {
            // Classic Merise inheritance triangle with constraint code (XT / T / X / empty)
            QPolygonF tri;
            tri << QPointF(r.center().x(), r.top())
                << QPointF(r.right(), r.bottom())
                << QPointF(r.left(), r.bottom());
            QPainterPath path;
            path.addPolygon(tri);
            path.closeSubpath();
            p->fillPath(path, fillColor(pal));
            p->setPen(pen);
            p->setBrush(Qt::NoBrush);
            p->drawPath(path);
            p->setFont(b);
            p->setPen(pal.shapeText);
            p->drawText(r.adjusted(4, r.height() * 0.32, -4, -2), Qt::AlignCenter, constraintCode);
        } else if (kind == Kind::Synchronization) {
            // Classic MCT/MOT synchronization bar (trapezoid)
            const qreal inset = qMin<qreal>(12.0, r.width() * 0.14);
            QPolygonF trap;
            trap << QPointF(r.left() + inset, r.top())
                 << QPointF(r.right() - inset, r.top())
                 << QPointF(r.right(), r.bottom())
                 << QPointF(r.left(), r.bottom());
            QPainterPath path;
            path.addPolygon(trap);
            path.closeSubpath();
            p->fillPath(path, fillColor(pal));
            p->setPen(pen);
            p->setBrush(Qt::NoBrush);
            p->drawPath(path);
            p->setFont(b);
            p->setPen(pal.shapeText);
            p->drawText(r.adjusted(8, 0, -8, 0), Qt::AlignCenter | Qt::TextSingleLine, title());
        } else if (kind == Kind::CIF || kind == Kind::Constraint) {
            QPainterPath path;
            path.addEllipse(r);
            p->fillPath(path, fillColor(pal));
            p->setPen(kind == Kind::CIF ? QPen(sel ? pal.selection : pal.shapeBorder, sel ? 2.1 : 1.4, Qt::DashLine) : pen);
            p->setBrush(Qt::NoBrush);
            p->drawPath(path);
            p->setFont(b);
            p->setPen(pal.shapeText);
            p->drawText(r, Qt::AlignCenter, kind == Kind::CIF ? QStringLiteral("CIF") : constraintCode);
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

        if ((sel || hovered) && !locked) {
            p->save();
            p->setPen(QPen(pal.accent, 1.2));
            p->setBrush(pal.accent);
            p->setOpacity(0.85);
            const qreal off = 12.0;
            const QPointF ports[4] = {
                QPointF(r.center().x(), r.top() - off),
                QPointF(r.right() + off, r.center().y()),
                QPointF(r.center().x(), r.bottom() + off),
                QPointF(r.left() - off, r.center().y())
            };
            for (const QPointF& pt : ports) {
                p->drawEllipse(pt, 4.0, 4.0);
            }
            p->restore();
        }
    }

    void paint(QPainter* p, const QStyleOptionGraphicsItem*, QWidget*) override;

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
    QString la;      // cardinality near a
    QString lb;      // cardinality near b
    QString role;    // optional role name (reflexive / ternary)
    LinkStyle style = LinkStyle::Standard;
    bool relative = false; // relative identifier: displays "(1,1)" & migrates PK
    QString layerId = QStringLiteral("default");
    bool arrow = false;
    bool locked = false;

    LinkItem(ShapeItem* A, ShapeItem* B, bool arr = false)
        : a(A), b(B), style(arr ? LinkStyle::Arrow : LinkStyle::Standard), arrow(arr)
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

    // Index & count among parallel links sharing the same (a, b) pair
    QPair<int, int> parallelSlot() const
    {
        if (!a || !b || a == b) return {0, 1};
        QList<LinkItem*> same;
        for (LinkItem* l : a->links) {
            if (!l) continue;
            if ((l->a == a && l->b == b) || (l->a == b && l->b == a)) {
                same << l;
            }
        }
        return {qMax(0, same.indexOf(const_cast<LinkItem*>(this))), qMax(1, int(same.size()))};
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

    QPainterPath linkPath(QPointF* outMid = nullptr, QPointF* outNormal = nullptr) const
    {
        QPainterPath p;
        if (!a || !b) return p;
        if (isReflexive()) {
            p = reflexivePath();
            if (outMid) *outMid = p.pointAtPercent(0.5);
            if (outNormal) *outNormal = QPointF(0.0, -1.0);
            return p;
        }
        const QLineF l = line();
        if (l.length() < 0.5) return p;
        const QPointF u = (l.p2() - l.p1()) / l.length();
        const QPointF n(-u.y(), u.x());
        const auto slot = parallelSlot();
        if (slot.second > 1) {
            const qreal spread = 34.0;
            const qreal offset = (slot.first - (slot.second - 1) * 0.5) * spread;
            const QPointF ctrl = l.center() + n * offset * 2.0;
            p.moveTo(l.p1());
            p.quadTo(ctrl, l.p2());
            if (outMid) *outMid = p.pointAtPercent(0.5);
            if (outNormal) *outNormal = n;
        } else {
            p.moveTo(l.p1());
            p.lineTo(l.p2());
            if (outMid) *outMid = l.center();
            if (outNormal) *outNormal = n;
        }
        return p;
    }

    QPainterPath shape() const override
    {
        if (!a || !b) return QPainterPath();
        QPainterPathStroker s;
        s.setWidth(14.0);
        return s.createStroke(linkPath());
    }

    QRectF boundingRect() const override
    {
        if (!a || !b) return QRectF();
        return shape().boundingRect().adjusted(-54.0, -54.0, 54.0, 54.0);
    }

    QString formatCard(const QString& raw) const
    {
        const QString t = raw.trimmed();
        if (t.isEmpty()) return QString();
        if (relative && !t.startsWith('(')) return QStringLiteral("(") + t + QStringLiteral(")");
        return t;
    }

    void paintWithPalette(QPainter* p, const ThemePalette& pal, bool exporting) const
    {
        if (!a || !b) return;
        p->setRenderHint(QPainter::Antialiasing, true);
        const bool sel = isSelected() && !exporting;
        const QColor c = sel ? pal.selection : pal.linkColor;
        const bool isDashed = (style == LinkStyle::Dashed || style == LinkStyle::Cif);
        const bool showArrow = arrow || style == LinkStyle::Arrow || style == LinkStyle::Inheritance;
        p->setPen(QPen(c, sel ? 2.2 : (style == LinkStyle::Relative ? 1.8 : 1.4),
                       isDashed ? Qt::DashLine : Qt::SolidLine, Qt::RoundCap));
        p->setBrush(Qt::NoBrush);

        auto drawBadge = [&](const QPointF& at, const QString& t, bool italic = false) {
            if (t.trimmed().isEmpty()) return;
            QFont f = ShapeItem::cardFont();
            f.setItalic(italic);
            if (italic) f.setBold(false);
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

        QPointF mid, n;
        const QPainterPath lp = linkPath(&mid, &n);
        if (lp.isEmpty()) return;
        p->drawPath(lp);

        if (showArrow) {
            const QPointF tip = lp.pointAtPercent(1.0);
            const QPointF prev = lp.pointAtPercent(0.92);
            const QLineF seg(prev, tip);
            if (seg.length() > 0.1) {
                const QPointF u = (seg.p2() - seg.p1()) / seg.length();
                const QPointF hn(-u.y(), u.x());
                QPolygonF h;
                h << tip << tip - u * 11.0 + hn * 5.0 << tip - u * 11.0 - hn * 5.0;
                p->save();
                p->setBrush(style == LinkStyle::Inheritance ? pal.pageBg : c);
                p->drawPolygon(h);
                p->restore();
            }
        }

        if (isReflexive()) {
            const QRectF r = a->sceneBody();
            drawBadge(QPointF(r.right() - 18.0, r.top() - 22.0), formatCard(la));
            drawBadge(QPointF(r.right() + 28.0, r.top() + 20.0), formatCard(lb));
            if (!role.trimmed().isEmpty()) {
                drawBadge(mid + QPointF(16.0, -14.0), role.trimmed(), true);
            }
            return;
        }

        const qreal len = qMax<qreal>(1.0, lp.length());
        const qreal tNear = qMin<qreal>(0.32, 28.0 / len);
        const QPointF pA = lp.pointAtPercent(tNear);
        const QPointF pB = lp.pointAtPercent(1.0 - tNear);
        drawBadge(pA + n * 13.0, formatCard(la));
        drawBadge(pB + n * 13.0, formatCard(lb));
        if (!role.trimmed().isEmpty()) {
            drawBadge(mid - n * 13.0, role.trimmed(), true);
        }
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
