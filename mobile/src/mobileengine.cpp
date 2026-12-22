#include "mobileengine.h"

#include "../../src/core/geometry.h"
#include "../../src/core/layout.h"
#include "../../src/core/sql_parser.h"

#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <cmath>
#include <algorithm>

namespace merise_mobile {

QString safeIdent(QString s)
{
    s = s.trimmed();
    s.replace(QRegularExpression(QStringLiteral("[àáâãäå]")), QStringLiteral("a"));
    s.replace(QRegularExpression(QStringLiteral("[èéêë]")), QStringLiteral("e"));
    s.replace(QRegularExpression(QStringLiteral("[ìíîï]")), QStringLiteral("i"));
    s.replace(QRegularExpression(QStringLiteral("[òóôõö]")), QStringLiteral("o"));
    s.replace(QRegularExpression(QStringLiteral("[ùúûü]")), QStringLiteral("u"));
    s.replace(QRegularExpression(QStringLiteral("[ç]")), QStringLiteral("c"));
    s.replace(QRegularExpression(QStringLiteral("[ÀÁÂÃÄÅ]")), QStringLiteral("A"));
    s.replace(QRegularExpression(QStringLiteral("[ÈÉÊË]")), QStringLiteral("E"));
    s.replace(QRegularExpression(QStringLiteral("[ÌÍÎÏ]")), QStringLiteral("I"));
    s.replace(QRegularExpression(QStringLiteral("[ÒÓÔÕÖ]")), QStringLiteral("O"));
    s.replace(QRegularExpression(QStringLiteral("[ÙÚÛÜ]")), QStringLiteral("U"));
    s.replace(QRegularExpression(QStringLiteral("[Ç]")), QStringLiteral("C"));
    s.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9_]+")), QStringLiteral("_"));
    s.remove(QRegularExpression(QStringLiteral("^_+|_+$")));
    return s.isEmpty() ? QStringLiteral("objet") : s;
}

bool isSqlReservedWord(const QString& ident)
{
    static const QSet<QString> kReserved = {
        QStringLiteral("ADD"), QStringLiteral("ALL"), QStringLiteral("ALTER"),
        QStringLiteral("AND"), QStringLiteral("AS"), QStringLiteral("ASC"),
        QStringLiteral("BETWEEN"), QStringLiteral("BY"), QStringLiteral("CASE"),
        QStringLiteral("CHECK"), QStringLiteral("COLUMN"), QStringLiteral("CONSTRAINT"),
        QStringLiteral("CREATE"), QStringLiteral("CROSS"), QStringLiteral("DATABASE"),
        QStringLiteral("DATE"), QStringLiteral("DEFAULT"), QStringLiteral("DELETE"),
        QStringLiteral("DESC"), QStringLiteral("DISTINCT"), QStringLiteral("DROP"),
        QStringLiteral("EXISTS"), QStringLiteral("FOREIGN"), QStringLiteral("FROM"),
        QStringLiteral("FULL"), QStringLiteral("GROUP"), QStringLiteral("HAVING"),
        QStringLiteral("IN"), QStringLiteral("INDEX"), QStringLiteral("INNER"),
        QStringLiteral("INSERT"), QStringLiteral("IS"), QStringLiteral("JOIN"),
        QStringLiteral("KEY"), QStringLiteral("LEFT"), QStringLiteral("LIKE"),
        QStringLiteral("LIMIT"), QStringLiteral("NOT"), QStringLiteral("NULL"),
        QStringLiteral("ON"), QStringLiteral("OR"), QStringLiteral("ORDER"),
        QStringLiteral("OUTER"), QStringLiteral("PRIMARY"), QStringLiteral("REFERENCES"),
        QStringLiteral("RIGHT"), QStringLiteral("ROW"), QStringLiteral("SCHEMA"),
        QStringLiteral("SELECT"), QStringLiteral("SET"), QStringLiteral("TABLE"),
        QStringLiteral("THEN"), QStringLiteral("TIME"), QStringLiteral("TIMESTAMP"),
        QStringLiteral("TO"), QStringLiteral("UNION"), QStringLiteral("UNIQUE"),
        QStringLiteral("UPDATE"), QStringLiteral("USER"), QStringLiteral("VALUES"),
        QStringLiteral("VIEW"), QStringLiteral("WHERE")
    };
    return kReserved.contains(ident.trimmed().toUpper());
}

bool isValidCard(const QString& c)
{
    static const QRegularExpression re(QStringLiteral("^(0|1)\\s*,\\s*(1|n|N|[1-9][0-9]*)$"));
    return re.match(c.trimmed()).hasMatch();
}

QString maxCard(const QString& c)
{
    const QString t = c.trimmed();
    const int k = t.indexOf(',');
    return k < 0 ? QString() : t.mid(k + 1).trimmed().toUpper();
}

QString minCard(const QString& c)
{
    const QString t = c.trimmed();
    const int k = t.indexOf(',');
    return k < 0 ? QString() : t.left(k).trimmed();
}

static QList<AttributeData> effectiveAttributes(const ShapeData& s)
{
    if (s.supportsStructuredAttrs() && !s.attributes.isEmpty()) return s.attributes;
    QList<AttributeData> out;
    const QStringList lines = s.text.split('\n');
    for (int i = 1; i < lines.size(); ++i) {
        if (!lines[i].trimmed().isEmpty()) {
            out.append(AttributeData::fromDisplayLine(lines[i]));
        }
    }
    return out;
}

static QString pkOf(const ShapeData& e)
{
    for (const auto& a : effectiveAttributes(e)) {
        if (a.primaryKey) return safeIdent(a.name);
    }
    return QStringLiteral("id_") + safeIdent(e.title()).toLower();
}

static QString pkTypeOf(const ShapeData& e)
{
    for (const auto& a : effectiveAttributes(e)) {
        if (a.primaryKey && !a.type.trimmed().isEmpty()) return a.type.trimmed().toUpper();
    }
    return QStringLiteral("INT");
}

