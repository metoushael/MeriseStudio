#pragma once
// Analyseur SQL DDL (C++17 pur, sans Qt) pour la rétro-ingénierie SQL -> schéma.
// Prend en charge MySQL, PostgreSQL et SQLite :
//   - CREATE TABLE [IF NOT EXISTS] [schema.]nom (...)
//   - ALTER TABLE [schema.]nom ADD [CONSTRAINT ...] FOREIGN KEY (...) REFERENCES ...
//   - PRIMARY KEY (inline ou composée), FOREIGN KEY (inline ou table), UNIQUE,
//     NOT NULL, DEFAULT, AUTO_INCREMENT / AUTOINCREMENT / SERIAL / BIGSERIAL
//   - Commentaires -- et /* ... */, identifiants quotés (`...`, "...", [...])
//   - Diagnostics pédagogiques en français avec numéro de ligne et suggestion.

#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace merise::sqlp {

enum class DiagSeverity {
    Error = 0,
    Warning = 1,
    Info = 2
};

struct Diagnostic {
    DiagSeverity severity = DiagSeverity::Error;
    int line = 1;
    std::string message;
    std::string suggestion;
};

struct Column {
    std::string name;
    std::string type;
    bool primaryKey = false;
    bool notNull = false;
    bool unique = false;
    bool autoIncrement = false;
    std::string defaultValue;
    bool isFk = false;
    std::string refTable;
    std::string refCol;
};

struct ForeignKey {
    std::string name;
    std::vector<std::string> columns;
    std::string refTable;
    std::vector<std::string> refColumns;
    int line = 1;
};

struct Table {
    std::string name;
    std::vector<Column> columns;
    std::vector<ForeignKey> foreignKeys;
    int line = 1;

    Column* findColumn(const std::string& colName) {
        std::string key = colName;
        std::transform(key.begin(), key.end(), key.begin(),
                       [](unsigned char c) { return char(std::tolower(c)); });
        for (auto& c : columns) {
            std::string ck = c.name;
            std::transform(ck.begin(), ck.end(), ck.begin(),
                           [](unsigned char ch) { return char(std::tolower(ch)); });
            if (ck == key) return &c;
        }
        return nullptr;
    }

    const Column* findColumn(const std::string& colName) const {
        return const_cast<Table*>(this)->findColumn(colName);
    }

    bool isAssociativeTable() const {
        if (columns.empty()) return false;
        int pkCount = 0;
        int pkFkCount = 0;
        std::set<std::string> refTables;
        for (const auto& c : columns) {
            if (c.primaryKey) {
                ++pkCount;
                if (c.isFk) {
                    ++pkFkCount;
                    std::string rt = c.refTable;
                    std::transform(rt.begin(), rt.end(), rt.begin(),
                                   [](unsigned char ch) { return char(std::tolower(ch)); });
                    refTables.insert(rt);
                }
            }
        }
        return pkCount >= 2 && pkFkCount == pkCount && refTables.size() >= 1;
    }
};

struct ParseResult {
    std::vector<Table> tables;
    std::vector<Diagnostic> diagnostics;

    bool hasErrors() const {
        for (const auto& d : diagnostics) {
            if (d.severity == DiagSeverity::Error) return true;
        }
        return false;
    }

    const Table* findTable(const std::string& name) const {
        std::string key = name;
        std::transform(key.begin(), key.end(), key.begin(),
                       [](unsigned char c) { return char(std::tolower(c)); });
        for (const auto& t : tables) {
            std::string tk = t.name;
            std::transform(tk.begin(), tk.end(), tk.begin(),
                           [](unsigned char c) { return char(std::tolower(c)); });
            if (tk == key) return &t;
        }
        return nullptr;
    }

    Table* findTable(const std::string& name) {
        return const_cast<Table*>(static_cast<const ParseResult*>(this)->findTable(name));
    }
};

namespace detail {

inline std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return char(std::tolower(c)); });
    return s;
}

inline std::string toUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return char(std::toupper(c)); });
    return s;
}

