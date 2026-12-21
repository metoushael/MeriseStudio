#pragma once
// Outils pédagogiques : vérification du MCD, passage au MLD et au SQL, exemple.
#include "diagram.h"
#include <QHash>
#include <QRegularExpression>

namespace merise {

struct Report { QStringList errors, warnings; QList<ShapeItem*> faulty; };
struct Result { QString mld, sql; };

inline QList<ShapeItem*> shapesOf(const DiagramScene* sc, Kind k)
{
    QList<ShapeItem*> out;
    for (QGraphicsItem* it : sc->items(Qt::AscendingOrder))
        if (auto* s = dynamic_cast<ShapeItem*>(it)) if (s->kind == k) out << s;
    return out;
}
inline ShapeItem* other(LinkItem* l, ShapeItem* s) { return l->a == s ? l->b : l->a; }
inline QString cardOf(LinkItem* l, ShapeItem* entity) { return l->a == entity ? l->la : l->lb; }
inline QStringList attributes(ShapeItem* s)
{
    QStringList out;
    for (const QString& line : s->text.split('\n').mid(1))
        if (!line.trimmed().isEmpty()) out << line.trimmed();
    return out;
}

inline Report check(const DiagramScene* sc)
{
    Report r;
    auto fail = [&](ShapeItem* s, const QString& msg) { r.errors << msg; r.faulty << s; };
    const auto entities = shapesOf(sc, Kind::Entity);
    const auto assocs = shapesOf(sc, Kind::Association);
    if (entities.isEmpty()) r.errors << "Le schéma ne contient aucune entité.";

    QStringList names, attrs;
    for (ShapeItem* s : entities + assocs) {
        const QString n = s->title().trimmed();
        if (names.contains(n, Qt::CaseInsensitive)) fail(s, "Le nom « " + n + " » est utilisé deux fois.");
        names << n;
        for (QString a : attributes(s)) {
            a = a.section(':', 0, 0).remove('#').trimmed();
            if (attrs.contains(a, Qt::CaseInsensitive))
                r.warnings << "L'attribut « " + a + " » apparaît plusieurs fois : en Merise, une donnée n'est décrite qu'une fois.";
            attrs << a;
        }
    }
    for (ShapeItem* e : entities) {
        if (attributes(e).filter(QRegularExpression("^#")).isEmpty())
            fail(e, "L'entité « " + e->title() + " » n'a pas d'identifiant (mettez # devant l'attribut).");
        bool linked = false;
        for (LinkItem* l : e->links) {
            ShapeItem* o = other(l, e);
            if (o->kind == Kind::Association) linked = true;
            if (o->kind == Kind::Entity) fail(e, "« " + e->title() + " » est reliée directement à « " + o->title() + " » : il faut une association entre les deux.");
        }
        if (!linked) r.warnings << "L'entité « " + e->title() + " » n'est reliée à aucune association.";
    }
    const QStringList valid{"0,1", "1,1", "0,N", "1,N"};
    for (ShapeItem* a : assocs) {
        int count = 0;
        for (LinkItem* l : a->links) {
            ShapeItem* e = other(l, a);
            if (e->kind == Kind::Association) fail(a, "Deux associations ne peuvent pas être reliées entre elles (« " + a->title() + " »).");
            if (e->kind != Kind::Entity) continue;
            ++count;
            if (!valid.contains(cardOf(l, e)))
                fail(a, "Cardinalité manquante ou invalide entre « " + e->title() + " » et « " + a->title() + " » (double-clic sur la liaison).");
        }
        if (count < 2) fail(a, "L'association « " + a->title() + " » doit avoir au moins deux pattes.");
    }
    r.errors.removeDuplicates();
    r.warnings.removeDuplicates();
    return r;
}

// Nom SQL : sans accents ni espaces.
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
        auto taken = [&](const QString& x) { for (const Column& c : cols) if (c.name == x) return true; return false; };
        for (int i = 2; taken(n); ++i) n = wanted + "_" + QString::number(i);
        cols.append(Column{n, type, notNull, unique});
        return n;
    }
    QString typeOf(const QString& n) const { for (const Column& c : cols) if (c.name == n) return c.type; return "INT"; }
    void addAttribute(QString a)   // « #nom : TYPE » (type facultatif)
    {
        const bool key = a.startsWith('#');
        if (key) a = a.mid(1);
        const QString t = a.section(':', 1).trimmed();
        const QString n = add(ident(a.section(':', 0, 0)), t.isEmpty() ? QString("VARCHAR(255)") : t, key);
        if (key) pk << n;
    }
};

