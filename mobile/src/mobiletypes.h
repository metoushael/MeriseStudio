#pragma once

#include <QColor>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QString>
#include <QStringList>

namespace merise_mobile {

// Exact enum integer parity with Desktop src/canvas/shapes.h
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

enum class SqlDialect {
    MySQL = 0,
    PostgreSQL = 1,
    SQLite = 2
};

enum class PdfExportMode {
    FitOnePage = 0,
    MultiPage = 1
};

enum class Severity {
    Error = 0,
    Warning = 1,
    Info = 2
};

enum class PageFormat {
    A4 = 0,
    A3 = 1,
    Letter = 2,
    Legal = 3
};

struct AttributeData {
    QString name;
    QString type = QStringLiteral("VARCHAR(100)");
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

    QString constraintLabel() const
    {
        QStringList tags;
        if (primaryKey) tags << QStringLiteral("PK");
        if (notNull && !primaryKey) tags << QStringLiteral("NN");
        if (unique && !primaryKey) tags << QStringLiteral("UQ");
        if (autoIncrement) tags << QStringLiteral("AI");
        if (!defaultValue.trimmed().isEmpty()) tags << QStringLiteral("DEF=") + defaultValue.trimmed();
        return tags.join(QStringLiteral(", "));
    }

    static AttributeData fromDisplayLine(QString raw)
    {
        AttributeData a;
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
            a.type = QStringLiteral("VARCHAR(100)");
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

    static AttributeData fromJson(const QJsonObject& o)
    {
        AttributeData a;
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

struct LayerData {
    QString id = QStringLiteral("default");
    QString name = QStringLiteral("Principal");
    bool visible = true;
    bool locked = false;
};

struct ShapeData {
    int uid = 0;
    Kind kind = Kind::Entity;
    qreal x = 0.0;
    qreal y = 0.0;
    qreal w = 170.0;
    qreal h = 90.0;
    bool customSized = false;
    QString text;
    QString description;
    QString constraintCode; // X, I, E, S, T, XT
    QList<AttributeData> attributes;
    QString layerId = QStringLiteral("default");
    QString groupId;
    bool locked = false;
    qreal z = 0.0;

    bool supportsStructuredAttrs() const
    {
        return kind == Kind::Entity || kind == Kind::Table || kind == Kind::Association;
    }

    QString title() const
    {
        const QString first = text.section('\n', 0, 0).trimmed();
        return first.isEmpty() ? QStringLiteral("Objet") : first;
    }

    void syncTextFromAttributes(const QString& newTitle)
    {
        QStringList lines;
        lines << newTitle.trimmed();
        for (const auto& a : attributes) {
            if (!a.name.trimmed().isEmpty()) lines << a.toDisplayLine();
        }
        text = lines.join('\n');
    }

    void syncAttributesFromText()
    {
        if (!supportsStructuredAttrs()) return;
        QList<AttributeData> parsed;
        const QStringList lines = text.split('\n');
        for (int i = 1; i < lines.size(); ++i) {
            if (!lines[i].trimmed().isEmpty()) {
                parsed.append(AttributeData::fromDisplayLine(lines[i]));
            }
        }
        attributes = parsed;
    }

    QRectF sceneBody() const
    {
        return QRectF(x - w / 2.0, y - h / 2.0, w, h);
    }

    void autoSize()
    {
        if (kind == Kind::CIF) {
            w = 54.0;
            h = 34.0;
            return;
        }
        if (kind == Kind::Inheritance) {
            w = 46.0;
            h = 42.0;
            return;
        }
        if (kind == Kind::Constraint) {
            w = 54.0;
            h = 54.0;
            return;
        }
        if (kind == Kind::Synchronization) {
            w = 130.0;
            h = 40.0;
            return;
        }
        const QStringList lines = text.split('\n');
        int maxLen = 10;
        for (const QString& ln : lines) {
            if (ln.trimmed().size() > maxLen) maxLen = ln.trimmed().size();
        }
        if (kind == Kind::Association) {
            w = qMax<qreal>(140.0, qMin<qreal>(300.0, maxLen * 7.8 + 40.0));
            h = qMax<qreal>(56.0, 34.0 + qMax(0, lines.size() - 1) * 19.0);
        } else if (kind == Kind::Entity || kind == Kind::Table) {
            w = qMax<qreal>(168.0, qMin<qreal>(340.0, maxLen * 7.8 + 34.0));
            h = qMax<qreal>(72.0, 36.0 + qMax(1, lines.size() - 1) * 19.0 + 12.0);
        } else if (kind == Kind::Actor) {
            w = qMax<qreal>(110.0, maxLen * 7.5 + 24.0);
            h = 80.0;
        } else if (kind == Kind::Decision) {
            w = qMax<qreal>(140.0, maxLen * 7.8 + 46.0);
            h = qMax<qreal>(70.0, 36.0 + lines.size() * 18.0);
        } else if (kind == Kind::Text) {
            w = qMax<qreal>(110.0, maxLen * 7.5 + 16.0);
            h = qMax<qreal>(36.0, lines.size() * 18.0 + 12.0);
        } else {
            w = qMax<qreal>(140.0, qMin<qreal>(320.0, maxLen * 7.8 + 28.0));
            h = qMax<qreal>(56.0, 26.0 + lines.size() * 18.0);
        }
    }
};

struct LinkData {
    int aUid = 0;
    int bUid = 0;
    QString la = QStringLiteral("1,n");
    QString lb = QStringLiteral("0,n");
    QString role;
    LinkStyle style = LinkStyle::Standard;
    bool relative = false;
    bool arrow = false;
    QString layerId = QStringLiteral("default");
    bool locked = false;
    qreal z = -1.0;
};

struct IssueData {
    Severity severity = Severity::Error;
    QString code;
    QString message;
    QString suggestion;
    int shapeUid = 0;
};

struct DictionaryEntry {
    QString entityOrAssoc;
    QString code;
    QString type;
    QString constraints;
    QString description;
    bool isKey = false;
};

struct MeriseReport {
    QList<IssueData> issues;
    int errorCount = 0;
    int warningCount = 0;
    int infoCount = 0;
};

struct MldSqlResult {
    QString mld;
    QString sql;
    QList<DictionaryEntry> dictionary;
};

struct SqlImportResult {
    bool ok = false;
    QStringList errors;
    QStringList warnings;
    int tablesImported = 0;
    int linksImported = 0;
};

struct DocumentData {
    QList<LayerData> layers;
    QString activeLayerId = QStringLiteral("default");
    QList<ShapeData> shapes;
    QList<LinkData> links;
    int nextUid = 1;

    void ensureDefaultLayer()
    {
        if (layers.isEmpty()) {
            layers.append(LayerData{QStringLiteral("default"), QStringLiteral("Principal"), true, false});
        }
        bool found = false;
        for (const auto& ly : layers) {
            if (ly.id == activeLayerId) { found = true; break; }
        }
        if (!found) activeLayerId = layers.first().id;
    }

    int indexOfShape(int uid) const
    {
        for (int i = 0; i < shapes.size(); ++i) {
            if (shapes[i].uid == uid) return i;
        }
        return -1;
    }

    ShapeData* findShape(int uid)
    {
        const int idx = indexOfShape(uid);
        return idx >= 0 ? &shapes[idx] : nullptr;
    }

    const ShapeData* findShape(int uid) const
    {
        const int idx = indexOfShape(uid);
        return idx >= 0 ? &shapes[idx] : nullptr;
    }

    QList<LinkData*> linksForShape(int uid)
    {
        QList<LinkData*> out;
        for (auto& l : links) {
            if (l.aUid == uid || l.bUid == uid) out << &l;
        }
        return out;
    }

    QList<const LinkData*> linksForShape(int uid) const
    {
        QList<const LinkData*> out;
        for (const auto& l : links) {
            if (l.aUid == uid || l.bUid == uid) out << &l;
        }
        return out;
    }
};

inline QString kindLabel(Kind k)
{
    switch (k) {
    case Kind::Entity:          return QStringLiteral("Entité");
    case Kind::Association:     return QStringLiteral("Association");
    case Kind::Table:           return QStringLiteral("Table MPD");
    case Kind::Event:           return QStringLiteral("Événement");
    case Kind::Operation:       return QStringLiteral("Opération");
    case Kind::Actor:           return QStringLiteral("Acteur");
    case Kind::Decision:        return QStringLiteral("Décision");
    case Kind::Rect:            return QStringLiteral("Cadre");
    case Kind::Ellipse:         return QStringLiteral("Ellipse");
    case Kind::Text:            return QStringLiteral("Note");
    case Kind::CIF:             return QStringLiteral("CIF");
    case Kind::Inheritance:     return QStringLiteral("Héritage");
    case Kind::Synchronization: return QStringLiteral("Synchronisation");
    case Kind::Constraint:      return QStringLiteral("Contrainte");
    }
    return QStringLiteral("Objet");
}

inline QString defaultTextForKind(Kind k)
{
    switch (k) {
    case Kind::Entity:          return QStringLiteral("ENTITE\n#id_entite : INT\nnom : VARCHAR(100)");
    case Kind::Association:     return QStringLiteral("ASSOCIER");
    case Kind::Table:           return QStringLiteral("table_nom\n#id : INT\nlibelle : VARCHAR(100)");
    case Kind::Event:           return QStringLiteral("Événement");
    case Kind::Operation:       return QStringLiteral("Opération");
    case Kind::Actor:           return QStringLiteral("Acteur");
    case Kind::Decision:        return QStringLiteral("Condition ?");
    case Kind::Rect:            return QStringLiteral("Zone / Cadre");
    case Kind::Ellipse:         return QStringLiteral("Concept");
    case Kind::Text:            return QStringLiteral("Note explicative");
    case Kind::CIF:             return QStringLiteral("CIF");
    case Kind::Inheritance:     return QStringLiteral("XT");
    case Kind::Synchronization: return QStringLiteral("ET");
    case Kind::Constraint:      return QStringLiteral("X");
    }
    return QStringLiteral("Objet");
}

inline QString sqlDialectName(SqlDialect d)
{
    switch (d) {
    case SqlDialect::MySQL:      return QStringLiteral("MySQL");
    case SqlDialect::PostgreSQL: return QStringLiteral("PostgreSQL");
    case SqlDialect::SQLite:     return QStringLiteral("SQLite");
    }
    return QStringLiteral("MySQL");
}

inline QSizeF pageSizePixels(PageFormat fmt, bool landscape, double dpi = 96.0)
{
    double wMm = 210.0;
    double hMm = 297.0;
    switch (fmt) {
    case PageFormat::A4:     wMm = 210.0; hMm = 297.0; break;
    case PageFormat::A3:     wMm = 297.0; hMm = 420.0; break;
    case PageFormat::Letter: wMm = 215.9; hMm = 279.4; break;
    case PageFormat::Legal:  wMm = 215.9; hMm = 355.6; break;
    }
    if (landscape && wMm < hMm) std::swap(wMm, hMm);
    if (!landscape && wMm > hMm) std::swap(wMm, hMm);
    const double w = qMax<double>(400.0, qRound((wMm / 25.4 * dpi) / 20.0) * 20.0);
    const double h = qMax<double>(300.0, qRound((hMm / 25.4 * dpi) / 20.0) * 20.0);
    return QSizeF(w, h);
}

} // namespace merise_mobile