inline std::string trim(const std::string& s) {
    size_t a = 0;
    while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    size_t b = s.size();
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

inline std::string unquoteIdent(std::string s) {
    s = trim(s);
    if (s.size() >= 2) {
        const char f = s.front();
        const char b = s.back();
        if ((f == '`' && b == '`') || (f == '"' && b == '"') || (f == '[' && b == ']')) {
            s = s.substr(1, s.size() - 2);
        }
    }
    // Strip optional schema prefix (public.users -> users)
    const size_t dot = s.rfind('.');
    if (dot != std::string::npos) {
        s = s.substr(dot + 1);
        return unquoteIdent(s);
    }
    return trim(s);
}

struct Token {
    enum Kind { Word, StringLit, Symbol, End };
    Kind kind = End;
    std::string text;
    std::string upper;
    int line = 1;
    bool quoted = false;
};

inline std::vector<Token> tokenize(const std::string& sql, std::vector<Diagnostic>& diags) {
    std::vector<Token> out;
    int line = 1;
    const size_t n = sql.size();
    size_t i = 0;
    while (i < n) {
        const char c = sql[i];
        if (c == '\n') { ++line; ++i; continue; }
        if (std::isspace(static_cast<unsigned char>(c))) { ++i; continue; }
        // Line comment --
        if (c == '-' && i + 1 < n && sql[i + 1] == '-') {
            while (i < n && sql[i] != '\n') ++i;
            continue;
        }
        // Line comment # (MySQL)
        if (c == '#') {
            while (i < n && sql[i] != '\n') ++i;
            continue;
        }
        // Block comment /* ... */
        if (c == '/' && i + 1 < n && sql[i + 1] == '*') {
            const int startLine = line;
            i += 2;
            bool closed = false;
            while (i + 1 < n) {
                if (sql[i] == '\n') ++line;
                if (sql[i] == '*' && sql[i + 1] == '/') { i += 2; closed = true; break; }
                ++i;
            }
            if (!closed) {
                diags.push_back({DiagSeverity::Error, startLine,
                                 "Commentaire bloc /* ... non fermé.",
                                 "Ajoutez */ pour fermer le commentaire."});
                break;
            }
            continue;
        }
        // Single-quoted string literal
        if (c == '\'') {
            const int startLine = line;
            std::string val;
            val.push_back(c);
            ++i;
            bool closed = false;
            while (i < n) {
                if (sql[i] == '\n') ++line;
                val.push_back(sql[i]);
                if (sql[i] == '\'') {
                    if (i + 1 < n && sql[i + 1] == '\'') {
                        val.push_back('\'');
                        i += 2;
                        continue;
                    }
                    ++i;
                    closed = true;
                    break;
                }
                ++i;
            }
            if (!closed) {
                diags.push_back({DiagSeverity::Error, startLine,
                                 "Chaîne de caractères non fermée (guillemet simple manquant).",
                                 "Fermez la valeur littérale avec un apostrophe « ' »."});
            }
            out.push_back({Token::StringLit, val, val, startLine, false});
            continue;
        }
        // Quoted identifier: `...`, "...", [...]
        if (c == '`' || c == '"' || c == '[') {
            const int startLine = line;
            const char closeCh = (c == '[') ? ']' : c;
            std::string val;
            ++i;
            bool closed = false;
            while (i < n) {
                if (sql[i] == '\n') ++line;
                if (sql[i] == closeCh) { ++i; closed = true; break; }
                val.push_back(sql[i++]);
            }
            if (!closed) {
                diags.push_back({DiagSeverity::Error, startLine,
                                 "Identifiant délimité non fermé.",
                                 "Vérifiez les guillemets autour du nom de table ou de colonne."});
            }
            out.push_back({Token::Word, val, toUpper(val), startLine, true});
            continue;
        }
        // Symbols
        if (c == '(' || c == ')' || c == ',' || c == ';' || c == '.' || c == '=') {
            out.push_back({Token::Symbol, std::string(1, c), std::string(1, c), line, false});
            ++i;
            continue;
        }
        // Word / number
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '$') {
            const int startLine = line;
            std::string val;
            while (i < n && (std::isalnum(static_cast<unsigned char>(sql[i]))
                             || sql[i] == '_' || sql[i] == '$')) {
                val.push_back(sql[i++]);
            }
            out.push_back({Token::Word, val, toUpper(val), startLine, false});
            continue;
        }
        // Other single char (e.g. -, +, <, >, :, *)
        out.push_back({Token::Symbol, std::string(1, c), std::string(1, c), line, false});
        ++i;
    }
    out.push_back({Token::End, "", "", line, false});
    return out;
}