inline void reference(Table& from, const Table& to, bool notNull, bool unique, bool inKey)
{
    Foreign f;
    f.ref = to.name;
    f.refCols = to.pk;
    const bool alone = to.pk.size() == 1;
    for (const QString& k : to.pk) f.cols << from.add(k, to.typeOf(k), notNull, unique && alone);
    if (inKey) from.pk << f.cols;
    from.fks << f;
}

// À appeler seulement si check() ne signale aucune erreur.
inline Result convert(const DiagramScene* sc)
{
    QList<Table> tables;
    QHash<ShapeItem*, int> index;
    QStringList rules;
    for (ShapeItem* e : shapesOf(sc, Kind::Entity)) {
        Table t;
        t.name = ident(e->title());
        for (const QString& a : attributes(e)) t.addAttribute(a);
        index[e] = tables.size();
        tables << t;
        rules << "L'entité " + e->title() + " devient une table ; son identifiant devient la clé primaire.";
    }
    for (ShapeItem* a : shapesOf(sc, Kind::Association)) {
        QList<LinkItem*> legs;
        for (LinkItem* l : a->links) if (other(l, a)->kind == Kind::Entity) legs << l;
        int host = -1;
        if (legs.size() == 2)
            for (int i = 0; i < 2; ++i) {
                const QString c = cardOf(legs[i], other(legs[i], a));
                if (c == "1,1" || (c == "0,1" && host < 0)) host = i;
            }
        if (host >= 0) {   // binaire avec un maximum à 1 : clé étrangère
            ShapeItem* from = other(legs[host], a);
            ShapeItem* to = other(legs[1 - host], a);
            const bool mandatory = cardOf(legs[host], from) == "1,1";
            const bool oneToOne = cardOf(legs[1 - host], to).endsWith(",1");
            const Table target = tables[index[to]];
            Table& t = tables[index[from]];
            reference(t, target, mandatory, oneToOne, false);
            for (const QString& x : attributes(a)) t.addAttribute(x);
            rules << "L'association " + a->title() + " a un maximum à 1 côté " + from->title()
                     + " : la clé de " + to->title() + " migre dans " + from->title() + " comme clé étrangère.";
        } else {           // sinon : l'association devient une table
            Table t;
            t.name = ident(a->title());
            for (LinkItem* l : legs) reference(t, tables[index[other(l, a)]], true, false, true);
            for (const QString& x : attributes(a)) t.addAttribute(x);
            tables << t;
            rules << "L'association " + a->title() + " devient une table dont la clé réunit les clés des entités reliées.";
        }
    }

    Result res;
    QString alters;
    for (const Table& t : tables) {
        QStringList mld, defs;
        for (const Column& c : t.cols) {
            QString m = c.name;
            for (const Foreign& f : t.fks) if (f.cols.contains(c.name)) m = "#" + m;
            if (t.pk.contains(c.name)) m = "_" + m + "_";
            mld << m;
            defs << "    " + c.name + " " + c.type + (c.notNull ? " NOT NULL" : "") + (c.unique ? " UNIQUE" : "");
        }
        defs << "    PRIMARY KEY (" + t.pk.join(", ") + ")";
        res.mld += t.name + " (" + mld.join(", ") + ")\n";
        res.sql += "CREATE TABLE " + t.name + " (\n" + defs.join(",\n") + "\n);\n\n";
        for (const Foreign& f : t.fks)
            alters += "ALTER TABLE " + t.name + " ADD FOREIGN KEY (" + f.cols.join(", ") + ") REFERENCES "
                      + f.ref + " (" + f.refCols.join(", ") + ");\n";
    }
    res.mld += "\n_clé primaire_   #clé étrangère\n\nRègles appliquées :\n- " + rules.join("\n- ");
    res.sql += alters;
    return res;
}

inline void loadExample(DiagramScene* sc)
{
    const QJsonObject before = sc->toJson();
    auto make = [&](Kind k, const QString& text, qreal x) {
        auto* s = new ShapeItem(k, text);
        sc->addItem(s);
        s->setPos(x, 0);
        return s;
    };
    sc->wipe();
    ShapeItem* client = make(Kind::Entity, "CLIENT\n#id_client : INT\nnom : VARCHAR(50)", -260);
    ShapeItem* passer = make(Kind::Association, "PASSER", 0);
    ShapeItem* order = make(Kind::Entity, "COMMANDE\n#num_commande : INT\ndate_commande : DATE", 260);
    auto* l1 = new LinkItem(client, passer);  l1->la = "0,N";  sc->addItem(l1);
    auto* l2 = new LinkItem(order, passer);   l2->la = "1,1";  sc->addItem(l2);
    sc->commit("Charger l'exemple", before);
}

} // namespace merise
