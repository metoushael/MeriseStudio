#pragma once
// Outils pédagogiques : vérification du MCD, passage au MLD et au SQL, exemple.
#include "../canvas/diagram.h"

#include <QHash>
#include <QRegularExpression>
#include <QSet>

namespace merise {

enum class SqlDialect {
    MySQL = 0,
    PostgreSQL = 1,
    SQLite = 2
};

struct Report {
    QStringList errors;
    QStringList warnings;
    QList<ShapeItem*> faulty;
};

struct Result {
    QString mld;
    QString sql;
};

inline QList<ShapeItem*> shapesOf(const DiagramScene* sc, Kind k)
{
    QList<ShapeItem*> out;
    if (!sc) return out;
    for (QGraphicsItem* it : sc->items(Qt::AscendingOrder)) {
        if (auto* s = dynamic_cast<ShapeItem*>(it)) {
            if (s->kind == k) out << s;
        }
    }
    return out;
}

inline ShapeItem* other(LinkItem* l, ShapeItem* s) { return l->a == s ? l->b : l->a; }
inline QString cardOf(LinkItem* l, ShapeItem* entity) { return l->a == entity ? l->la : l->lb; }

inline QStringList attributes(ShapeItem* s)
{
    QStringList out;
    if (!s) return out;
    for (const QString& line : s->text.split('\n').mid(1)) {
        if (!line.trimmed().isEmpty()) out << line.trimmed();
    }
    return out;
}

inline Report check(const DiagramScene* sc)
{
    Report r;
    QSet<QString> seenErrors;
    QSet<ShapeItem*> seenFaulty;
    auto fail = [&](ShapeItem* s, const QString& msg) {
        if (!seenErrors.contains(msg)) {
            seenErrors.insert(msg);
            r.errors << msg;
        }
        if (s && !seenFaulty.contains(s)) {
            seenFaulty.insert(s);
            r.faulty << s;
        }
    };

    const auto entities = shapesOf(sc, Kind::Entity);
    const auto assocs = shapesOf(sc, Kind::Association);
    if (entities.isEmpty()) r.errors << QStringLiteral("Le schéma ne contient aucune entité.");

    QStringList names, attrs;
    for (ShapeItem* s : entities + assocs) {
        const QString n = s->title().trimmed();
        if (names.contains(n, Qt::CaseInsensitive)) {
            fail(s, QStringLiteral("Le nom « ") + n + QStringLiteral(" » est utilisé deux fois."));
        }
        names << n;
        for (QString a : attributes(s)) {
            a = a.section(':', 0, 0).remove('#').trimmed();
            if (a.isEmpty()) continue;
            if (attrs.contains(a, Qt::CaseInsensitive)) {
                r.warnings << QStringLiteral("L'attribut « ") + a
                    + QStringLiteral(" » apparaît plusieurs fois : en Merise, une donnée n'est décrite qu'une fois.");
            }
            attrs << a;
        }
    }

    for (ShapeItem* e : entities) {
        if (attributes(e).filter(QRegularExpression(QStringLiteral("^#"))).isEmpty()) {
            fail(e, QStringLiteral("L'entité « ") + e->title()
                + QStringLiteral(" » n'a pas d'identifiant (mettez # devant l'attribut)."));
        }
        bool linked = false;
        for (LinkItem* l : e->links) {
            if (!l) continue;
            ShapeItem* o = other(l, e);
            if (!o) continue;
            if (o->kind == Kind::Association) linked = true;
            if (o->kind == Kind::Entity) {
                fail(e, QStringLiteral("« ") + e->title() + QStringLiteral(" » est reliée directement à « ")
                    + o->title() + QStringLiteral(" » : il faut une association entre les deux."));
            }
        }
        if (!linked) {
            r.warnings << QStringLiteral("L'entité « ") + e->title()
                + QStringLiteral(" » n'est reliée à aucune association.");
        }
    }

    const QStringList valid{QStringLiteral("0,1"), QStringLiteral("1,1"),
                            QStringLiteral("0,N"), QStringLiteral("1,N")};
    for (ShapeItem* a : assocs) {
        int count = 0;
        for (LinkItem* l : a->links) {
            if (!l) continue;
            ShapeItem* e = other(l, a);
            if (!e) continue;
            if (e->kind == Kind::Association) {
                fail(a, QStringLiteral("Deux associations ne peuvent pas être reliées entre elles (« ")
                    + a->title() + QStringLiteral(" »)."));
            }
            if (e->kind != Kind::Entity) continue;
            ++count;
            if (!valid.contains(cardOf(l, e))) {
                fail(a, QStringLiteral("Cardinalité manquante ou invalide entre « ") + e->title()
                    + QStringLiteral(" » et « ") + a->title() + QStringLiteral(" » (double-clic sur la liaison)."));
            }
        }
        if (count < 2) {
            fail(a, QStringLiteral("L'association « ") + a->title()
                + QStringLiteral(" » doit avoir au moins deux pattes."));
        }
    }

    r.warnings.removeDuplicates();
    return r;
}

inline QString ident(const QString& s)
{
    QString out;
    for (QChar c : s.trimmed().normalized(QString::NormalizationForm_D)) {
        if (c.category() == QChar::Mark_NonSpacing) continue;
        out += c.isLetterOrNumber() ? c : QChar('_');
    }
    return out;
}

struct Column { QString name, type; bool notNull, unique; };
struct Foreign { QStringList cols, refCols; QString ref; };
struct Table {
    QString name;
    QList<Column> cols;
    QStringList pk;
    QList<Foreign> fks;