class Cursor {
public:
    explicit Cursor(const std::vector<Token>& t) : m_toks(t) {}
    const Token& peek(size_t offset = 0) const {
        const size_t idx = m_pos + offset;
        return idx < m_toks.size() ? m_toks[idx] : m_toks.back();
    }
    const Token& next() {
        const Token& t = peek();
        if (m_pos + 1 < m_toks.size()) ++m_pos;
        return t;
    }
    bool atEnd() const { return peek().kind == Token::End; }
    bool isSym(const char* s) const { return peek().kind == Token::Symbol && peek().text == s; }
    bool isKw(const char* kw) const { return peek().kind == Token::Word && !peek().quoted && peek().upper == kw; }
    bool matchSym(const char* s) { if (isSym(s)) { next(); return true; } return false; }
    bool matchKw(const char* kw) { if (isKw(kw)) { next(); return true; } return false; }

    std::string readIdent() {
        std::string part = peek().text;
        next();
        while (isSym(".")) {
            next();
            if (peek().kind == Token::Word) {
                part = peek().text; // take rightmost part (strip schema prefix)
                next();
            }
        }
        return part;
    }

    std::vector<std::string> readParenIdentList(std::vector<Diagnostic>& diags, const std::string& ctx) {
        std::vector<std::string> cols;
        if (!matchSym("(")) {
            diags.push_back({DiagSeverity::Error, peek().line,
                             "Parenthèse ouvrante « ( » attendue dans " + ctx + ".",
                             "Utilisez la forme : (col1, col2)."});
            return cols;
        }
        while (!atEnd() && !isSym(")")) {
            if (peek().kind == Token::Word) {
                cols.push_back(unquoteIdent(readIdent()));
            } else {
                next();
                continue;
            }
            if (!matchSym(",")) break;
        }
        if (!matchSym(")")) {
            diags.push_back({DiagSeverity::Error, peek().line,
                             "Parenthèse fermante « ) » manquante dans " + ctx + ".",
                             "Fermez la liste des colonnes avec « ) »."});
        }
        return cols;
    }

    void skipBalancedParens() {
        if (!matchSym("(")) return;
        int depth = 1;
        while (!atEnd() && depth > 0) {
            if (isSym("(")) ++depth;
            else if (isSym(")")) --depth;
            next();
        }
    }

    void skipToStatementEnd() {
        while (!atEnd()) {
            if (matchSym(";")) break;
            next();
        }
    }

private:
    const std::vector<Token>& m_toks;
    size_t m_pos = 0;
};

inline void applyForeignKeyToColumns(Table& tbl, const ForeignKey& fk) {
    for (size_t i = 0; i < fk.columns.size(); ++i) {
        if (Column* col = tbl.findColumn(fk.columns[i])) {
            col->isFk = true;
            col->refTable = fk.refTable;
            col->refCol = (i < fk.refColumns.size()) ? fk.refColumns[i]
                        : (!fk.refColumns.empty() ? fk.refColumns[0] : "");
        }
    }
}