static QString sqlColumnType(const AttributeData& a, SqlDialect dialect, bool isPkColumn)
{
    QString t = a.type.trimmed().isEmpty() ? QStringLiteral("VARCHAR(100)") : a.type.trimmed().toUpper();
    if (a.autoIncrement && isPkColumn) {
        if (dialect == SqlDialect::PostgreSQL) return QStringLiteral("SERIAL");
        if (dialect == SqlDialect::SQLite)     return QStringLiteral("INTEGER");
        return QStringLiteral("INT");
    }
    if (dialect == SqlDialect::SQLite) {
        if (t == QStringLiteral("INT") || t == QStringLiteral("BIGINT") || t == QStringLiteral("SMALLINT")) {
            return QStringLiteral("INTEGER");
        }
        if (t.startsWith(QStringLiteral("VARCHAR")) || t.startsWith(QStringLiteral("CHAR"))) {
            return QStringLiteral("TEXT");
        }
        if (t == QStringLiteral("BOOL") || t == QStringLiteral("BOOLEAN")) {
            return QStringLiteral("INTEGER");
        }
    } else if (dialect == SqlDialect::PostgreSQL) {
        if (t == QStringLiteral("DATETIME")) return QStringLiteral("TIMESTAMP");
        if (t == QStringLiteral("BOOL"))     return QStringLiteral("BOOLEAN");
    }
    return t;
}

static QString quoteSqlDefault(const QString& defVal, const QString& colType)
{
    const QString d = defVal.trimmed();
    if (d.isEmpty()) return {};
    const QString up = d.toUpper();
    if (up == QStringLiteral("CURRENT_TIMESTAMP") || up == QStringLiteral("CURRENT_DATE")
        || up == QStringLiteral("NULL") || up == QStringLiteral("TRUE")
        || up == QStringLiteral("FALSE") || up == QStringLiteral("NOW()")) {
        return d;
    }
    bool okNum = false;
    d.toDouble(&okNum);
    if (okNum || d.startsWith('\'')) return d;
    if (colType.contains(QStringLiteral("INT")) || colType.contains(QStringLiteral("DEC"))
        || colType.contains(QStringLiteral("NUM")) || colType.contains(QStringLiteral("FLOAT"))) {
        return d;
    }
    QString esc = d;
    esc.replace('\'', QStringLiteral("''"));
    return QStringLiteral("'") + esc + QStringLiteral("'");
}

static QString cardForEntity(const LinkData& l, int entityUid)
{
    return l.aUid == entityUid ? l.la : l.lb;
}

static int otherUid(const LinkData& l, int uid)
{
    return l.aUid == uid ? l.bUid : l.aUid;
}

static QList<const ShapeData*> shapesOf(const DocumentData& doc, Kind k)
{
    QList<const ShapeData*> out;
    for (const auto& s : doc.shapes) {
        if (s.kind == k) out << &s;
    }
    return out;
}

// ---------------------------------------------------------------- JSON v3 (Desktop parity)
QJsonObject documentToJson(const DocumentData& doc)
{
    QJsonArray layerArr;
    for (const auto& ly : doc.layers) {
        QJsonObject lo;
        lo[QStringLiteral("id")] = ly.id;
        lo[QStringLiteral("name")] = ly.name;
        lo[QStringLiteral("visible")] = ly.visible;
        lo[QStringLiteral("locked")] = ly.locked;
        layerArr.append(lo);
    }

    QHash<int, int> uidToIdx;
    QJsonArray sh;
    for (int i = 0; i < doc.shapes.size(); ++i) {
        const ShapeData& s = doc.shapes[i];
        uidToIdx.insert(s.uid, i);
        QJsonObject o;
        o[QStringLiteral("id")] = s.uid;
        o[QStringLiteral("k")] = int(s.kind);
        o[QStringLiteral("x")] = s.x;
        o[QStringLiteral("y")] = s.y;
        o[QStringLiteral("w")] = s.w;
        o[QStringLiteral("h")] = s.h;
        o[QStringLiteral("cs")] = s.customSized;
        o[QStringLiteral("t")] = s.text;
        o[QStringLiteral("desc")] = s.description;
        if (!s.constraintCode.isEmpty()) o[QStringLiteral("cc")] = s.constraintCode;
        if (s.supportsStructuredAttrs() && !s.attributes.isEmpty()) {
            QJsonArray attrArr;
            for (const auto& a : s.attributes) attrArr.append(a.toJson());
            o[QStringLiteral("attrs")] = attrArr;
        }
        o[QStringLiteral("layer")] = s.layerId;
        o[QStringLiteral("group")] = s.groupId;
        o[QStringLiteral("lock")] = s.locked;
        o[QStringLiteral("z")] = s.z;
        sh.append(o);
    }

    QJsonArray ln;
    for (const auto& l : doc.links) {
        const int ia = uidToIdx.value(l.aUid, -1);
        const int ib = uidToIdx.value(l.bUid, -1);
        if (ia < 0 || ib < 0) continue;
        QJsonObject o;
        o[QStringLiteral("a")] = ia;
        o[QStringLiteral("b")] = ib;
        o[QStringLiteral("la")] = l.la;
        o[QStringLiteral("lb")] = l.lb;
        if (!l.role.isEmpty()) o[QStringLiteral("role")] = l.role;
        o[QStringLiteral("style")] = int(l.style);
        if (l.relative) o[QStringLiteral("rel")] = true;
        o[QStringLiteral("arrow")] = l.arrow;
        o[QStringLiteral("layer")] = l.layerId;
        o[QStringLiteral("lock")] = l.locked;
        o[QStringLiteral("z")] = l.z;
        ln.append(o);
    }

    QJsonObject root;
    root[QStringLiteral("app")] = QStringLiteral("MeriseStudio");
    root[QStringLiteral("version")] = 3;
    root[QStringLiteral("activeLayer")] = doc.activeLayerId;
    root[QStringLiteral("layers")] = layerArr;
    root[QStringLiteral("shapes")] = sh;
    root[QStringLiteral("links")] = ln;
    return root;
}