    QString add(const QString& wanted, const QString& type, bool notNull, bool unique = false)
    {
        QString n = wanted;
        auto taken = [&](const QString& x) {
            for (const Column& c : cols) if (c.name == x) return true;
            return false;
        };
        for (int i = 2; taken(n); ++i) n = wanted + QLatin1Char('_') + QString::number(i);
        cols.append(Column{n, type, notNull, unique});
        return n;
    }

    QString typeOf(const QString& n) const
    {
        for (const Column& c : cols) if (c.name == n) return c.type;
        return QStringLiteral("INT");
    }

    void addAttribute(QString a)
    {
        const bool key = a.startsWith('#');
        if (key) a = a.mid(1);
        const QString t = a.section(':', 1).trimmed();
        const QString n = add(ident(a.section(':', 0, 0)), t.isEmpty() ? QStringLiteral("VARCHAR(255)") : t, key);
        if (key) pk << n;
    }
};

inline void reference(Table& from, const Table& to, bool notNull, bool unique, bool inKey)
{
    Foreign f;
    f.ref = to.name;
    f.refCols = to.pk;
    const bool alone = to.pk.size() == 1;
    for (const QString& k : to.pk) {
        f.cols << from.add(k, to.typeOf(k), notNull, unique && alone);
    }
    if (inKey) from.pk << f.cols;
    from.fks << f;
}

inline Result convert(const DiagramScene* sc, SqlDialect dialect = SqlDialect::PostgreSQL)
{
    QList<Table> tables;
    QHash<ShapeItem*, int> index;
    QStringList rules;

    for (ShapeItem* e : shapesOf(sc, Kind::Entity)) {
        Table t;
        t.name = ident(e->title());
        for (const QString& a : attributes(e)) t.addAttribute(a);
        index[e] = int(tables.size());
        tables << t;
        rules << QStringLiteral("L'entité ") + e->title()
            + QStringLiteral(" devient une table ; son identifiant devient la clé primaire.");
    }

    for (ShapeItem* a : shapesOf(sc, Kind::Association)) {
        QList<LinkItem*> legs;
        for (LinkItem* l : a->links) {
            if (l && other(l, a) && other(l, a)->kind == Kind::Entity) legs << l;
        }
        int host = -1;
        if (legs.size() == 2) {
            for (int i = 0; i < 2; ++i) {
                const QString c = cardOf(legs[i], other(legs[i], a));
                if (c == QStringLiteral("1,1") || (c == QStringLiteral("0,1") && host < 0)) host = i;
            }
        }
        if (host >= 0) {
            ShapeItem* from = other(legs[host], a);
            ShapeItem* to = other(legs[1 - host], a);
            const bool mandatory = cardOf(legs[host], from) == QStringLiteral("1,1");
            const bool oneToOne = cardOf(legs[1 - host], to).endsWith(QStringLiteral(",1"));
            const Table target = tables[index[to]];
            Table& t = tables[index[from]];
            reference(t, target, mandatory, oneToOne, false);
            for (const QString& x : attributes(a)) t.addAttribute(x);
            rules << QStringLiteral("L'association ") + a->title() + QStringLiteral(" a un maximum à 1 côté ")
                + from->title() + QStringLiteral(" : la clé de ") + to->title() + QStringLiteral(" migre dans ")
                + from->title() + QStringLiteral(" comme clé étrangère.");
        } else {
            Table t;
            t.name = ident(a->title());
            for (LinkItem* l : legs) reference(t, tables[index[other(l, a)]], true, false, true);
            for (const QString& x : attributes(a)) t.addAttribute(x);
            tables << t;
            rules << QStringLiteral("L'association ") + a->title()
                + QStringLiteral(" devient une table dont la clé réunit les clés des entités reliées.");
        }
    }

    Result res;
    QString alters;
    if (dialect == SqlDialect::SQLite) {
        res.sql += QStringLiteral("PRAGMA foreign_keys = ON;\n\n");
    }

    for (const Table& t : tables) {
        QStringList mld, defs;
        for (const Column& c : t.cols) {
            QString m = c.name;
            for (const Foreign& f : t.fks) {
                if (f.cols.contains(c.name)) {
                    m = QLatin1Char('#') + m;
                    break;
                }
            }
            if (t.pk.contains(c.name)) m = QLatin1Char('_') + m + QLatin1Char('_');
            mld << m;
            defs << QStringLiteral("    ") + c.name + QLatin1Char(' ') + c.type
                + (c.notNull ? QStringLiteral(" NOT NULL") : QString())
                + (c.unique ? QStringLiteral(" UNIQUE") : QString());
        }
        if (!t.pk.isEmpty()) {
            defs << QStringLiteral("    PRIMARY KEY (") + t.pk.join(QStringLiteral(", ")) + QLatin1Char(')');
        }
        if (dialect == SqlDialect::SQLite) {
            for (const Foreign& f : t.fks) {
                defs << QStringLiteral("    FOREIGN KEY (") + f.cols.join(QStringLiteral(", "))
                    + QStringLiteral(") REFERENCES ") + f.ref + QStringLiteral(" (")
                    + f.refCols.join(QStringLiteral(", ")) + QLatin1Char(')');
            }
        }
        res.mld += t.name + QStringLiteral(" (") + mld.join(QStringLiteral(", ")) + QStringLiteral(")\n");
        res.sql += QStringLiteral("CREATE TABLE ") + t.name + QStringLiteral(" (\n")
            + defs.join(QStringLiteral(",\n")) + QStringLiteral("\n);\n\n");
        if (dialect != SqlDialect::SQLite) {
            for (const Foreign& f : t.fks) {
                const QString fkName = QStringLiteral("fk_") + t.name + QLatin1Char('_') + f.ref;
                alters += QStringLiteral("ALTER TABLE ") + t.name
                    + QStringLiteral(" ADD CONSTRAINT ") + fkName
                    + QStringLiteral(" FOREIGN KEY (") + f.cols.join(QStringLiteral(", "))
                    + QStringLiteral(") REFERENCES ") + f.ref
                    + QStringLiteral(" (") + f.refCols.join(QStringLiteral(", ")) + QStringLiteral(");\n");
            }
        }
    }
    res.mld += QStringLiteral("\n_clé primaire_   #clé étrangère\n\nRègles appliquées :\n- ")
        + rules.join(QStringLiteral("\n- "));
    res.sql += alters;
    return res;
}

inline void loadExample(DiagramScene* sc)
{
    if (!sc) return;
    const QJsonObject before = sc->toJson();
    sc->wipe();
    sc->ensureDefaultLayer();
    const bool oldSnap = snapSuspended();
    snapSuspended() = true;
    ShapeItem* client = sc->addShapeAt(Kind::Entity, QPointF(-260, 0),
        QStringLiteral("CLIENT\n#id_client : INT\nnom : VARCHAR(50)\nemail : VARCHAR(100)"));
    ShapeItem* passer = sc->addShapeAt(Kind::Association, QPointF(0, 0),
        QStringLiteral("PASSER"));
    ShapeItem* order = sc->addShapeAt(Kind::Entity, QPointF(260, 0),
        QStringLiteral("COMMANDE\n#num_commande : INT\ndate_commande : DATE\nmontant : DECIMAL(10,2)"));
    sc->addLink(client, passer, false, QStringLiteral("0,N"), QString());
    sc->addLink(order, passer, false, QStringLiteral("1,1"), QString());
    snapSuspended() = oldSnap;
    sc->commit(QStringLiteral("Charger l'exemple"), before);
}

} // namespace merise