inline void parseCreateTable(Cursor& cur, ParseResult& res) {
    const int startLine = cur.peek().line;
    // Consume optional IF NOT EXISTS
    if (cur.matchKw("IF")) {
        cur.matchKw("NOT");
        cur.matchKw("EXISTS");
    }
    if (cur.peek().kind != Token::Word) {
        res.diagnostics.push_back({DiagSeverity::Error, cur.peek().line,
                                   "Nom de table manquant après CREATE TABLE.",
                                   "Exemple : CREATE TABLE CLIENT (id_client INT PRIMARY KEY);"});
        cur.skipToStatementEnd();
        return;
    }

    Table tbl;
    tbl.name = unquoteIdent(cur.readIdent());
    tbl.line = startLine;

    if (!cur.matchSym("(")) {
        res.diagnostics.push_back({DiagSeverity::Error, cur.peek().line,
                                   "Parenthèse ouvrante « ( » attendue après CREATE TABLE " + tbl.name + ".",
                                   "Encadrez la définition des colonnes entre parenthèses (...)."});
        cur.skipToStatementEnd();
        return;
    }

    std::vector<std::string> tablePkCols;

    while (!cur.atEnd() && !cur.isSym(")")) {
        // Optional CONSTRAINT <name>
        std::string constraintName;
        if (cur.matchKw("CONSTRAINT")) {
            if (cur.peek().kind == Token::Word) {
                constraintName = unquoteIdent(cur.readIdent());
            }
        }

        // Table-level PRIMARY KEY (...)
        if (cur.isKw("PRIMARY")) {
            cur.next();
            cur.matchKw("KEY");
            auto cols = cur.readParenIdentList(res.diagnostics, "PRIMARY KEY de " + tbl.name);
            for (const auto& c : cols) tablePkCols.push_back(c);
            cur.matchSym(",");
            continue;
        }

        // Table-level FOREIGN KEY (...) REFERENCES table (...)
        if (cur.isKw("FOREIGN")) {
            const int fkLine = cur.peek().line;
            cur.next();
            cur.matchKw("KEY");
            ForeignKey fk;
            fk.name = constraintName;
            fk.line = fkLine;
            fk.columns = cur.readParenIdentList(res.diagnostics, "FOREIGN KEY de " + tbl.name);
            if (!cur.matchKw("REFERENCES")) {
                res.diagnostics.push_back({DiagSeverity::Error, cur.peek().line,
                                           "Mot-clé REFERENCES manquant dans FOREIGN KEY de " + tbl.name + ".",
                                           "Utilisez : FOREIGN KEY (col) REFERENCES TABLE_CIBLE(id)."});
            } else if (cur.peek().kind == Token::Word) {
                fk.refTable = unquoteIdent(cur.readIdent());
                if (cur.isSym("(")) {
                    fk.refColumns = cur.readParenIdentList(res.diagnostics, "REFERENCES " + fk.refTable);
                }
            }
            tbl.foreignKeys.push_back(fk);
            // Skip trailing ON DELETE / ON UPDATE / DEFERRABLE until ',' or ')'
            int depth = 0;
            while (!cur.atEnd()) {
                if (cur.isSym("(")) ++depth;
                else if (cur.isSym(")")) { if (depth == 0) break; --depth; }
                else if (cur.isSym(",") && depth == 0) { cur.next(); break; }
                cur.next();
            }
            continue;
        }

        // Table-level UNIQUE [KEY|INDEX] [name] (...)
        if (cur.isKw("UNIQUE")) {
            cur.next();
            if (cur.matchKw("KEY") || cur.matchKw("INDEX")) {
                if (cur.peek().kind == Token::Word && !cur.isSym("(")) cur.next();
            } else if (cur.peek().kind == Token::Word && !cur.isSym("(")) {
                cur.next();
            }
            if (cur.isSym("(")) {
                auto cols = cur.readParenIdentList(res.diagnostics, "UNIQUE de " + tbl.name);
                if (cols.size() == 1) {
                    if (Column* col = tbl.findColumn(cols[0])) col->unique = true;
                }
            }
            cur.matchSym(",");
            continue;
        }

        // Table-level CHECK / INDEX / KEY / FULLTEXT / SPATIAL
        if (cur.isKw("CHECK") || cur.isKw("INDEX") || cur.isKw("KEY")
            || cur.isKw("FULLTEXT") || cur.isKw("SPATIAL")) {
            int depth = 0;
            while (!cur.atEnd()) {
                if (cur.isSym("(")) ++depth;
                else if (cur.isSym(")")) { if (depth == 0) break; --depth; }
                else if (cur.isSym(",") && depth == 0) { cur.next(); break; }
                cur.next();
            }
            continue;
        }

        // Otherwise: column definition
        if (cur.peek().kind != Token::Word) {
            cur.next();
            continue;
        }

        Column col;
        col.name = unquoteIdent(cur.readIdent());
        const int colLine = cur.peek().line;

        // Read type (e.g. VARCHAR(100), DECIMAL(10, 2), DOUBLE PRECISION, INT UNSIGNED)
        std::string typeStr;
        if (cur.peek().kind == Token::Word && !cur.isKw("NOT") && !cur.isKw("NULL")
            && !cur.isKw("PRIMARY") && !cur.isKw("UNIQUE") && !cur.isKw("DEFAULT")
            && !cur.isKw("REFERENCES") && !cur.isKw("AUTO_INCREMENT")
            && !cur.isKw("AUTOINCREMENT") && !cur.isKw("CHECK")) {
            typeStr = cur.peek().upper;
            cur.next();
            if (cur.isSym("(")) {
                typeStr += "(";
                cur.next();
                while (!cur.atEnd() && !cur.isSym(")")) {
                    typeStr += cur.peek().text;
                    cur.next();
                }
                if (cur.matchSym(")")) typeStr += ")";
            } else if (typeStr == "DOUBLE" && cur.isKw("PRECISION")) {
                typeStr += " PRECISION"; cur.next();
            } else if (typeStr == "CHARACTER" && cur.isKw("VARYING")) {
                typeStr = "VARCHAR"; cur.next();
                if (cur.isSym("(")) {
                    typeStr += "("; cur.next();
                    while (!cur.atEnd() && !cur.isSym(")")) { typeStr += cur.peek().text; cur.next(); }
                    if (cur.matchSym(")")) typeStr += ")";
                }
            }
        }
        col.type = typeStr.empty() ? "VARCHAR(100)" : typeStr;

        if (col.type == "SERIAL" || col.type == "BIGSERIAL" || col.type == "SMALLSERIAL") {
            col.autoIncrement = true;
            col.notNull = true;
        }

        // Column modifiers until ',' or ')' at depth 0
        int depth = 0;
        while (!cur.atEnd()) {
            if (depth == 0 && cur.isSym(")")) break;
            if (depth == 0 && cur.isSym(",")) { cur.next(); break; }

            if (cur.isKw("PRIMARY")) {
                cur.next(); cur.matchKw("KEY");
                col.primaryKey = true;
                col.notNull = true;
                continue;
            }
            if (cur.isKw("NOT")) {
                cur.next();
                if (cur.matchKw("NULL")) col.notNull = true;
                continue;
            }
            if (cur.isKw("UNIQUE")) {
                cur.next();
                col.unique = true;
                continue;
            }
            if (cur.isKw("AUTO_INCREMENT") || cur.isKw("AUTOINCREMENT")) {
                cur.next();
                col.autoIncrement = true;
                continue;
            }
            if (cur.isKw("DEFAULT")) {
                cur.next();
                std::string def;
                if (cur.peek().kind == Token::StringLit) {
                    def = cur.peek().text;
                    cur.next();
                    // Strip surrounding single quotes for cleaner AttributeDef display
                    if (def.size() >= 2 && def.front() == '\'' && def.back() == '\'') {
                        def = def.substr(1, def.size() - 2);
                    }
                } else {
                    while (!cur.atEnd() && depth == 0 && !cur.isSym(",") && !cur.isSym(")")
                           && !cur.isKw("NOT") && !cur.isKw("NULL") && !cur.isKw("UNIQUE")
                           && !cur.isKw("PRIMARY") && !cur.isKw("REFERENCES")
                           && !cur.isKw("CHECK") && !cur.isKw("AUTO_INCREMENT")
                           && !cur.isKw("AUTOINCREMENT") && !cur.isKw("COMMENT")) {
                        if (!def.empty()) def += " ";
                        def += cur.peek().text;
                        if (cur.isSym("(")) {
                            cur.next();
                            while (!cur.atEnd() && !cur.isSym(")")) {
                                def += cur.peek().text; cur.next();
                            }
                            if (cur.matchSym(")")) def += ")";
                            continue;
                        }
                        cur.next();
                    }
                }
                col.defaultValue = def;
                continue;
            }
            if (cur.isKw("REFERENCES")) {
                cur.next();
                if (cur.peek().kind == Token::Word) {
                    ForeignKey fk;
                    fk.line = colLine;
                    fk.columns = {col.name};
                    fk.refTable = unquoteIdent(cur.readIdent());
                    if (cur.isSym("(")) {
                        fk.refColumns = cur.readParenIdentList(res.diagnostics, "REFERENCES " + fk.refTable);
                    }
                    tbl.foreignKeys.push_back(fk);
                    col.isFk = true;
                    col.refTable = fk.refTable;
                    col.refCol = fk.refColumns.empty() ? "" : fk.refColumns[0];
                }
                continue;
            }
            if (cur.isKw("CHECK")) {
                cur.next();
                cur.skipBalancedParens();
                continue;
            }
            if (cur.isSym("(")) ++depth;
            else if (cur.isSym(")")) --depth;
            cur.next();
        }

        if (tbl.findColumn(col.name) != nullptr) {
            res.diagnostics.push_back({DiagSeverity::Error, colLine,
                                       "Colonne « " + col.name + " » définie deux fois dans la table " + tbl.name + ".",
                                       "Supprimez ou renommez la colonne en double."});
        } else {
            tbl.columns.push_back(col);
        }
    }

    if (!cur.matchSym(")")) {
        res.diagnostics.push_back({DiagSeverity::Error, tbl.line,
                                   "Parenthèse fermante « ) » manquante pour la table " + tbl.name + ".",
                                   "Vérifiez que chaque « ( » possède son « ) » correspondant."});
    }

    for (const auto& pkName : tablePkCols) {
        if (Column* col = tbl.findColumn(pkName)) {
            col->primaryKey = true;
            col->notNull = true;
        } else {
            res.diagnostics.push_back({DiagSeverity::Error, tbl.line,
                                       "PRIMARY KEY référence une colonne inexistante « " + pkName + " » dans " + tbl.name + ".",
                                       "Vérifiez l'orthographe de la colonne dans PRIMARY KEY (...)."});
        }
    }

    // Consume optional trailing table options (ENGINE=InnoDB, etc.) up to ';'
    if (!cur.isSym(";") && !cur.atEnd()) {
        while (!cur.atEnd() && !cur.isSym(";")) cur.next();
    }
    cur.matchSym(";");

    if (res.findTable(tbl.name) != nullptr) {
        res.diagnostics.push_back({DiagSeverity::Error, tbl.line,
                                   "Table « " + tbl.name + " » déclarée plusieurs fois.",
                                   "Supprimez le doublon ou utilisez des noms de tables distincts."});
    } else {
        res.tables.push_back(tbl);
    }
}

