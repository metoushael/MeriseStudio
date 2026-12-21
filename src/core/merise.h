#pragma once
// Outils pédagogiques Merise 2 : vérification avancée, dictionnaire de données,
// passage au MLD et au SQL multi-SGBD (MySQL, PostgreSQL, SQLite), exemples.
// Prend en charge : entités, associations binaires / réflexives / ternaires (n-aires),
// CIF, héritage (stratégie table-par-sous-classe), identifiants relatifs,
// contraintes d'intégrité (X, I, E, S, T, XT), synchronisations MCT/MOT,
// détection des mots réservés SQL et contraintes colonnes (NOT NULL, UNIQUE, DEFAULT, AUTO_INCREMENT).

#include "../canvas/diagram.h"
#include "sql_parser.h"

#include <QHash>
#include <QList>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>

namespace merise {

enum class SqlDialect {
    MySQL = 0,
    PostgreSQL = 1,
    SQLite = 2
};

enum class Severity {
    Error = 0,
    Warning = 1,
    Info = 2
};

struct Issue {
    Severity severity = Severity::Error;
    QString code;
    QString message;
    QString suggestion;
    ShapeItem* shape = nullptr;
};

struct Report {
    QStringList errors;
    QStringList warnings;
    QStringList infos;
    QList<Issue> issues;
    QList<ShapeItem*> faulty;
};

struct DictionaryEntry {
    QString entityOrAssoc;
    QString code;
    QString type;
    QString constraints;
    QString description;
    bool isKey = false;
};

struct Result {
    QString mld;
    QString sql;
    QList<DictionaryEntry> dictionary;
};

inline QString sqlDialectName(SqlDialect d)
{
    switch (d) {
    case SqlDialect::MySQL:      return QStringLiteral("MySQL");
    case SqlDialect::PostgreSQL: return QStringLiteral("PostgreSQL");
    case SqlDialect::SQLite:     return QStringLiteral("SQLite");
    }
    return QStringLiteral("MySQL");
}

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

inline QList<AttributeDef> effectiveAttributes(ShapeItem* s)
{
    if (!s) return {};
    if (s->supportsStructuredAttrs() && !s->attributes.isEmpty()) return s->attributes;
    QList<AttributeDef> out;
    for (const QString& line : attributes(s)) {
        QString raw = line.trimmed();
        AttributeDef a;
        if (raw.startsWith('#')) {
            a.primaryKey = true;
            a.notNull = true;
            raw = raw.mid(1).trimmed();
        }
        const int col = raw.indexOf(':');
        if (col >= 0) {
            a.name = raw.left(col).trimmed();
            a.type = raw.mid(col + 1).trimmed();
        } else {
            a.name = raw;
            a.type = QStringLiteral("VARCHAR(100)");
        }
        if (!a.name.isEmpty()) out.append(a);
    }
    return out;
}

inline QString safeIdent(QString s)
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

inline bool isSqlReservedWord(const QString& ident)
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

inline bool isValidCard(const QString& c)
{
    static const QRegularExpression re(QStringLiteral("^(0|1)\\s*,\\s*(1|n|N|[1-9][0-9]*)$"));
    return re.match(c.trimmed()).hasMatch();
}

inline QString maxCard(const QString& c)
{
    const QString t = c.trimmed();
    const int k = t.indexOf(',');
    return k < 0 ? QString() : t.mid(k + 1).trimmed().toUpper();
}

inline QString minCard(const QString& c)
{
    const QString t = c.trimmed();
    const int k = t.indexOf(',');
    return k < 0 ? QString() : t.left(k).trimmed();
}

inline QString pkOf(ShapeItem* e)
{
    for (const AttributeDef& a : effectiveAttributes(e)) {
        if (a.primaryKey) return safeIdent(a.name);
    }
    return QStringLiteral("id_") + safeIdent(e ? e->title() : QStringLiteral("entite")).toLower();
}

inline QString pkTypeOf(ShapeItem* e)
{
    for (const AttributeDef& a : effectiveAttributes(e)) {
        if (a.primaryKey && !a.type.trimmed().isEmpty()) return a.type.trimmed().toUpper();
    }
    return QStringLiteral("INT");
}

inline QString sqlColumnType(const AttributeDef& a, SqlDialect dialect, bool isPkColumn)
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

inline QString quoteSqlDefault(const QString& defVal, const QString& colType)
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

inline QString columnSqlDef(const AttributeDef& a, SqlDialect dialect, bool singlePk, bool forceNotNull = false)
{
    const QString name = safeIdent(a.name);
    const QString colType = sqlColumnType(a, dialect, singlePk && a.primaryKey);
    QString out = name + QStringLiteral(" ") + colType;
    if (singlePk && a.primaryKey && a.autoIncrement) {
        if (dialect == SqlDialect::MySQL)  out += QStringLiteral(" AUTO_INCREMENT");
        if (dialect == SqlDialect::SQLite) out += QStringLiteral(" PRIMARY KEY AUTOINCREMENT");
    }
    if ((a.notNull || forceNotNull || a.primaryKey) && !(dialect == SqlDialect::SQLite && singlePk && a.primaryKey && a.autoIncrement)) {
        out += QStringLiteral(" NOT NULL");
    }
    if (a.unique && !a.primaryKey) {
        out += QStringLiteral(" UNIQUE");
    }
    if (!a.defaultValue.trimmed().isEmpty()) {
        out += QStringLiteral(" DEFAULT ") + quoteSqlDefault(a.defaultValue, colType);
    }
    return out;
}

// Résout le parent d'héritage pour une entité donnée (via un nœud Kind::Inheritance)
struct InheritanceGroup {
    ShapeItem* node = nullptr;
    ShapeItem* parent = nullptr;
    QList<ShapeItem*> children;
    QString constraintCode;
};

inline QList<InheritanceGroup> collectInheritances(const DiagramScene* sc)
{
    QList<InheritanceGroup> groups;
    for (ShapeItem* inh : shapesOf(sc, Kind::Inheritance)) {
        InheritanceGroup g;
        g.node = inh;
        g.constraintCode = inh->constraintCode.trimmed().toUpper();
        if (g.constraintCode.isEmpty()) g.constraintCode = QStringLiteral("XT");

        // Heuristique claire Merise 2 :
        // - Un lien de style Inheritance ou fléché partant de l'entité vers le triangle (ou l'entité la plus haute)
        //   désigne la classe mère (super-entité).
        QList<ShapeItem*> connectedEntities;
        QList<ShapeItem*> arrowSources;
        for (LinkItem* l : inh->links) {
            if (!l || !l->a || !l->b) continue;
            ShapeItem* o = other(l, inh);
            if (!o || o->kind != Kind::Entity) continue;
            connectedEntities << o;
            if (l->style == LinkStyle::Inheritance || l->arrow) {
                if (l->a == o && l->b == inh) arrowSources << o;
                else if (l->b == o && l->a == inh && !l->arrow) arrowSources << o;
            }
        }
        if (arrowSources.size() == 1) {
            g.parent = arrowSources.first();
        } else if (!connectedEntities.isEmpty()) {
            // Prendre l'entité placée le plus haut sur la page comme super-entité
            ShapeItem* top = connectedEntities.first();
            for (ShapeItem* e : connectedEntities) {
                if (e->y() < top->y()) top = e;
            }
            g.parent = top;
        }
        for (ShapeItem* e : connectedEntities) {
            if (e != g.parent && !g.children.contains(e)) g.children << e;
        }
        groups << g;
    }
    return groups;
}

// Trouve les entités parentes via lien d'identifiant relatif (LinkItem::relative == true)
inline QHash<ShapeItem*, QList<ShapeItem*>> collectRelativeParents(const DiagramScene* sc)
{
    QHash<ShapeItem*, QList<ShapeItem*>> map;
    for (ShapeItem* assoc : shapesOf(sc, Kind::Association)) {
        // Pour chaque lien marqué "relative" côté entité E1 (cardinalité 1,1),
        // E1 dépend de l'autre entité E2 de l'association.
        QList<LinkItem*> relLinks;
        QList<ShapeItem*> allEnts;
        for (LinkItem* l : assoc->links) {
            if (!l) continue;
            ShapeItem* o = other(l, assoc);
            if (!o || o->kind != Kind::Entity) continue;
            if (!allEnts.contains(o)) allEnts << o;
            if (l->relative || l->style == LinkStyle::Relative) relLinks << l;
        }
        for (LinkItem* rl : relLinks) {
            ShapeItem* childEnt = other(rl, assoc);
            for (ShapeItem* cand : allEnts) {
                if (cand != childEnt && !map[childEnt].contains(cand)) {
                    map[childEnt] << cand;
                }
            }
        }
    }
    return map;
}

inline QList<DictionaryEntry> buildDataDictionary(const DiagramScene* sc)
{
    QList<DictionaryEntry> out;
    if (!sc) return out;
    for (ShapeItem* s : shapesOf(sc, Kind::Entity) + shapesOf(sc, Kind::Association)) {
        const QString owner = s->title().trimmed();
        for (const AttributeDef& a : effectiveAttributes(s)) {
            DictionaryEntry e;
            e.entityOrAssoc = owner;
            e.code = safeIdent(a.name);
            e.type = a.type.trimmed().isEmpty() ? QStringLiteral("VARCHAR(100)") : a.type.trimmed().toUpper();
            QStringList flags;
            if (a.primaryKey) flags << QStringLiteral("PK");
            if (a.notNull || a.primaryKey) flags << QStringLiteral("NOT NULL");
            if (a.unique && !a.primaryKey) flags << QStringLiteral("UNIQUE");
            if (a.autoIncrement) flags << QStringLiteral("AUTO_INCREMENT");
            if (!a.defaultValue.trimmed().isEmpty()) {
                flags << QStringLiteral("DEFAULT ") + a.defaultValue.trimmed();
            }
            e.constraints = flags.join(QStringLiteral(", "));
            e.description = s->description;
            e.isKey = a.primaryKey;
            out.append(e);
        }
    }
    return out;
}

inline Report check(const DiagramScene* sc)
{
    Report r;
    QSet<QString> seenErrors;
    QSet<QString> seenWarnings;
    QSet<QString> seenInfos;
    QSet<ShapeItem*> seenFaulty;

    auto addIssue = [&](Severity sev, ShapeItem* s, const QString& code,
                        const QString& msg, const QString& suggestion) {
        Issue iss{sev, code, msg, suggestion, s};
        r.issues << iss;
        if (sev == Severity::Error) {
            if (!seenErrors.contains(msg)) { seenErrors.insert(msg); r.errors << msg; }
            if (s && !seenFaulty.contains(s)) { seenFaulty.insert(s); r.faulty << s; }
        } else if (sev == Severity::Warning) {
            if (!seenWarnings.contains(msg)) { seenWarnings.insert(msg); r.warnings << msg; }
        } else {
            if (!seenInfos.contains(msg)) { seenInfos.insert(msg); r.infos << msg; }
        }
    };

    const auto entities = shapesOf(sc, Kind::Entity);
    const auto assocs   = shapesOf(sc, Kind::Association);
    const auto cifs     = shapesOf(sc, Kind::CIF);
    const auto cstrs    = shapesOf(sc, Kind::Constraint);
    const auto syncs    = shapesOf(sc, Kind::Synchronization);

    if (entities.isEmpty()) {
        addIssue(Severity::Error, nullptr, QStringLiteral("MCD-001"),
                 QStringLiteral("Le schéma ne contient aucune entité."),
                 QStringLiteral("Insérez au moins une entité depuis la palette gauche (ou Ctrl+E)."));
    }

    const auto inhGroups = collectInheritances(sc);
    QSet<ShapeItem*> childEntities;
    for (const auto& g : inhGroups) {
        if (!g.parent) {
            addIssue(Severity::Error, g.node, QStringLiteral("INH-001"),
                     QStringLiteral("Le symbole d'héritage n'a pas de super-entité (classe mère)."),
                     QStringLiteral("Reliez l'entité mère au sommet du triangle d'héritage."));
        }
        if (g.children.isEmpty()) {
            addIssue(Severity::Warning, g.node, QStringLiteral("INH-002"),
                     QStringLiteral("Le symbole d'héritage n'a aucune sous-entité (classe fille)."),
                     QStringLiteral("Reliez au moins une entité spécialisée au triangle d'héritage."));
        }
        static const QSet<QString> validInh{QStringLiteral("XT"), QStringLiteral("X"),
                                            QStringLiteral("T"), QStringLiteral("I"), QStringLiteral("E")};
        if (!validInh.contains(g.constraintCode)) {
            addIssue(Severity::Warning, g.node, QStringLiteral("INH-003"),
                     QStringLiteral("Contrainte d'héritage « %1 » inhabituelle.").arg(g.constraintCode),
                     QStringLiteral("Utilisez XT (exclusion + totalité), X (exclusion), T (totalité) ou vide."));
        }
        for (ShapeItem* ch : g.children) childEntities.insert(ch);
    }

    const auto relParents = collectRelativeParents(sc);

    QStringList names;
    QHash<QString, QString> attrOwner;
    for (ShapeItem* s : entities + assocs) {
        const QString n = s->title().trimmed();
        if (n.isEmpty()) {
            addIssue(Severity::Error, s, QStringLiteral("NOM-001"),
                     QStringLiteral("Une forme n'a pas de nom."),
                     QStringLiteral("Renseignez un titre explicite dans l'inspecteur de propriétés."));
            continue;
        }
        if (names.contains(n, Qt::CaseInsensitive)) {
            addIssue(Severity::Error, s, QStringLiteral("NOM-002"),
                     QStringLiteral("Le nom « %1 » est utilisé deux fois.").arg(n),
                     QStringLiteral("Renommez l'une des formes pour garantir l'unicité dans le modèle."));
        }
        names << n;

        if (isSqlReservedWord(safeIdent(n))) {
            addIssue(Severity::Warning, s, QStringLiteral("SQL-001"),
                     QStringLiteral("« %1 » est un mot réservé SQL.").arg(n),
                     QStringLiteral("Préférez un nom français explicite ou un préfixe (ex. « commande_client »)."));
        }

        QSet<QString> localAttrs;
        for (const AttributeDef& a : effectiveAttributes(s)) {
            const QString rawName = a.name.trimmed();
            if (rawName.isEmpty()) continue;
            const QString key = rawName.toLower();
            if (localAttrs.contains(key)) {
                addIssue(Severity::Error, s, QStringLiteral("ATT-001"),
                         QStringLiteral("L'attribut « %1 » est défini deux fois dans « %2 ».").arg(rawName, n),
                         QStringLiteral("Supprimez ou renommez le doublon dans l'éditeur d'attributs."));
            }
            localAttrs.insert(key);

            if (isSqlReservedWord(safeIdent(rawName))) {
                addIssue(Severity::Warning, s, QStringLiteral("SQL-002"),
                         QStringLiteral("L'attribut « %1 » (%2) est un mot réservé SQL.").arg(rawName, n),
                         QStringLiteral("Renommez-le (ex. « date_%1 » ou « %1_valeur »).").arg(safeIdent(n).toLower()));
            }
            if (attrOwner.contains(key) && attrOwner.value(key) != n) {
                addIssue(Severity::Warning, s, QStringLiteral("ATT-002"),
                         QStringLiteral("L'attribut « %1 » apparaît dans « %2 » et « %3 ».")
                             .arg(rawName, attrOwner.value(key), n),
                         QStringLiteral("En Merise, une donnée élémentaire n'est décrite qu'une seule fois (sauf clé étrangère implicite)."));
            } else {
                attrOwner.insert(key, n);
            }
        }
    }

    for (ShapeItem* e : entities) {
        const auto attrs = effectiveAttributes(e);
        bool hasPk = false;
        for (const auto& a : attrs) if (a.primaryKey) hasPk = true;
        const bool isChild = childEntities.contains(e);
        const bool isRel   = relParents.contains(e);
        if (!hasPk && !isChild && !isRel) {
            addIssue(Severity::Error, e, QStringLiteral("ENT-001"),
                     QStringLiteral("L'entité « %1 » n'a pas d'identifiant (clé primaire).").arg(e->title()),
                     QStringLiteral("Cochez la colonne « PK » d'un attribut dans l'inspecteur (ou préfixez la ligne par « # »)."));
        } else if (!hasPk && isChild) {
            addIssue(Severity::Info, e, QStringLiteral("INH-004"),
                     QStringLiteral("Sous-entité « %1 » : hérite de l'identifiant de sa super-entité.").arg(e->title()),
                     QStringLiteral("Lors du passage en MLD/SQL, la clé primaire parente sera reprise comme PK et FK."));
        } else if (hasPk && isRel) {
            addIssue(Severity::Info, e, QStringLiteral("REL-001"),
                     QStringLiteral("Entité faible « %1 » (identifiant relatif) : clé composée avec le parent.").arg(e->title()),
                     QStringLiteral("En MLD/SQL, la PK contiendra la clé du parent + son identifiant local."));
        }
        if (attrs.isEmpty() && !isChild) {
            addIssue(Severity::Warning, e, QStringLiteral("ENT-002"),
                     QStringLiteral("L'entité « %1 » ne contient aucun attribut.").arg(e->title()),
                     QStringLiteral("Ajoutez ses propriétés dans le panneau de droite."));
        }
    }

    for (ShapeItem* a : assocs) {
        QList<LinkItem*> entLinks;
        for (LinkItem* l : a->links) {
            if (!l) continue;
            ShapeItem* o = other(l, a);
            if (!o) continue;
            if (o->kind == Kind::Entity) entLinks << l;
        }
        if (entLinks.size() < 2) {
            addIssue(Severity::Error, a, QStringLiteral("ASS-001"),
                     QStringLiteral("L'association « %1 » doit relier au moins 2 branches d'entités (actuellement %2).")
                         .arg(a->title()).arg(entLinks.size()),
                     QStringLiteral("Pour une association réflexive, reliez deux fois la même entité à l'association."));
        } else {
            // Détecter association réflexive (2 liens vers la même entité)
            QSet<ShapeItem*> distinctEnts;
            for (LinkItem* l : entLinks) distinctEnts.insert(other(l, a));
            if (distinctEnts.size() == 1 && entLinks.size() >= 2) {
                bool hasRoles = false;
                for (LinkItem* l : entLinks) if (!l->role.trimmed().isEmpty()) hasRoles = true;
                if (!hasRoles) {
                    addIssue(Severity::Warning, a, QStringLiteral("ASS-002"),
                             QStringLiteral("Association réflexive « %1 » sans noms de rôles.").arg(a->title()),
                             QStringLiteral("Cliquez sur chaque lien et précisez un rôle (ex. « manager » et « subordonné »)."));
                } else {
                    addIssue(Severity::Info, a, QStringLiteral("ASS-003"),
                             QStringLiteral("Association réflexive détectée : « %1 ».").arg(a->title()),
                             QStringLiteral("Traduite par une clé étrangère auto-référencée ou une table associative."));
                }
            } else if (entLinks.size() >= 3) {
                addIssue(Severity::Info, a, QStringLiteral("ASS-004"),
                         QStringLiteral("Association %1-aire détectée : « %2 ».").arg(entLinks.size()).arg(a->title()),
                         QStringLiteral("Sera transformée en table associative avec clé primaire composée des %1 entités.").arg(entLinks.size()));
            }
        }

        for (LinkItem* l : entLinks) {
            ShapeItem* ent = other(l, a);
            const QString c = cardOf(l, ent);
            if (!isValidCard(c)) {
                addIssue(Severity::Error, a, QStringLiteral("CAR-001"),
                         QStringLiteral("Cardinalité invalide ou manquante « %1 » entre « %2 » et « %3 ».")
                             .arg(c, ent->title(), a->title()),
                         QStringLiteral("Utilisez l'une des formes : 0,1 | 1,1 | 0,N | 1,N."));
            }
            if ((l->relative || l->style == LinkStyle::Relative) && c.trimmed() != QStringLiteral("1,1")) {
                addIssue(Severity::Warning, a, QStringLiteral("REL-002"),
                         QStringLiteral("Un lien d'identifiant relatif doit normalement porter la cardinalité (1,1) côté entité faible « %1 ».")
                             .arg(ent->title()),
                         QStringLiteral("Modifiez la cardinalité en « 1,1 » sur le lien relatif."));
            }
        }
    }

    for (ShapeItem* cif : cifs) {
        int entCount = 0;
        for (LinkItem* l : cif->links) {
            ShapeItem* o = other(l, cif);
            if (o && (o->kind == Kind::Entity || o->kind == Kind::Association)) ++entCount;
        }
        if (entCount < 2) {
            addIssue(Severity::Warning, cif, QStringLiteral("CIF-001"),
                     QStringLiteral("La CIF « %1 » doit relier au moins une association/entité source et une entité cible.").arg(cif->title()),
                     QStringLiteral("Tracez des liens depuis les déterminants vers la CIF, puis une flèche vers l'entité déterminée."));
        }
    }

    for (ShapeItem* cstr : cstrs) {
        const QString code = cstr->constraintCode.trimmed().toUpper();
        static const QSet<QString> known{QStringLiteral("X"), QStringLiteral("T"), QStringLiteral("XT"),
                                         QStringLiteral("I"), QStringLiteral("E"), QStringLiteral("S")};
        if (!known.contains(code)) {
            addIssue(Severity::Info, cstr, QStringLiteral("CST-001"),
                     QStringLiteral("Contrainte personnalisée « %1 ».").arg(code.isEmpty() ? QStringLiteral("(vide)") : code),
                     QStringLiteral("Codes standards Merise 2 : X (exclusion), T (totalité), XT, I (inclusion), E (égalité), S (simultanéité)."));
        }
        if (cstr->links.size() < 2) {
            addIssue(Severity::Warning, cstr, QStringLiteral("CST-002"),
                     QStringLiteral("La contrainte « %1 » doit relier au moins 2 associations.").arg(code),
                     QStringLiteral("Reliez la contrainte aux associations concernées."));
        }
    }

    for (ShapeItem* sy : syncs) {
        int inLinks = 0, outLinks = 0;
        for (LinkItem* l : sy->links) {
            if (!l) continue;
            if (l->b == sy) ++inLinks;
            if (l->a == sy) ++outLinks;
        }
        if (inLinks == 0 || outLinks == 0) {
            addIssue(Severity::Warning, sy, QStringLiteral("MCT-001"),
                     QStringLiteral("Synchronisation « %1 » incomplète (%2 entrée(s), %3 sortie(s)).")
                         .arg(sy->title()).arg(inLinks).arg(outLinks),
                     QStringLiteral("Une synchronisation relie un ou plusieurs événements entrants à une opération sortante."));
        }
    }

    return r;
}

inline Result convert(const DiagramScene* sc, SqlDialect dialect = SqlDialect::MySQL)
{
    Result out;
    out.dictionary = buildDataDictionary(sc);

    struct Col {
        AttributeDef def;
        bool isPk = false;
        bool isFk = false;
        bool forceNotNull = false;
        QString refTable;
        QString refCol;
    };
    struct Table {
        QString name;
        QList<Col> cols;
        QString comment;
        bool hasCol(const QString& colName) const {
            for (const auto& c : cols) {
                if (safeIdent(c.def.name).compare(safeIdent(colName), Qt::CaseInsensitive) == 0) return true;
            }
            return false;
        }
        QStringList pkNames() const {
            QStringList pks;
            for (const auto& c : cols) if (c.isPk) pks << safeIdent(c.def.name);
            return pks;
        }
    };

    QHash<ShapeItem*, Table> tables;
    QList<ShapeItem*> order;

    for (ShapeItem* e : shapesOf(sc, Kind::Entity)) {
        Table t;
        t.name = safeIdent(e->title()).toUpper();
        for (const AttributeDef& a : effectiveAttributes(e)) {
            Col c;
            c.def = a;
            c.isPk = a.primaryKey;
            t.cols << c;
        }
        if (t.cols.isEmpty()) {
            Col pk;
            pk.def.name = QStringLiteral("id_") + safeIdent(e->title()).toLower();
            pk.def.type = QStringLiteral("INT");
            pk.def.primaryKey = true;
            pk.def.notNull = true;
            pk.def.autoIncrement = true;
            pk.isPk = true;
            t.cols << pk;
        }
        tables.insert(e, t);
        order << e;
    }

    // 1. Héritage (stratégie Table-par-sous-classe recommandée en Merise 2)
    const auto inhGroups = collectInheritances(sc);
    for (const auto& g : inhGroups) {
        if (!g.parent || !tables.contains(g.parent)) continue;
        const QString pPk = pkOf(g.parent);
        const QString pType = pkTypeOf(g.parent);
        const QString pName = tables[g.parent].name;
        for (ShapeItem* ch : g.children) {
            if (!tables.contains(ch)) continue;
            Table& ct = tables[ch];
            ct.comment = QStringLiteral("Hérite de %1 (%2)").arg(pName, g.constraintCode);
            // Si la sous-entité n'a pas sa propre PK, reprendre la PK parente comme PK + FK
            const bool hadOwnPk = !ct.pkNames().isEmpty();
            if (!hadOwnPk && !ct.hasCol(pPk)) {
                Col fk;
                fk.def.name = pPk;
                fk.def.type = pType;
                fk.def.primaryKey = true;
                fk.def.notNull = true;
                fk.isPk = true;
                fk.isFk = true;
                fk.forceNotNull = true;
                fk.refTable = pName;
                fk.refCol = pPk;
                ct.cols.prepend(fk);
            } else if (!ct.hasCol(pPk)) {
                Col fk;
                fk.def.name = pPk;
                fk.def.type = pType;
                fk.def.notNull = true;
                fk.def.unique = true;
                fk.isFk = true;
                fk.forceNotNull = true;
                fk.refTable = pName;
                fk.refCol = pPk;
                ct.cols.append(fk);
            }
        }
    }

    // 2. Identifiants relatifs : propager PK parent dans PK enfant
    const auto relParents = collectRelativeParents(sc);
    for (auto it = relParents.constBegin(); it != relParents.constEnd(); ++it) {
        ShapeItem* child = it.key();
        if (!tables.contains(child)) continue;
        Table& ct = tables[child];
        for (ShapeItem* parent : it.value()) {
            if (!tables.contains(parent)) continue;
            const QString pPk = pkOf(parent);
            if (ct.hasCol(pPk)) continue;
            Col fk;
            fk.def.name = pPk;
            fk.def.type = pkTypeOf(parent);
            fk.def.primaryKey = true;
            fk.def.notNull = true;
            fk.isPk = true;
            fk.isFk = true;
            fk.forceNotNull = true;
            fk.refTable = tables[parent].name;
            fk.refCol = pPk;
            ct.cols.prepend(fk);
        }
    }

    QList<Table> extra;

    // 3. Associations : binaires, réflexives, ternaires/n-aires
    for (ShapeItem* a : shapesOf(sc, Kind::Association)) {
        struct Branch {
            ShapeItem* ent = nullptr;
            QString card;
            QString role;
            bool relative = false;
        };
        QList<Branch> branches;
        for (LinkItem* l : a->links) {
            if (!l) continue;
            ShapeItem* o = other(l, a);
            if (!o || o->kind != Kind::Entity || !tables.contains(o)) continue;
            branches << Branch{o, cardOf(l, o), l->role.trimmed(),
                               l->relative || l->style == LinkStyle::Relative};
        }
        if (branches.size() < 2) continue;

        // Ignorer migration FK doublée quand déjà traitée par identifiant relatif binaire sans attribut
        const bool anyRel = [&]{
            for (const auto& b : branches) if (b.relative) return true;
            return false;
        }();
        if (anyRel && branches.size() == 2 && effectiveAttributes(a).isEmpty()) {
            continue;
        }

        const bool isReflexive = (branches.size() == 2 && branches[0].ent == branches[1].ent);
        bool allMany = true;
        for (const auto& b : branches) {
            if (maxCard(b.card) == QStringLiteral("1")) { allMany = false; break; }
        }

        if (branches.size() == 2 && !allMany) {
            // Cas 1-1 ou 1-N (y compris réflexif 0,N / 1,1 !)
            int childIdx = (maxCard(branches[0].card) == QStringLiteral("1")) ? 0 : 1;
            int parentIdx = 1 - childIdx;
            if (maxCard(branches[0].card) == QStringLiteral("1")
                && maxCard(branches[1].card) == QStringLiteral("1")) {
                if (minCard(branches[0].card) == QStringLiteral("0")) {
                    childIdx = 0; parentIdx = 1;
                }
            }
            ShapeItem* child = branches[childIdx].ent;
            ShapeItem* parent = branches[parentIdx].ent;
            Table& ct = tables[child];
            QString fkName = pkOf(parent);
            if (isReflexive) {
                const QString roleTag = safeIdent(
                    !branches[parentIdx].role.isEmpty() ? branches[parentIdx].role
                    : (!branches[childIdx].role.isEmpty() ? branches[childIdx].role : QStringLiteral("parent"))
                ).toLower();
                fkName = pkOf(parent) + QStringLiteral("_") + roleTag;
            }
            if (!ct.hasCol(fkName)) {
                Col fk;
                fk.def.name = fkName;
                fk.def.type = pkTypeOf(parent);
                fk.def.notNull = (!isReflexive && minCard(branches[childIdx].card) == QStringLiteral("1"));
                fk.isFk = true;
                fk.forceNotNull = fk.def.notNull;
                fk.refTable = tables[parent].name;
                fk.refCol = pkOf(parent);
                ct.cols << fk;
            }
            for (const AttributeDef& ad : effectiveAttributes(a)) {
                if (!ct.hasCol(ad.name)) {
                    Col c;
                    c.def = ad;
                    c.isPk = false;
                    ct.cols << c;
                }
            }
        } else {
            // Table associative : N-N binaire, réflexif N-N, ou association ternaire / n-aire !
            Table t;
            t.name = safeIdent(a->title()).toUpper();
            QHash<QString, int> colCounts;
            for (int i = 0; i < branches.size(); ++i) {
                const auto& b = branches[i];
                QString fkName = pkOf(b.ent);
                if (isReflexive) {
                    const QString r = safeIdent(!b.role.isEmpty() ? b.role : QString::number(i + 1)).toLower();
                    fkName = pkOf(b.ent) + QStringLiteral("_") + r;
                } else if (colCounts.contains(fkName.toLower())) {
                    fkName += QStringLiteral("_") + QString::number(i + 1);
                }
                colCounts[fkName.toLower()] += 1;

                Col fk;
                fk.def.name = fkName;
                fk.def.type = pkTypeOf(b.ent);
                fk.def.primaryKey = true;
                fk.def.notNull = true;
                fk.isPk = true;
                fk.isFk = true;
                fk.forceNotNull = true;
                fk.refTable = tables[b.ent].name;
                fk.refCol = pkOf(b.ent);
                t.cols << fk;
            }
            for (const AttributeDef& ad : effectiveAttributes(a)) {
                if (!t.hasCol(ad.name)) {
                    Col c;
                    c.def = ad;
                    c.isPk = false;
                    t.cols << c;
                }
            }
            extra << t;
        }
    }

    QList<Table> all;
    for (ShapeItem* e : order) all << tables[e];
    all << extra;

    // --- MLD textuel ---
    QString mld;
    mld += QStringLiteral("MODÈLE LOGIQUE DE DONNÉES (MLD — Merise 2)\n");
    mld += QStringLiteral("Légende : # = clé primaire, * = clé étrangère (référence)\n\n");
    for (const Table& t : all) {
        QStringList fields;
        for (const Col& c : t.cols) {
            QString f;
            if (c.isPk) f += '#';
            if (c.isFk) f += '*';
            f += safeIdent(c.def.name);
            fields << f;
        }
        mld += t.name + QStringLiteral(" (") + fields.join(QStringLiteral(", ")) + QStringLiteral(")");
        if (!t.comment.isEmpty()) mld += QStringLiteral("   -- ") + t.comment;
        mld += '\n';
    }
    out.mld = mld;

    // --- DDL SQL multi-SGBD ---
    QString sql;
    sql += QStringLiteral("-- Script SQL généré par Merise Studio (%1)\n").arg(sqlDialectName(dialect));
    if (dialect == SqlDialect::SQLite) {
        sql += QStringLiteral("PRAGMA foreign_keys = ON;\n");
    }
    sql += QStringLiteral("\n");

    QStringList deferredFks;
    for (const Table& t : all) {
        if (!t.comment.isEmpty()) {
            sql += QStringLiteral("-- ") + t.comment + QStringLiteral("\n");
        }
        const QStringList pks = t.pkNames();
        const bool singlePk = (pks.size() == 1);
        bool sqliteInlinePk = false;
        if (dialect == SqlDialect::SQLite && singlePk) {
            for (const Col& c : t.cols) {
                if (c.isPk && c.def.autoIncrement) sqliteInlinePk = true;
            }
        }

        sql += QStringLiteral("CREATE TABLE ") + t.name + QStringLiteral(" (\n");
        QStringList lines;
        for (const Col& c : t.cols) {
            AttributeDef eff = c.def;
            eff.primaryKey = c.isPk;
            if (c.isFk && c.isPk) eff.autoIncrement = false; // FK héritée/composée jamais auto_increment
            lines << QStringLiteral("    ") + columnSqlDef(eff, dialect, singlePk && !c.isFk, c.forceNotNull);
        }
        if (!pks.isEmpty() && !sqliteInlinePk) {
            lines << QStringLiteral("    PRIMARY KEY (") + pks.join(QStringLiteral(", ")) + QStringLiteral(")");
        }
        for (const Col& c : t.cols) {
            if (c.isFk) {
                if (dialect == SqlDialect::SQLite) {
                    lines << QStringLiteral("    FOREIGN KEY (") + safeIdent(c.def.name)
                        + QStringLiteral(") REFERENCES ") + c.refTable
                        + QStringLiteral("(") + c.refCol + QStringLiteral(")");
                } else {
                    const QString fkIdent = QStringLiteral("fk_") + t.name.toLower() + QStringLiteral("_") + safeIdent(c.def.name).toLower();
                    deferredFks << QStringLiteral("ALTER TABLE ") + t.name
                        + QStringLiteral(" ADD CONSTRAINT ") + fkIdent
                        + QStringLiteral(" FOREIGN KEY (") + safeIdent(c.def.name)
                        + QStringLiteral(") REFERENCES ") + c.refTable
                        + QStringLiteral("(") + c.refCol + QStringLiteral(");");
                }
            }
        }
        sql += lines.join(QStringLiteral(",\n")) + QStringLiteral("\n);\n\n");
    }
    if (!deferredFks.isEmpty()) {
        sql += deferredFks.join(QStringLiteral("\n")) + QStringLiteral("\n");
    }
    out.sql = sql;
    return out;
}

inline void loadExample(DiagramScene* sc)
{
    if (!sc) return;
    const QJsonObject before = sc->toJson();
    sc->wipe();
    auto* cli = sc->addShapeAt(Kind::Entity, QPointF(140, 200),
        QStringLiteral("CLIENT\n#id_client : INT\nnom : VARCHAR(80)\nemail : VARCHAR(120)"));
    auto* pas = sc->addShapeAt(Kind::Association, QPointF(400, 220), QStringLiteral("PASSER"));
    auto* cmd = sc->addShapeAt(Kind::Entity, QPointF(620, 200),
        QStringLiteral("COMMANDE\n#id_commande : INT\ndate_cmd : DATE"));
    auto* con = sc->addShapeAt(Kind::Association, QPointF(610, 420),
        QStringLiteral("CONTENIR\nquantite : INT"));
    auto* pro = sc->addShapeAt(Kind::Entity, QPointF(340, 410),
        QStringLiteral("PRODUIT\n#id_produit : INT\nlibelle : VARCHAR(100)\nprix : DECIMAL(8,2)"));

    cli->syncAttributesFromText();
    cmd->syncAttributesFromText();
    con->syncAttributesFromText();
    pro->syncAttributesFromText();

    sc->addLink(cli, pas, false, QStringLiteral("0,N"), QString());
    sc->addLink(cmd, pas, false, QStringLiteral("1,1"), QString());
    sc->addLink(cmd, con, false, QStringLiteral("1,N"), QString());
    sc->addLink(pro, con, false, QStringLiteral("0,N"), QString());
    sc->commit(QStringLiteral("Charger l'exemple"), before);
}

// Exemple Merise 2 complet : héritage XT, association réflexive, ternaire, identifiant relatif, CIF.
inline void loadCompleteExample(DiagramScene* sc)
{
    if (!sc) return;
    const QJsonObject before = sc->toJson();
    sc->wipe();

    // Héritage : PERSONNE -> CLIENT / EMPLOYE
    auto* pers = sc->addShapeAt(Kind::Entity, QPointF(260, 40),
        QStringLiteral("PERSONNE\n#id_personne : INT\nnom : VARCHAR(80)\nemail : VARCHAR(120)"));
    auto* inh = sc->addShapeAt(Kind::Inheritance, QPointF(315, 190), QStringLiteral("XT"));
    auto* cli = sc->addShapeAt(Kind::Entity, QPointF(60, 290),
        QStringLiteral("CLIENT\nremise : DECIMAL(4,2)"));
    auto* emp = sc->addShapeAt(Kind::Entity, QPointF(420, 290),
        QStringLiteral("EMPLOYE\nposte : VARCHAR(60)"));

    // Association réflexive : EMPLOYE encadre EMPLOYE
    auto* enc = sc->addShapeAt(Kind::Association, QPointF(720, 290), QStringLiteral("ENCADRER"));

    // Commande + Identifiant relatif (LIGNE)
    auto* pas = sc->addShapeAt(Kind::Association, QPointF(100, 460), QStringLiteral("PASSER"));
    auto* cmd = sc->addShapeAt(Kind::Entity, QPointF(310, 460),
        QStringLiteral("COMMANDE\n#id_commande : INT\ndate_cmd : DATE"));
    auto* app = sc->addShapeAt(Kind::Association, QPointF(540, 460), QStringLiteral("COMPRENDRE"));
    auto* lig = sc->addShapeAt(Kind::Entity, QPointF(760, 460),
        QStringLiteral("LIGNE\n#num_ligne : INT\nquantite : INT"));

    // Association ternaire : LIVRER (COMMANDE, PRODUIT, ENTREPOT)
    auto* liv = sc->addShapeAt(Kind::Association, QPointF(320, 640),
        QStringLiteral("LIVRER\ndate_liv : DATE\nqte_livree : INT"));
    auto* pro = sc->addShapeAt(Kind::Entity, QPointF(60, 660),
        QStringLiteral("PRODUIT\n#id_produit : INT\nlibelle : VARCHAR(100)\nprix : DECIMAL(8,2)"));
    auto* ent = sc->addShapeAt(Kind::Entity, QPointF(580, 660),
        QStringLiteral("ENTREPOT\n#id_entrepot : INT\nville : VARCHAR(80)"));

    for (auto* s : {pers, cli, emp, cmd, lig, liv, pro, ent}) {
        s->syncAttributesFromText();
        if (!s->attributes.isEmpty() && s->attributes[0].primaryKey) {
            s->attributes[0].autoIncrement = true;
            s->attributes[0].notNull = true;
        }
    }
    inh->setConstraintCode(QStringLiteral("XT"));

    // Liens héritage
    auto* lp = sc->addLink(pers, inh, true);
    lp->style = LinkStyle::Inheritance;
    auto* lc = sc->addLink(inh, cli, false);
    lc->style = LinkStyle::Standard;
    auto* le = sc->addLink(inh, emp, false);
    le->style = LinkStyle::Standard;

    // Liens réflexifs avec rôles
    auto* r1 = sc->addLink(emp, enc, false, QStringLiteral("0,N"), QString());
    r1->role = QStringLiteral("manager");
    auto* r2 = sc->addLink(emp, enc, false, QStringLiteral("0,1"), QString());
    r2->role = QStringLiteral("subordonné");

    // Liens commande & identifiant relatif
    sc->addLink(cli, pas, false, QStringLiteral("0,N"), QString());
    sc->addLink(cmd, pas, false, QStringLiteral("1,1"), QString());
    sc->addLink(cmd, app, false, QStringLiteral("1,N"), QString());
    auto* relLink = sc->addLink(lig, app, false, QStringLiteral("1,1"), QString());
    relLink->relative = true;
    relLink->style = LinkStyle::Relative;

    // Liens ternaires
    sc->addLink(cmd, liv, false, QStringLiteral("0,N"), QString());
    sc->addLink(pro, liv, false, QStringLiteral("0,N"), QString());
    sc->addLink(ent, liv, false, QStringLiteral("0,N"), QString());

    sc->commit(QStringLiteral("Charger l'exemple Merise 2 complet"), before);
}

// ------------------------------------------------ Rétro-ingénierie SQL -> Schéma
inline sqlp::ParseResult importSqlToScene(DiagramScene* sc, const QString& sqlText, bool asMcd)
{
    const sqlp::ParseResult parsed = sqlp::parseSqlDdl(sqlText.toStdString());
    if (!sc || parsed.tables.empty() || parsed.hasErrors()) return parsed;

    const QJsonObject before = sc->toJson();
    sc->wipe();

    QHash<QString, ShapeItem*> tableShapes;
    auto keyOf = [](const std::string& n) { return QString::fromStdString(n).toLower(); };

    // 1. Créer les formes (Tables en MPD, Entités ou Associations en MCD)
    for (size_t i = 0; i < parsed.tables.size(); ++i) {
        const sqlp::Table& t = parsed.tables[i];
        const bool isAssoc = asMcd && t.isAssociativeTable();
        const Kind kind = !asMcd ? Kind::Table : (isAssoc ? Kind::Association : Kind::Entity);
        const QString title = QString::fromStdString(t.name);

        QList<AttributeDef> attrs;
        for (const auto& c : t.columns) {
            // En mode MCD, masquer les colonnes FK pures (elles deviennent des liens)
            if (asMcd && c.isFk) continue;
            AttributeDef ad;
            ad.name = QString::fromStdString(c.name);
            ad.type = QString::fromStdString(c.type);
            ad.primaryKey = c.primaryKey;
            ad.notNull = c.notNull;
            ad.unique = c.unique;
            ad.autoIncrement = c.autoIncrement;
            ad.defaultValue = QString::fromStdString(c.defaultValue);
            attrs.append(ad);
        }

        const QPointF initialPos(double(i % 4) * 260.0 - 300.0, double(i / 4) * 180.0 - 150.0);
        ShapeItem* s = sc->addShapeAt(kind, initialPos, title);
        s->attributes = attrs;
        s->syncTextFromAttributes(title);
        s->autoSize();
        tableShapes.insert(keyOf(t.name), s);
    }

    // 2. Créer les liens / associations à partir des clés étrangères
    QSet<QString> usedAssocNames;
    for (const sqlp::Table& t : parsed.tables) {
        ShapeItem* src = tableShapes.value(keyOf(t.name), nullptr);
        if (!src) continue;
        const bool isAssoc = asMcd && t.isAssociativeTable();

        for (const sqlp::ForeignKey& fk : t.foreignKeys) {
            ShapeItem* target = tableShapes.value(keyOf(fk.refTable), nullptr);
            if (!target) continue;

            if (!asMcd) {
                auto* l = sc->addLink(src, target, true);
                l->style = LinkStyle::Arrow;
                if (!fk.columns.empty()) l->role = QString::fromStdString(fk.columns[0]);
            } else if (isAssoc) {
                sc->addLink(target, src, false, QStringLiteral("0,N"), QString());
            } else {
                // Créer une association binaire entre l'entité enfant et l'entité parente
                const bool isRequired = !fk.columns.empty() && t.findColumn(fk.columns[0])
                                        && t.findColumn(fk.columns[0])->notNull;
                QString baseName = QStringLiteral("LIER_") + QString::fromStdString(fk.refTable).toUpper();
                QString assocName = baseName;
                int suffix = 2;
                while (usedAssocNames.contains(assocName.toLower())) {
                    assocName = baseName + QLatin1Char('_') + QString::number(suffix++);
                }
                usedAssocNames.insert(assocName.toLower());
                const QPointF mid((src->x() + target->x()) * 0.5, (src->y() + target->y()) * 0.5);
                ShapeItem* asc = sc->addShapeAt(Kind::Association, mid, assocName);
                asc->autoSize();

                auto* lChild = sc->addLink(src, asc, false, isRequired ? QStringLiteral("1,1") : QStringLiteral("0,1"), QString());
                if (src == target) lChild->role = QStringLiteral("enfant");
                auto* lParent = sc->addLink(target, asc, false, QStringLiteral("0,N"), QString());
                if (src == target) lParent->role = QStringLiteral("parent");
            }
        }
    }

    // 3. Auto-agencer proprement (un seul état Undo)
    const QList<ShapeItem*> all = sc->allShapes();
    if (all.size() >= 2) {
        std::vector<layout::Node> nodes;
        nodes.reserve(size_t(all.size()));
        QHash<ShapeItem*, size_t> idxMap;
        for (int i = 0; i < all.size(); ++i) {
            idxMap.insert(all[i], size_t(i));
            nodes.push_back(layout::Node{all[i]->x(), all[i]->y(), all[i]->size.width(), all[i]->size.height(), 0});
        }
        std::vector<layout::Edge> edges;
        for (LinkItem* l : sc->allLinks()) {
            if (l && idxMap.contains(l->a) && idxMap.contains(l->b) && l->a != l->b) {
                edges.push_back(layout::Edge{idxMap[l->a], idxMap[l->b], !asMcd});
            }
        }
        layout::Options opts;
        opts.spacingX = 80.0;
        opts.spacingY = 70.0;
        const auto placed = layout::computeAutoLayout(nodes, edges, opts);
        const bool oldSnap = snapSuspended();
        snapSuspended() = true;
        for (int i = 0; i < all.size(); ++i) {
            all[i]->setPos(qRound(placed[size_t(i)].x / 10.0) * 10.0,
                           qRound(placed[size_t(i)].y / 10.0) * 10.0);
        }
        snapSuspended() = oldSnap;
    }

    sc->commit(asMcd ? QStringLiteral("Importer SQL → MCD") : QStringLiteral("Importer SQL → MPD"), before);
    return parsed;
}

} // namespace merise