void documentFromJson(DocumentData& doc, const QJsonObject& obj)
{
    doc = DocumentData();
    const QJsonArray layerArr = obj.value(QStringLiteral("layers")).toArray();
    for (const auto& v : layerArr) {
        const QJsonObject lo = v.toObject();
        const QString id = lo.value(QStringLiteral("id")).toString();
        if (id.isEmpty()) continue;
        doc.layers.append(LayerData{
            id,
            lo.value(QStringLiteral("name")).toString(id),
            lo.value(QStringLiteral("visible")).toBool(true),
            lo.value(QStringLiteral("locked")).toBool(false)
        });
    }
    doc.ensureDefaultLayer();
    const QString act = obj.value(QStringLiteral("activeLayer")).toString();
    if (!act.isEmpty()) doc.activeLayerId = act;
    doc.ensureDefaultLayer();

    int maxUid = 0;
    QList<int> idxToUid;
    const QJsonArray sh = obj.value(QStringLiteral("shapes")).toArray();
    for (const auto& v : sh) {
        const QJsonObject j = v.toObject();
        ShapeData s;
        int uid = j.value(QStringLiteral("id")).toInt(0);
        if (uid <= 0) uid = maxUid + 1;
        maxUid = qMax(maxUid, uid);
        s.uid = uid;
        s.kind = Kind(qBound(0, j.value(QStringLiteral("k")).toInt(0), int(Kind::Constraint)));
        s.x = j.value(QStringLiteral("x")).toDouble(0.0);
        s.y = j.value(QStringLiteral("y")).toDouble(0.0);
        s.text = j.value(QStringLiteral("t")).toString();
        s.description = j.value(QStringLiteral("desc")).toString();
        s.constraintCode = j.value(QStringLiteral("cc")).toString();
        s.layerId = j.value(QStringLiteral("layer")).toString(doc.activeLayerId);
        s.groupId = j.value(QStringLiteral("group")).toString();
        s.locked = j.value(QStringLiteral("lock")).toBool(false);
        s.z = j.value(QStringLiteral("z")).toDouble(0.0);

        if (j.contains(QStringLiteral("attrs")) && s.supportsStructuredAttrs()) {
            const QJsonArray arr = j.value(QStringLiteral("attrs")).toArray();
            for (const auto& av : arr) s.attributes.append(AttributeData::fromJson(av.toObject()));
            if (!s.attributes.isEmpty()) s.syncTextFromAttributes(s.title());
        } else {
            s.syncAttributesFromText();
        }
        s.autoSize();
        if (j.value(QStringLiteral("cs")).toBool(false)) {
            s.w = qMax<qreal>(40.0, j.value(QStringLiteral("w")).toDouble(s.w));
            s.h = qMax<qreal>(30.0, j.value(QStringLiteral("h")).toDouble(s.h));
            s.customSized = true;
        }
        idxToUid.append(s.uid);
        doc.shapes.append(s);
    }
    doc.nextUid = maxUid + 1;

    const QJsonArray ln = obj.value(QStringLiteral("links")).toArray();
    for (const auto& v : ln) {
        const QJsonObject j = v.toObject();
        const int ia = j.value(QStringLiteral("a")).toInt(-1);
        const int ib = j.value(QStringLiteral("b")).toInt(-1);
        if (ia < 0 || ia >= idxToUid.size() || ib < 0 || ib >= idxToUid.size()) continue;
        LinkData l;
        l.aUid = idxToUid[ia];
        l.bUid = idxToUid[ib];
        l.la = j.value(QStringLiteral("la")).toString();
        l.lb = j.value(QStringLiteral("lb")).toString();
        l.role = j.value(QStringLiteral("role")).toString();
        l.style = LinkStyle(qBound(0, j.value(QStringLiteral("style")).toInt(0), int(LinkStyle::Cif)));
        l.relative = j.value(QStringLiteral("rel")).toBool(false);
        l.arrow = j.value(QStringLiteral("arrow")).toBool(l.style == LinkStyle::Arrow || l.style == LinkStyle::Inheritance);
        l.layerId = j.value(QStringLiteral("layer")).toString(doc.activeLayerId);
        l.locked = j.value(QStringLiteral("lock")).toBool(false);
        l.z = j.value(QStringLiteral("z")).toDouble(-1.0);
        doc.links.append(l);
    }
}

// ---------------------------------------------------------------- Bounds & Page Grid
QRectF pageRect(PageFormat fmt, bool landscape)
{
    const QSizeF sz = pageSizePixels(fmt, landscape, 96.0);
    return QRectF(-sz.width() / 2.0, -sz.height() / 2.0, sz.width(), sz.height());
}

QRectF contentBounds(const DocumentData& doc, PageFormat fmt, bool landscape, qreal margin)
{
    QRectF b;
    for (const auto& s : doc.shapes) {
        const QRectF sb = s.sceneBody();
        b = b.isNull() ? sb : b.united(sb);
    }
    if (b.isNull()) return pageRect(fmt, landscape);
    return b.adjusted(-margin, -margin, margin, margin);
}