inline void parseAlterTable(Cursor& cur, ParseResult& res) {
    const int startLine = cur.peek().line;
    cur.matchKw("ONLY");
    if (cur.peek().kind != Token::Word) {
        cur.skipToStatementEnd();
        return;
    }
    const std::string tblName = unquoteIdent(cur.readIdent());

    // Look for ADD [CONSTRAINT ...] FOREIGN KEY (...) REFERENCES ...
    while (!cur.atEnd() && !cur.isSym(";")) {
        if (cur.matchKw("ADD")) {
            std::string constraintName;
            if (cur.matchKw("CONSTRAINT") && cur.peek().kind == Token::Word) {
                constraintName = unquoteIdent(cur.readIdent());
            }
            if (cur.matchKw("FOREIGN")) {
                cur.matchKw("KEY");
                ForeignKey fk;
                fk.name = constraintName;
                fk.line = startLine;
                fk.columns = cur.readParenIdentList(res.diagnostics, "ALTER TABLE " + tblName);
                if (cur.matchKw("REFERENCES") && cur.peek().kind == Token::Word) {
                    fk.refTable = unquoteIdent(cur.readIdent());
                    if (cur.isSym("(")) {
                        fk.refColumns = cur.readParenIdentList(res.diagnostics, "REFERENCES " + fk.refTable);
                    }
                    if (Table* t = res.findTable(tblName)) {
                        t->foreignKeys.push_back(fk);
                    } else {
                        res.diagnostics.push_back({DiagSeverity::Error, startLine,
                                                   "ALTER TABLE cible une table inconnue « " + tblName + " ».",
                                                   "Placez le CREATE TABLE " + tblName + " avant l'instruction ALTER TABLE."});
                    }
                }
            } else if (cur.matchKw("PRIMARY")) {
                cur.matchKw("KEY");
                auto cols = cur.readParenIdentList(res.diagnostics, "ALTER TABLE PRIMARY KEY " + tblName);
                if (Table* t = res.findTable(tblName)) {
                    for (const auto& c : cols) {
                        if (Column* col = t->findColumn(c)) { col->primaryKey = true; col->notNull = true; }
                    }
                }
            }
            continue;
        }
        cur.next();
    }
    cur.matchSym(";");
}

} // namespace detail

