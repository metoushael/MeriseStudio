#include "../src/core/sql_parser.h"

#include <cassert>
#include <iostream>

using namespace merise::sqlp;

static void testBasicCreateAndAlter()
{
    const char* sql = R"SQL(
-- Commentaire test
PRAGMA foreign_keys = ON;
CREATE TABLE IF NOT EXISTS `CLIENT` (
    `id_client` INT AUTO_INCREMENT NOT NULL,
    `nom` VARCHAR(80) NOT NULL,
    `email` VARCHAR(120) UNIQUE DEFAULT 'inconnu@ex.fr',
    PRIMARY KEY (`id_client`)
) ENGINE=InnoDB;

CREATE TABLE "public"."COMMANDE" (
    "id_commande" SERIAL PRIMARY KEY,
    "date_cmd" DATE NOT NULL,
    "id_client" INT NOT NULL
);

CREATE TABLE CONTENIR (
    id_commande INT NOT NULL,
    id_produit INT NOT NULL,
    quantite INT DEFAULT 1,
    PRIMARY KEY (id_commande, id_produit),
    FOREIGN KEY (id_commande) REFERENCES COMMANDE(id_commande) ON DELETE CASCADE,
    FOREIGN KEY (id_produit) REFERENCES PRODUIT(id_produit)
);

CREATE TABLE PRODUIT (
    id_produit INTEGER PRIMARY KEY AUTOINCREMENT,
    libelle TEXT NOT NULL,
    prix DECIMAL(8, 2)
);

ALTER TABLE COMMANDE
    ADD CONSTRAINT fk_cmd_cli FOREIGN KEY (id_client) REFERENCES CLIENT(id_client);
)SQL";

    const ParseResult res = parseSqlDdl(sql);
    assert(!res.hasErrors());
    assert(res.tables.size() == 4);

    const Table* cli = res.findTable("client");
    assert(cli != nullptr);
    assert(cli->columns.size() == 3);
    assert(cli->findColumn("id_client")->primaryKey);
    assert(cli->findColumn("id_client")->autoIncrement);
    assert(cli->findColumn("email")->unique);
    assert(cli->findColumn("email")->defaultValue == "inconnu@ex.fr");

    const Table* cmd = res.findTable("COMMANDE");
    assert(cmd != nullptr);
    assert(cmd->findColumn("id_commande")->autoIncrement);
    assert(cmd->findColumn("id_client")->isFk);
    assert(cmd->findColumn("id_client")->refTable == "CLIENT");

    const Table* cnt = res.findTable("CONTENIR");
    assert(cnt != nullptr);
    assert(cnt->isAssociativeTable());
    assert(cnt->findColumn("id_commande")->primaryKey);
    assert(cnt->findColumn("id_produit")->primaryKey);
    assert(!cnt->findColumn("quantite")->primaryKey);
    assert(cnt->findColumn("quantite")->defaultValue == "1");
}

static void testInlineReferencesAndErrors()
{
    const char* badSql = R"SQL(
CREATE TABLE A (
    id_a INT PRIMARY KEY,
    id_b INT REFERENCES B(id_b)
);
CREATE TABLE NO_PK (
    label VARCHAR(50)
);
CREATE TABLE A (
    id_a INT PRIMARY KEY
);
)SQL";
    const ParseResult res = parseSqlDdl(badSql);
    assert(res.hasErrors());

    bool sawMissingRef = false;
    bool sawNoPk = false;
    bool sawDuplicate = false;
    for (const auto& d : res.diagnostics) {
        if (d.message.find("inexistante") != std::string::npos) sawMissingRef = true;
        if (d.message.find("clé primaire") != std::string::npos) sawNoPk = true;
        if (d.message.find("plusieurs fois") != std::string::npos) sawDuplicate = true;
    }
    assert(sawMissingRef);
    assert(sawNoPk);
    assert(sawDuplicate);
}

static void testUnclosedParenAndComments()
{
    const char* broken = "CREATE TABLE X ( id INT PRIMARY KEY\n/* oops";
    const ParseResult res = parseSqlDdl(broken);
    assert(res.hasErrors());
}

static void testEmptySqlInfo()
{
    const ParseResult res = parseSqlDdl("-- rien ici\n");
    assert(!res.hasErrors());
    assert(res.tables.empty());
    assert(!res.diagnostics.empty());
}

int main()
{
    testBasicCreateAndAlter();
    testInlineReferencesAndErrors();
    testUnclosedParenAndComments();
    testEmptySqlInfo();
    std::cout << "test_sql_parser: ALL PASSED\n";
    return 0;
}