QPair<int, int> pageGridDimensions(const DocumentData& doc, PageFormat fmt, bool landscape, QRectF* outGridRect)
{
    const QRectF base = pageRect(fmt, landscape);
    const qreal pw = base.width();
    const qreal ph = base.height();
    if (doc.shapes.isEmpty()) {
        if (outGridRect) *outGridRect = base;
        return {1, 1};
    }
    const QRectF cb = contentBounds(doc, fmt, landscape, 24.0);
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

// ---------------------------------------------------------------- Validation / Audit
MeriseReport checkDocument(const DocumentData& doc)
{
    MeriseReport rep;
    auto push = [&](Severity sev, const QString& code, const QString& msg, const QString& sug, int uid) {
        rep.issues.append(IssueData{sev, code, msg, sug, uid});
        if (sev == Severity::Error) ++rep.errorCount;
        else if (sev == Severity::Warning) ++rep.warningCount;
        else ++rep.infoCount;
    };

    const auto entities = shapesOf(doc, Kind::Entity);
    const auto assocs = shapesOf(doc, Kind::Association);
    const auto tables = shapesOf(doc, Kind::Table);
    const auto inherits = shapesOf(doc, Kind::Inheritance);

    // Subclasses linked as children of an Inheritance node inherit their parent's PK
    QSet<int> inheritedChildUids;
    for (const ShapeData* ih : inherits) {
        for (const LinkData* l : doc.linksForShape(ih->uid)) {
            if (l->aUid == ih->uid && l->style == LinkStyle::Inheritance) {
                inheritedChildUids.insert(l->bUid);
            }
        }
    }

    if (entities.isEmpty() && assocs.isEmpty() && tables.isEmpty()) {
        push(Severity::Info, QStringLiteral("EMPTY"),
             QStringLiteral("Le schéma est vide."),
             QStringLiteral("Ajoutez une entité ou chargez un exemple depuis l'onglet Apprendre."), 0);
        return rep;
    }

    QSet<QString> seenNames;
    for (const ShapeData* e : entities) {
        const QString name = e->title();
        const QString key = safeIdent(name).toUpper();
        if (seenNames.contains(key)) {
            push(Severity::Error, QStringLiteral("DUP_ENTITY"),
                 QStringLiteral("Entité en double : %1").arg(name),
                 QStringLiteral("Renommez chaque entité pour lui donner un nom unique."), e->uid);
        }
        seenNames.insert(key);

        if (isSqlReservedWord(key)) {
            push(Severity::Warning, QStringLiteral("SQL_RESERVED"),
                 QStringLiteral("Nom réservé SQL utilisé pour l'entité : %1").arg(name),
                 QStringLiteral("Renommez-la (ex: %1_obj) pour éviter les erreurs SQL.").arg(key.toLower()), e->uid);
        }

        const auto attrs = effectiveAttributes(*e);
        int pkCount = 0;
        for (const auto& a : attrs) {
            if (a.primaryKey) ++pkCount;
            if (isSqlReservedWord(safeIdent(a.name))) {
                push(Severity::Warning, QStringLiteral("ATTR_RESERVED"),
                     QStringLiteral("Attribut réservé SQL « %1 » dans %2.").arg(a.name, name),
                     QStringLiteral("Choisissez un nom plus explicite (ex: %1_val).").arg(safeIdent(a.name)), e->uid);
            }
        }
        if (pkCount == 0 && !inheritedChildUids.contains(e->uid)) {
            push(Severity::Error, QStringLiteral("NO_PK"),
                 QStringLiteral("L'entité « %1 » n'a aucun identifiant (#PK).").arg(name),
                 QStringLiteral("Ouvrez l'Inspecteur et marquez un attribut comme clé primaire."), e->uid);
        }
        if (doc.linksForShape(e->uid).isEmpty()) {
            push(Severity::Warning, QStringLiteral("ORPHAN_ENTITY"),
                 QStringLiteral("L'entité « %1 » n'est reliée à aucune association.").arg(name),
                 QStringLiteral("Utilisez le bouton Relier pour la connecter."), e->uid);
        }
    }

    for (const ShapeData* a : assocs) {
        const auto lnks = doc.linksForShape(a->uid);
        QList<const LinkData*> entityLinks;
        for (const LinkData* l : lnks) {
            const ShapeData* other = doc.findShape(otherUid(*l, a->uid));
            if (other && other->kind == Kind::Entity) entityLinks << l;
        }
        if (entityLinks.size() < 2) {
            push(Severity::Error, QStringLiteral("ASSOC_DEG"),
                 QStringLiteral("L'association « %1 » doit relier au moins 2 branches d'entité.").arg(a->title()),
                 QStringLiteral("Reliez-la à au moins deux entités (ou deux fois à la même pour une réflexive)."), a->uid);
        }
        for (const LinkData* l : entityLinks) {
            const ShapeData* ent = doc.findShape(otherUid(*l, a->uid));
            const QString c = cardForEntity(*l, ent ? ent->uid : 0);
            if (!isValidCard(c)) {
                push(Severity::Error, QStringLiteral("BAD_CARD"),
                     QStringLiteral("Cardinalité invalide « %1 » sur %2 - %3.")
                         .arg(c, ent ? ent->title() : QStringLiteral("?"), a->title()),
                     QStringLiteral("Utilisez 0,1, 1,1, 0,n ou 1,n."), a->uid);
            }
        }
    }

    for (const ShapeData* ih : inherits) {
        int parentCount = 0;
        int childCount = 0;
        for (const LinkData* l : doc.linksForShape(ih->uid)) {
            if (l->bUid == ih->uid && l->style == LinkStyle::Inheritance) ++parentCount;
            else if (l->aUid == ih->uid && l->style == LinkStyle::Inheritance) ++childCount;
            else ++childCount;
        }
        if (parentCount == 0 && childCount < 2) {
            push(Severity::Warning, QStringLiteral("INHERIT_INCOMPLETE"),
                 QStringLiteral("Le symbole d'héritage (%1) semble incomplet.").arg(ih->title()),
                 QStringLiteral("Reliez une entité mère et au moins une entité fille."), ih->uid);
        }
    }

    if (rep.errorCount == 0 && rep.warningCount == 0) {
        push(Severity::Info, QStringLiteral("OK"),
             QStringLiteral("Modèle conforme : aucune erreur ni avertissement."),
             QStringLiteral("Vous pouvez générer le MLD et le script SQL."), 0);
    }
    return rep;
}

// ---------------------------------------------------------------- MLD + SQL + Dictionary
MldSqlResult generateMldAndSql(const DocumentData& doc, SqlDialect dialect)
{
    MldSqlResult res;
    const auto entities = shapesOf(doc, Kind::Entity);
    const auto assocs = shapesOf(doc, Kind::Association);
    const auto inherits = shapesOf(doc, Kind::Inheritance);

    struct ColSpec {
        QString name;
        QString type;
        bool pk = false;
        bool nn = false;
        bool uq = false;
        bool ai = false;
        QString defVal;
        QString fkTable;
        QString fkCol;
    };
    struct TableSpec {
        QString name;
        QList<ColSpec> cols;
        QString comment;
    };

    QHash<int, QString> entTable;
    QHash<int, QString> entPk;
    QHash<int, QString> entPkType;
    QList<TableSpec> tables;
    QHash<int, int> entTableIdx;

    // 1. Dictionary + base tables for Entities
    for (const ShapeData* e : entities) {
        const QString tname = safeIdent(e->title()).toLower();
        const QString pk = pkOf(*e);
        const QString pkType = pkTypeOf(*e);
        entTable.insert(e->uid, tname);
        entPk.insert(e->uid, pk);
        entPkType.insert(e->uid, pkType);

        TableSpec ts;
        ts.name = tname;
        const auto attrs = effectiveAttributes(*e);
        bool hasPk = false;
        for (const auto& a : attrs) {
            const QString cname = safeIdent(a.name).toLower();
            ColSpec cs;
            cs.name = cname;
            cs.type = sqlColumnType(a, dialect, a.primaryKey);
            cs.pk = a.primaryKey;
            cs.nn = a.notNull || a.primaryKey;
            cs.uq = a.unique;
            cs.ai = a.autoIncrement;
            cs.defVal = a.defaultValue;
            ts.cols.append(cs);
            if (a.primaryKey) hasPk = true;

            res.dictionary.append(DictionaryEntry{
                e->title(),
                cname,
                a.type.trimmed().isEmpty() ? QStringLiteral("VARCHAR(100)") : a.type.trimmed().toUpper(),
                a.constraintLabel(),
                a.description,
                a.primaryKey
            });
        }
        if (!hasPk) {
            ts.cols.prepend(ColSpec{pk, sqlColumnType(AttributeData{pk, pkType, true, true}, dialect, true),
                                    true, true, false, false, QString(), QString(), QString()});
        }
        entTableIdx.insert(e->uid, tables.size());
        tables.append(ts);
    }

    // 2. Inheritance (table-par-sous-classe: child gets FK/PK referencing parent)
    for (const ShapeData* ih : inherits) {
        int parentUid = 0;
        QList<int> childUids;
        for (const LinkData* l : doc.linksForShape(ih->uid)) {
            const int o = otherUid(*l, ih->uid);
            const ShapeData* sh = doc.findShape(o);
            if (!sh || sh->kind != Kind::Entity) continue;
            if (l->bUid == ih->uid && l->style == LinkStyle::Inheritance) parentUid = o;
            else childUids.append(o);
        }
        if (parentUid == 0 && !childUids.isEmpty()) {
            parentUid = childUids.takeFirst();
        }
        if (parentUid > 0 && entTableIdx.contains(parentUid)) {
            const QString pTab = entTable.value(parentUid);
            const QString pPk = entPk.value(parentUid);
            const QString pPkT = entPkType.value(parentUid);
            for (int cUid : childUids) {
                if (!entTableIdx.contains(cUid)) continue;
                TableSpec& child = tables[entTableIdx.value(cUid)];
                bool found = false;
                for (auto& col : child.cols) {
                    if (col.name == pPk) {
                        col.fkTable = pTab;
                        col.fkCol = pPk;
                        found = true;
                    }
                }
                if (!found) {
                    child.cols.prepend(ColSpec{pPk, pPkT, true, true, false, false, QString(), pTab, pPk});
                }
            }
        }
    }

    // 3. Associations (binary 1-N FK, relative ID, reflexive, or N-M / n-ary join table)
    for (const ShapeData* a : assocs) {
        struct Branch {
            int entUid = 0;
            QString card;
            QString role;
            bool relative = false;
        };
        QList<Branch> branches;
        for (const LinkData* l : doc.linksForShape(a->uid)) {
            const int o = otherUid(*l, a->uid);
            const ShapeData* sh = doc.findShape(o);
            if (!sh || sh->kind != Kind::Entity) continue;
            branches.append(Branch{o, cardForEntity(*l, o), l->role.trimmed(), l->relative});
        }
        if (branches.size() < 2) continue;

        const auto assocAttrs = effectiveAttributes(*a);
        for (const auto& aa : assocAttrs) {
            res.dictionary.append(DictionaryEntry{
                a->title(), safeIdent(aa.name).toLower(),
                aa.type.trimmed().isEmpty() ? QStringLiteral("VARCHAR(100)") : aa.type.trimmed().toUpper(),
                aa.constraintLabel(), aa.description, aa.primaryKey
            });
        }

        const bool isBinary = (branches.size() == 2);
        const bool isReflexive = isBinary && (branches[0].entUid == branches[1].entUid);
        const bool b0One = maxCard(branches[0].card) == QStringLiteral("1");
        const bool b1One = maxCard(branches[1].card) == QStringLiteral("1");

        if (isBinary && !isReflexive && (b0One || b1One)) {
            // FK migration from "N" (or parent) side to "1" (child) side
            int childIdx = b0One ? 0 : 1;
            int parentIdx = b0One ? 1 : 0;
            if (branches[1].relative && b1One) { childIdx = 1; parentIdx = 0; }
            else if (branches[0].relative && b0One) { childIdx = 0; parentIdx = 1; }

            const Branch& ch = branches[childIdx];
            const Branch& pr = branches[parentIdx];
            if (!entTableIdx.contains(ch.entUid) || !entTableIdx.contains(pr.entUid)) continue;

            TableSpec& childTab = tables[entTableIdx.value(ch.entUid)];
            const QString fkBase = ch.role.isEmpty()
                ? entPk.value(pr.entUid)
                : entPk.value(pr.entUid) + QStringLiteral("_") + safeIdent(ch.role).toLower();
            const bool nn = (minCard(ch.card) == QStringLiteral("1"));
            const bool isRelPk = ch.relative;
            childTab.cols.append(ColSpec{
                fkBase, entPkType.value(pr.entUid), isRelPk, nn || isRelPk, false, false, QString(),
                entTable.value(pr.entUid), entPk.value(pr.entUid)
            });
            for (const auto& aa : assocAttrs) {
                childTab.cols.append(ColSpec{
                    safeIdent(aa.name).toLower(),
                    sqlColumnType(aa, dialect, false),
                    false, aa.notNull, aa.unique, false, aa.defaultValue, QString(), QString()
                });
            }
        } else {
            // Join table (N-M, reflexive, or ternary/n-ary)
            TableSpec jt;
            jt.name = safeIdent(a->title()).toLower();
            QHash<QString, int> usedCol;
            for (int i = 0; i < branches.size(); ++i) {
                const Branch& b = branches[i];
                QString colName = entPk.value(b.entUid);
                if (!b.role.isEmpty()) colName += QStringLiteral("_") + safeIdent(b.role).toLower();
                else if (usedCol.contains(colName)) colName += QStringLiteral("_") + QString::number(i + 1);
                usedCol[colName] = 1;
                jt.cols.append(ColSpec{
                    colName, entPkType.value(b.entUid), true, true, false, false, QString(),
                    entTable.value(b.entUid), entPk.value(b.entUid)
                });
            }
            for (const auto& aa : assocAttrs) {
                jt.cols.append(ColSpec{
                    safeIdent(aa.name).toLower(),
                    sqlColumnType(aa, dialect, false),
                    aa.primaryKey, aa.notNull || aa.primaryKey, aa.unique, false, aa.defaultValue,
                    QString(), QString()
                });
            }
            tables.append(jt);
        }
    }

    // Also include standalone MPD tables if user works directly in MPD mode
    if (entities.isEmpty()) {
        for (const ShapeData* tb : shapesOf(doc, Kind::Table)) {
            TableSpec ts;
            ts.name = safeIdent(tb->title()).toLower();
            for (const auto& a : effectiveAttributes(*tb)) {
                ts.cols.append(ColSpec{
                    safeIdent(a.name).toLower(),
                    sqlColumnType(a, dialect, a.primaryKey),
                    a.primaryKey, a.notNull || a.primaryKey, a.unique, a.autoIncrement, a.defaultValue,
                    QString(), QString()
                });
            }
            tables.append(ts);
        }
    }

    // Build MLD + SQL output
    QStringList mldLines;
    QStringList sqlBlocks;
    sqlBlocks << QStringLiteral("-- Script SQL généré par Merise Studio Mobile (%1)").arg(sqlDialectName(dialect));
    if (dialect == SqlDialect::SQLite) {
        sqlBlocks << QStringLiteral("PRAGMA foreign_keys = ON;\n");
    }

    for (const auto& t : tables) {
        QStringList mldCols;
        QStringList sqlCols;
        QStringList pks;
        QStringList fks;

        for (const auto& c : t.cols) {
            QString mc = c.name;
            if (c.pk && !c.fkTable.isEmpty()) mc = QStringLiteral("#") + mc + QStringLiteral("*");
            else if (c.pk) mc = QStringLiteral("#") + mc;
            else if (!c.fkTable.isEmpty()) mc += QStringLiteral("*");
            mldCols << mc;

            QString sc = QStringLiteral("    ") + c.name + QStringLiteral(" ") + c.type;
            if (c.ai && dialect == SqlDialect::MySQL) sc += QStringLiteral(" AUTO_INCREMENT");
            if (c.ai && dialect == SqlDialect::SQLite && c.pk) sc += QStringLiteral(" PRIMARY KEY AUTOINCREMENT");
            if (c.nn && !(c.ai && dialect == SqlDialect::SQLite && c.pk)) sc += QStringLiteral(" NOT NULL");
            if (c.uq && !c.pk) sc += QStringLiteral(" UNIQUE");
            if (!c.defVal.isEmpty()) sc += QStringLiteral(" DEFAULT ") + quoteSqlDefault(c.defVal, c.type);
            sqlCols << sc;

            if (c.pk && !(c.ai && dialect == SqlDialect::SQLite)) pks << c.name;
            if (!c.fkTable.isEmpty()) {
                fks << QStringLiteral("    FOREIGN KEY (%1) REFERENCES %2(%3)")
                           .arg(c.name, c.fkTable, c.fkCol);
            }
        }

        mldLines << QStringLiteral("%1 (%2)").arg(t.name.toUpper(), mldCols.join(QStringLiteral(", ")));

        if (!pks.isEmpty()) {
            sqlCols << QStringLiteral("    PRIMARY KEY (%1)").arg(pks.join(QStringLiteral(", ")));
        }
        sqlCols.append(fks);

        QString block = QStringLiteral("CREATE TABLE %1 (\n%2\n)").arg(t.name, sqlCols.join(QStringLiteral(",\n")));
        if (dialect == SqlDialect::MySQL) block += QStringLiteral(" ENGINE=InnoDB DEFAULT CHARSET=utf8mb4");
        block += QStringLiteral(";");
        sqlBlocks << block;
    }

    res.mld = mldLines.join(QStringLiteral("\n"));
    res.sql = sqlBlocks.join(QStringLiteral("\n\n"));
    return res;
}

// ---------------------------------------------------------------- SQL -> MCD/MPD Import
SqlImportResult importSqlToDocument(DocumentData& doc, const QString& sqlText, bool asMcd)
{
    SqlImportResult res;
    const auto parsed = merise::sqlp::parseSqlDdl(sqlText.toStdString());
    for (const auto& d : parsed.diagnostics) {
        const QString msg = QString::fromStdString(d.message);
        if (d.severity == merise::sqlp::DiagSeverity::Error) res.errors << msg;
        else res.warnings << msg;
    }
    if (!res.errors.isEmpty() || parsed.tables.empty()) {
        if (res.errors.isEmpty()) res.errors << QStringLiteral("Aucune table CREATE TABLE trouvée.");
        return res;
    }

    doc = DocumentData();
    doc.ensureDefaultLayer();

    QHash<QString, int> tableUid;
    for (const auto& tbl : parsed.tables) {
        if (asMcd && tbl.isAssociativeTable()) {
            ShapeData a;
            a.uid = doc.nextUid++;
            a.kind = Kind::Association;
            QStringList lines;
            lines << QString::fromStdString(tbl.name).toUpper();
            for (const auto& c : tbl.columns) {
                if (c.isFk) continue;
                AttributeData ad;
                ad.name = QString::fromStdString(c.name);
                ad.type = QString::fromStdString(c.type.empty() ? "VARCHAR(100)" : c.type);
                ad.primaryKey = c.primaryKey;
                ad.notNull = c.notNull;
                a.attributes.append(ad);
                lines << ad.toDisplayLine();
            }
            a.text = lines.join('\n');
            a.autoSize();
            tableUid.insert(QString::fromStdString(tbl.name).toLower(), a.uid);
            doc.shapes.append(a);
            ++res.tablesImported;
        } else {
            ShapeData s;
            s.uid = doc.nextUid++;
            s.kind = asMcd ? Kind::Entity : Kind::Table;
            const QString tTitle = asMcd
                ? QString::fromStdString(tbl.name).toUpper()
                : QString::fromStdString(tbl.name);
            QStringList lines;
            lines << tTitle;
            for (const auto& c : tbl.columns) {
                if (asMcd && c.isFk && !c.primaryKey) continue;
                AttributeData ad;
                ad.name = QString::fromStdString(c.name);
                ad.type = QString::fromStdString(c.type.empty() ? "VARCHAR(100)" : c.type);
                ad.primaryKey = c.primaryKey;
                ad.notNull = c.notNull;
                ad.unique = c.unique;
                ad.autoIncrement = c.autoIncrement;
                ad.defaultValue = QString::fromStdString(c.defaultValue);
                s.attributes.append(ad);
                lines << ad.toDisplayLine();
            }
            s.text = lines.join('\n');
            s.autoSize();
            tableUid.insert(QString::fromStdString(tbl.name).toLower(), s.uid);
            doc.shapes.append(s);
            ++res.tablesImported;
        }
    }

    for (const auto& tbl : parsed.tables) {
        const QString srcKey = QString::fromStdString(tbl.name).toLower();
        const int srcUid = tableUid.value(srcKey, 0);
        if (srcUid == 0) continue;
        ShapeData* src = doc.findShape(srcUid);
        if (!src) continue;

        for (const auto& fk : tbl.foreignKeys) {
            const QString refKey = QString::fromStdString(fk.refTable).toLower();
            const int dstUid = tableUid.value(refKey, 0);
            if (dstUid == 0) continue;

            if (asMcd && src->kind == Kind::Association) {
                LinkData l;
                l.aUid = dstUid;
                l.bUid = srcUid;
                l.la = QStringLiteral("0,n");
                l.lb = QStringLiteral("");
                l.style = LinkStyle::Standard;
                doc.links.append(l);
                ++res.linksImported;
            } else if (asMcd) {
                ShapeData assoc;
                assoc.uid = doc.nextUid++;
                assoc.kind = Kind::Association;
                assoc.text = QStringLiteral("LIER_") + QString::fromStdString(fk.refTable).toUpper();
                assoc.autoSize();
                doc.shapes.append(assoc);

                LinkData l1;
                l1.aUid = srcUid;
                l1.bUid = assoc.uid;
                l1.la = QStringLiteral("1,1");
                l1.lb = QStringLiteral("");
                doc.links.append(l1);

                LinkData l2;
                l2.aUid = dstUid;
                l2.bUid = assoc.uid;
                l2.la = QStringLiteral("0,n");
                l2.lb = QStringLiteral("");
                doc.links.append(l2);
                res.linksImported += 2;
            } else {
                LinkData l;
                l.aUid = srcUid;
                l.bUid = dstUid;
                l.la = QStringLiteral("FK");
                l.lb = QStringLiteral("PK");
                l.style = LinkStyle::Arrow;
                l.arrow = true;
                doc.links.append(l);
                ++res.linksImported;
            }
        }
    }

    applyAutoLayout(doc);
    res.ok = true;
    return res;
}

// ---------------------------------------------------------------- Auto Layout
void applyAutoLayout(DocumentData& doc)
{
    if (doc.shapes.isEmpty()) return;
    std::vector<merise::layout::Node> nodes;
    std::vector<merise::layout::Edge> edges;
    QHash<int, std::size_t> uidToNode;

    nodes.reserve(doc.shapes.size());
    for (int i = 0; i < doc.shapes.size(); ++i) {
        const auto& s = doc.shapes[i];
        uidToNode.insert(s.uid, std::size_t(i));
        nodes.push_back(merise::layout::Node{s.x, s.y, s.w, s.h, s.kind == Kind::Inheritance ? 1 : 0});
    }
    for (const auto& l : doc.links) {
        if (!uidToNode.contains(l.aUid) || !uidToNode.contains(l.bUid)) continue;
        edges.push_back(merise::layout::Edge{
            uidToNode.value(l.aUid),
            uidToNode.value(l.bUid),
            l.arrow || l.style == LinkStyle::Inheritance
        });
    }

    merise::layout::Options opts;
    opts.spacingX = 90.0;
    opts.spacingY = 85.0;
    opts.iterations = 180;
    const auto pts = merise::layout::computeAutoLayout(nodes, edges, opts);
    for (int i = 0; i < doc.shapes.size() && std::size_t(i) < pts.size(); ++i) {
        doc.shapes[i].x = qRound(pts[i].x / 20.0) * 20.0;
        doc.shapes[i].y = qRound(pts[i].y / 20.0) * 20.0;
    }
}

// ---------------------------------------------------------------- Learning Stats
merise::learn::ModelStats computeModelStats(const DocumentData& doc)
{
    merise::learn::ModelStats st;
    for (const auto& s : doc.shapes) {
        if (s.kind == Kind::Entity) st.entityNames.push_back(s.title().toStdString());
        else if (s.kind == Kind::Association) {
            ++st.associationCount;
            QSet<int> uniqueEnts;
            int totalEntBranches = 0;
            for (const LinkData* l : doc.linksForShape(s.uid)) {
                const ShapeData* o = doc.findShape(otherUid(*l, s.uid));
                if (o && o->kind == Kind::Entity) {
                    uniqueEnts.insert(o->uid);
                    ++totalEntBranches;
                }
            }
            if (totalEntBranches >= 2 && uniqueEnts.size() < totalEntBranches) st.hasReflexive = true;
            if (uniqueEnts.size() >= 3) st.hasTernary = true;
        } else if (s.kind == Kind::Inheritance) {
            st.hasInheritance = true;
        }
    }
    for (const auto& l : doc.links) {
        if (l.relative) st.hasRelativeId = true;
    }
    st.errorCount = checkDocument(doc).errorCount;
    return st;
}

// ---------------------------------------------------------------- Built-in Examples
void loadSimpleExample(DocumentData& doc)
{
    doc = DocumentData();
    doc.ensureDefaultLayer();

    auto mkEnt = [&](const QString& text, qreal x, qreal y) {
        ShapeData s;
        s.uid = doc.nextUid++;
        s.kind = Kind::Entity;
        s.text = text;
        s.syncAttributesFromText();
        s.autoSize();
        s.x = x;
        s.y = y;
        doc.shapes.append(s);
        return s.uid;
    };
    auto mkAssoc = [&](const QString& text, qreal x, qreal y) {
        ShapeData s;
        s.uid = doc.nextUid++;
        s.kind = Kind::Association;
        s.text = text;
        s.syncAttributesFromText();
        s.autoSize();
        s.x = x;
        s.y = y;
        doc.shapes.append(s);
        return s.uid;
    };
    auto mkLink = [&](int a, int b, const QString& la, const QString& lb) {
        LinkData l;
        l.aUid = a;
        l.bUid = b;
        l.la = la;
        l.lb = lb;
        doc.links.append(l);
    };

    const int cli = mkEnt(QStringLiteral("CLIENT\n#id_client : INT\nnom : VARCHAR(80)\nemail : VARCHAR(120)"), -300, -40);
    const int passer = mkAssoc(QStringLiteral("PASSER"), -100, -40);
    const int cmd = mkEnt(QStringLiteral("COMMANDE\n#num_cmd : INT\ndate_cmd : DATE"), 100, -40);
    const int contenir = mkAssoc(QStringLiteral("CONTENIR\nquantite : INT\nprix_unitaire : DECIMAL(10,2)"), 100, 140);
    const int prod = mkEnt(QStringLiteral("PRODUIT\n#ref_prod : VARCHAR(20)\ndesignation : VARCHAR(100)\nprix_ht : DECIMAL(10,2)"), 320, 140);

    mkLink(cli, passer, QStringLiteral("0,n"), QString());
    mkLink(cmd, passer, QStringLiteral("1,1"), QString());
    mkLink(cmd, contenir, QStringLiteral("1,n"), QString());
    mkLink(prod, contenir, QStringLiteral("0,n"), QString());
}

void loadCompleteExample(DocumentData& doc)
{
    doc = DocumentData();
    doc.ensureDefaultLayer();

    auto mk = [&](Kind k, const QString& text, qreal x, qreal y) {
        ShapeData s;
        s.uid = doc.nextUid++;
        s.kind = k;
        s.text = text;
        s.syncAttributesFromText();
        s.autoSize();
        s.x = x;
        s.y = y;
        doc.shapes.append(s);
        return s.uid;
    };
    auto lnk = [&](int a, int b, const QString& la, const QString& lb,
                   const QString& role = QString(), LinkStyle style = LinkStyle::Standard,
                   bool rel = false) {
        LinkData l;
        l.aUid = a;
        l.bUid = b;
        l.la = la;
        l.lb = lb;
        l.role = role;
        l.style = style;
        l.relative = rel;
        l.arrow = (style == LinkStyle::Inheritance || style == LinkStyle::Arrow);
        doc.links.append(l);
    };

    const int pers = mk(Kind::Entity, QStringLiteral("PERSONNE\n#id_personne : INT\nnom : VARCHAR(80)\nemail : VARCHAR(120)"), 0, -280);
    const int inh = mk(Kind::Inheritance, QStringLiteral("XT"), 0, -150);
    const int cli = mk(Kind::Entity, QStringLiteral("CLIENT\nremise : DECIMAL(4,2)"), -220, -40);
    const int emp = mk(Kind::Entity, QStringLiteral("EMPLOYE\nposte : VARCHAR(60)"), 180, -40);
    const int enc = mk(Kind::Association, QStringLiteral("ENCADRER"), 440, -40);

    const int pas = mk(Kind::Association, QStringLiteral("PASSER"), -220, 120);
    const int cmd = mk(Kind::Entity, QStringLiteral("COMMANDE\n#id_commande : INT\ndate_cmd : DATE"), 0, 120);
    const int app = mk(Kind::Association, QStringLiteral("COMPRENDRE"), 220, 120);
    const int lig = mk(Kind::Entity, QStringLiteral("LIGNE\n#num_ligne : INT\nquantite : INT"), 440, 120);

    const int liv = mk(Kind::Association, QStringLiteral("LIVRER\ndate_liv : DATE\nqte_livree : INT"), 0, 280);
    const int pro = mk(Kind::Entity, QStringLiteral("PRODUIT\n#id_produit : INT\nlibelle : VARCHAR(100)\nprix : DECIMAL(8,2)"), -260, 280);
    const int ent = mk(Kind::Entity, QStringLiteral("ENTREPOT\n#id_entrepot : INT\nville : VARCHAR(80)"), 260, 280);

    lnk(pers, inh, QString(), QString(), QString(), LinkStyle::Inheritance);
    lnk(inh, cli, QString(), QString(), QString(), LinkStyle::Inheritance);
    lnk(inh, emp, QString(), QString(), QString(), LinkStyle::Inheritance);

    lnk(emp, enc, QStringLiteral("0,n"), QString(), QStringLiteral("manager"));
    lnk(emp, enc, QStringLiteral("0,1"), QString(), QStringLiteral("subordonne"));

    lnk(cli, pas, QStringLiteral("0,n"), QString());
    lnk(cmd, pas, QStringLiteral("1,1"), QString());

    lnk(cmd, app, QStringLiteral("1,n"), QString());
    lnk(lig, app, QStringLiteral("1,1"), QString(), QString(), LinkStyle::Relative, true);

    lnk(cmd, liv, QStringLiteral("0,n"), QString());
    lnk(pro, liv, QStringLiteral("0,n"), QString());
    lnk(ent, liv, QStringLiteral("0,n"), QString());
}

} // namespace merise_mobile