inline ParseResult parseSqlDdl(const std::string& sql) {
    ParseResult res;
    const auto tokens = detail::tokenize(sql, res.diagnostics);
    detail::Cursor cur(tokens);

    while (!cur.atEnd()) {
        if (cur.matchSym(";")) continue;
        if (cur.matchKw("CREATE")) {
            // Optional TEMPORARY / TEMP
            cur.matchKw("TEMPORARY");
            cur.matchKw("TEMP");
            if (cur.matchKw("TABLE")) {
                detail::parseCreateTable(cur, res);
            } else {
                cur.skipToStatementEnd();
            }
            continue;
        }
        if (cur.matchKw("ALTER")) {
            if (cur.matchKw("TABLE")) {
                detail::parseAlterTable(cur, res);
            } else {
                cur.skipToStatementEnd();
            }
            continue;
        }
        // Gracefully ignore PRAGMA, DROP, SET, INSERT, USE, BEGIN, COMMIT
        if (cur.isKw("PRAGMA") || cur.isKw("DROP") || cur.isKw("SET")
            || cur.isKw("INSERT") || cur.isKw("USE") || cur.isKw("BEGIN")
            || cur.isKw("COMMIT")) {
            cur.skipToStatementEnd();
            continue;
        }
        const int ln = cur.peek().line;
        const std::string tok = cur.peek().text;
        res.diagnostics.push_back({DiagSeverity::Warning, ln,
                                   "Instruction ignorée à partir de « " + tok + " ».",
                                   "L'éditeur analyse principalement CREATE TABLE et ALTER TABLE ... FOREIGN KEY."});
        cur.skipToStatementEnd();
    }

    // Link FK metadata to columns & validate referential integrity
    for (auto& t : res.tables) {
        for (const auto& fk : t.foreignKeys) {
            detail::applyForeignKeyToColumns(t, fk);
        }
    }

    for (const auto& t : res.tables) {
        bool hasPk = false;
        for (const auto& c : t.columns) if (c.primaryKey) hasPk = true;
        if (!hasPk) {
            res.diagnostics.push_back({DiagSeverity::Warning, t.line,
                                       "La table « " + t.name + " » n'a pas de clé primaire (PRIMARY KEY).",
                                       "Ajoutez PRIMARY KEY sur l'identifiant (ex. id_" + detail::toLower(t.name) + ")."});
        }
        for (const auto& fk : t.foreignKeys) {
            const Table* target = res.findTable(fk.refTable);
            if (!target) {
                res.diagnostics.push_back({DiagSeverity::Error, fk.line,
                                           "La clé étrangère dans « " + t.name + " » référence une table inexistante « " + fk.refTable + " ».",
                                           "Ajoutez le CREATE TABLE " + fk.refTable + " ou vérifiez l'orthographe."});
                continue;
            }
            for (const auto& cName : fk.columns) {
                if (!t.findColumn(cName)) {
                    res.diagnostics.push_back({DiagSeverity::Error, fk.line,
                                               "La clé étrangère dans « " + t.name + " » utilise une colonne inexistante « " + cName + " ».",
                                               "Vérifiez que la colonne « " + cName + " » est bien déclarée dans " + t.name + "."});
                }
            }
            for (const auto& rName : fk.refColumns) {
                if (!target->findColumn(rName)) {
                    res.diagnostics.push_back({DiagSeverity::Error, fk.line,
                                               "La clé étrangère dans « " + t.name + " » référence une colonne inexistante « " + fk.refTable + "." + rName + " ».",
                                               "Vérifiez la clé primaire de la table « " + fk.refTable + " »."});
                }
            }
        }
    }

    if (res.tables.empty() && !res.hasErrors()) {
        res.diagnostics.push_back({DiagSeverity::Info, 1,
                                   "Aucune instruction CREATE TABLE détectée.",
                                   "Saisissez ou ouvrez un script SQL contenant au moins un CREATE TABLE."});
    }

    return res;
}

} // namespace merise::sqlp
