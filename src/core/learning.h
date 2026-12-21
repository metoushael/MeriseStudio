#pragma once
// Contenu pédagogique Merise 2 (C++17 pur, sans Qt) :
//   - Leçons progressives (6 modules)
//   - Exercices corrigés avec évaluation automatique
//   - Quiz interactif (12 questions avec explications)
//   - Tutoriel guidé (6 étapes)
//   - Glossaire Merise / SQL (18 définitions)
// Aucun emoji ni caractère décoratif.

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

namespace merise::learn {

struct Lesson {
    std::string id;
    std::string title;
    std::string level;
    std::string summary;
    std::string body;
    std::string exampleId; // "", "simple", "complete"
};

struct Exercise {
    std::string id;
    std::string title;
    std::string difficulty;
    std::string statement;
    std::vector<std::string> hints;
    std::vector<std::string> expectedEntities;
    int minAssociations = 1;
    bool requireReflexive = false;
    bool requireTernary = false;
    bool requireInheritance = false;
    bool requireRelativeId = false;
    std::string solutionExampleId; // "", "simple", "complete"
};

struct ModelStats {
    std::vector<std::string> entityNames;
    int associationCount = 0;
    int errorCount = 0;
    bool hasReflexive = false;
    bool hasTernary = false;
    bool hasInheritance = false;
    bool hasRelativeId = false;
};

struct EvaluationResult {
    int passed = 0;
    int total = 0;
    int percent() const { return total > 0 ? (passed * 100) / total : 0; }
    std::vector<std::string> okItems;
    std::vector<std::string> missingItems;
};

struct QuizQuestion {
    std::string prompt;
    std::vector<std::string> choices;
    int correctIndex = 0;
    std::string explanation;
};

struct GlossaryEntry {
    std::string term;
    std::string category;
    std::string definition;
};

struct TutorialStep {
    std::string title;
    std::string instruction;
    std::string tip;
};

namespace detail {
inline std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return char(std::tolower(c)); });
    return s;
}
} // namespace detail

inline std::vector<Lesson> builtinLessons() {
    return {
        {
            "bases",
            "1. Les fondamentaux de la méthode Merise",
            "Débutant",
            "Comprendre les niveaux conceptuel (MCD/MCT), logique (MLD/MOT) et physique (MPD).",
            "La méthode Merise sépare clairement l'analyse des données et celle des traitements "
            "à travers trois niveaux d'abstraction :\n\n"
            "  - Niveau conceptuel (MCD / MCT) : décrit le QUOI indépendamment de toute "
            "technique informatique (entités, associations, règles de gestion).\n"
            "  - Niveau logique (MLD / MOT) : traduit le MCD en tables relationnelles "
            "(clés primaires, clés étrangères) et organise les tâches.\n"
            "  - Niveau physique (MPD) : adapte les tables au SGBD choisi (PostgreSQL, MySQL, SQLite) "
            "avec les types SQL précis, contraintes NOT NULL, UNIQUE, DEFAULT et index.\n\n"
            "Règle d'or : ne commencez jamais par écrire du SQL avant d'avoir validé votre MCD.",
            ""
        },
        {
            "entites",
            "2. Entités, attributs et identifiants",
            "Débutant",
            "Modéliser les objets métier et choisir un identifiant unique et stable.",
            "Une entité représente un objet ou concept concret ou abstrait du domaine étudié "
            "(ex. CLIENT, COMMANDE, PRODUIT).\n\n"
            "Bonnes pratiques :\n"
            "  - Le nom d'une entité s'écrit généralement au singulier et en majuscules.\n"
            "  - Chaque attribut est élémentaire (atomique) : évitez « adresse_complete », "
            "préférez « rue », « ville », « code_postal ».\n"
            "  - Une donnée élémentaire ne doit apparaître qu'une seule fois dans tout le MCD.\n"
            "  - Chaque entité possède un identifiant (clé primaire, cochée PK ou préfixée par #) "
            "qui distingue chaque occurrence de manière unique et permanente.\n"
            "  - Evitez les mots réservés SQL (ORDER, GROUP, USER, DATE, SELECT) comme noms "
            "d'entités ou d'attributs.",
            "simple"
        },
        {
            "cardinalites",
            "3. Associations et cardinalités",
            "Débutant",
            "Lire et poser correctement 0,1 - 1,1 - 0,N - 1,N entre entités et associations.",
            "Une association décrit un lien sémantique entre deux ou plusieurs entités "
            "(souvent un verbe à l'infinitif : PASSER, CONTENIR, LIVRER).\n\n"
            "Les cardinalités se posent côté entité et répondent à deux questions :\n"
            "  - Minimum (0 ou 1) : une occurrence peut-elle ne pas participer (0) ou doit-elle "
            "participer au moins une fois (1) ?\n"
            "  - Maximum (1 ou N) : peut-elle participer au plus une fois (1) ou plusieurs fois (N) ?\n\n"
            "Exemples :\n"
            "  - CLIENT --(0,N)-- PASSER --(1,1)-- COMMANDE : un client passe 0 ou plusieurs "
            "commandes ; une commande appartient exactement à 1 client.\n"
            "  - Association réflexive : relie une entité à elle-même (ex. EMPLOYE encadre EMPLOYE). "
            "Ajoutez toujours un rôle sur chaque branche (ex. manager / subordonné).\n"
            "  - Association ternaire : relie 3 entités simultanément (ex. LIVRER entre "
            "COMMANDE, PRODUIT et ENTREPOT).",
            "simple"
        },
        {
            "passage-mld",
            "4. Passage du MCD au MLD et au SQL",
            "Intermédiaire",
            "Appliquer les règles mécaniques de transformation en tables relationnelles.",
            "La transformation MCD -> MLD suit trois règles fondamentales :\n\n"
            "  1. Toute entité devient une table ; son identifiant devient la clé primaire (PK).\n"
            "  2. Association binaire 1-N (côté max 1 vers max N) : la PK du côté N migre "
            "comme clé étrangère (FK) dans la table du côté 1. Les attributs portés par "
            "l'association migrent avec la FK.\n"
            "  3. Association binaire N-N ou ternaire (ou N-aire) : elle devient une table "
            "associative dont la clé primaire est la combinaison des PK de toutes les entités "
            "participantes, plus ses propres attributs.\n\n"
            "Astuce Merise Studio : utilisez « Modèle -> Éditeur SQL interactif » pour observer "
            "le SQL généré en temps réel lorsque vous modifiez une cardinalité !",
            "simple"
        },
        {
            "merise2",
            "5. Merise 2 : héritage, CIF et identifiant relatif",
            "Avancé",
            "Maîtriser les extensions modernes utilisées dans les projets professionnels.",
            "Merise 2 enrichit le MCD avec des concepts expressifs :\n\n"
            "  - Héritage (spécialisation / généralisation) : une super-entité (ex. PERSONNE) "
            "factorise les attributs communs à des sous-entités (CLIENT, EMPLOYE). "
            "Les contraintes d'héritage sont : XT (partition : exclusion + totalité), "
            "X (exclusion), T (totalité).\n"
            "    En stratégie table-par-sous-classe, chaque fille reprend la PK de la mère "
            "comme PK et FK.\n\n"
            "  - Identifiant relatif (entité faible) : une entité telle que LIGNE n'a de sens "
            "que rattachée à une COMMANDE. Son lien (1,1) marqué « relatif » ajoute la PK du "
            "parent à sa propre clé primaire composée (id_commande, num_ligne).\n\n"
            "  - CIF (Contrainte d'Intégrité Fonctionnelle) : indique qu'une ou plusieurs "
            "entités déterminent de façon unique une autre entité dans une association.",
            "complete"
        },
        {
            "normalisation",
            "6. Dépendances fonctionnelles et normalisation",
            "Avancé",
            "Eliminer les redondances et anomalies de mise à jour (1FN, 2FN, 3FN, BCNF).",
            "Une dépendance fonctionnelle (DF) X -> Y signifie que connaître la valeur de X "
            "détermine de manière unique la valeur de Y (ex. id_produit -> libelle, prix).\n\n"
            "Les formes normales s'emboîtent :\n"
            "  - 1FN : tous les attributs sont atomiques (aucune liste ni groupe répétable).\n"
            "  - 2FN : en 1FN, et tout attribut non-clé dépend de TOUTE la clé candidate "
            "(aucune dépendance partielle).\n"
            "  - 3FN : en 2FN, et aucun attribut non-clé ne dépend d'un autre attribut non-clé "
            "(aucune dépendance transitive).\n"
            "  - BCNF : pour toute DF non triviale X -> Y, X est une super-clé.\n\n"
            "Testez vos propres relations dans « Modèle -> Dépendances fonctionnelles & Normalisation ».",
            ""
        }
    };
}

inline std::vector<Exercise> builtinExercises() {
    return {
        {
            "exo-commerce",
            "Gestion commerciale simple",
            "Débutant",
            "Modélisez une gestion de commandes clients :\n"
            "  - Un client (id_client, nom, email) peut passer 0 ou plusieurs commandes.\n"
            "  - Une commande (id_commande, date_cmd) concerne exactement un client et "
            "contient au moins un produit avec une quantité.\n"
            "  - Un produit (id_produit, libelle, prix) peut figurer dans 0 ou plusieurs commandes.",
            {
                "Créez 3 entités : CLIENT, COMMANDE et PRODUIT, chacune avec un identifiant PK.",
                "Ajoutez l'association PASSER (0,N côté CLIENT, 1,1 côté COMMANDE).",
                "Ajoutez l'association CONTENIR avec l'attribut « quantite : INT » (1,N côté COMMANDE, 0,N côté PRODUIT)."
            },
            {"CLIENT", "COMMANDE", "PRODUIT"},
            2,
            false, false, false, false,
            "simple"
        },
        {
            "exo-biblio",
            "Bibliothèque universitaire",
            "Débutant",
            "Créez un MCD pour une bibliothèque :\n"
            "  - Un ADHERENT (num_adherent, nom, email) peut emprunter plusieurs exemplaires.\n"
            "  - Un LIVRE (isbn, titre, annee) est écrit par un ou plusieurs AUTEUR (id_auteur, nom).\n"
            "  - Conservez la date d'emprunt et la date de retour prévue.",
            {
                "Identifiez 3 entités principales : ADHERENT, LIVRE, AUTEUR.",
                "L'association EMPRUNTER relie ADHERENT et LIVRE avec date_emprunt et date_retour.",
                "L'association ECRIRE relie LIVRE (1,N) et AUTEUR (1,N)."
            },
            {"ADHERENT", "LIVRE", "AUTEUR"},
            2,
            false, false, false, false,
            ""
        },
        {
            "exo-merise2",
            "Système d'entreprise complet (Merise 2)",
            "Avancé",
            "Réalisez un modèle complet combinant les extensions Merise 2 :\n"
            "  - Héritage : PERSONNE est spécialisée en CLIENT et EMPLOYE (contrainte XT).\n"
            "  - Association réflexive : un EMPLOYE peut encadrer plusieurs EMPLOYE (avec rôles).\n"
            "  - Identifiant relatif : LIGNE dépend de COMMANDE (cardinalité 1,1 relative).\n"
            "  - Association ternaire : LIVRER relie COMMANDE, PRODUIT et ENTREPOT.",
            {
                "Placez un triangle d'héritage (XT) entre PERSONNE et CLIENT / EMPLOYE.",
                "Reliez deux fois EMPLOYE à ENCADRER en précisant les rôles « manager » et « subordonné ».",
                "Cochez « Identifiant relatif » sur le lien (1,1) entre LIGNE et COMPRENDRE.",
                "Reliez COMMANDE, PRODUIT et ENTREPOT à l'association LIVRER."
            },
            {"PERSONNE", "CLIENT", "EMPLOYE", "COMMANDE", "LIGNE", "PRODUIT", "ENTREPOT"},
            4,
            true, true, true, true,
            "complete"
        }
    };
}

inline EvaluationResult evaluateExercise(const Exercise& ex, const ModelStats& st) {
    EvaluationResult res;

    // 1. Expected entities
    for (const std::string& req : ex.expectedEntities) {
        ++res.total;
        const std::string target = detail::toLower(req);
        bool found = false;
        for (const std::string& actual : st.entityNames) {
            if (detail::toLower(actual) == target) { found = true; break; }
        }
        if (found) res.okItems.push_back("Entité présente : " + req);
        else res.missingItems.push_back("Entité manquante : " + req);
    }

    // 2. Minimum associations
    if (ex.minAssociations > 0) {
        ++res.total;
        if (st.associationCount >= ex.minAssociations) {
            res.okItems.push_back("Nombre d'associations suffisant (" + std::to_string(st.associationCount) + ").");
        } else {
            res.missingItems.push_back("Au moins " + std::to_string(ex.minAssociations)
                                       + " association(s) attendue(s) (actuellement "
                                       + std::to_string(st.associationCount) + ").");
        }
    }

    // 3. Zero MCD errors
    ++res.total;
    if (st.errorCount == 0) {
        res.okItems.push_back("Aucune erreur de validation MCD.");
    } else {
        res.missingItems.push_back(std::to_string(st.errorCount) + " erreur(s) MCD à corriger (utilisez Modèle -> Vérifier).");
    }

    // 4. Advanced Merise 2 requirements
    if (ex.requireInheritance) {
        ++res.total;
        if (st.hasInheritance) res.okItems.push_back("Héritage détecté.");
        else res.missingItems.push_back("Un symbole d'héritage (XT / X / T) est attendu.");
    }
    if (ex.requireReflexive) {
        ++res.total;
        if (st.hasReflexive) res.okItems.push_back("Association réflexive détectée.");
        else res.missingItems.push_back("Une association réflexive (2 branches vers la même entité) est attendue.");
    }
    if (ex.requireTernary) {
        ++res.total;
        if (st.hasTernary) res.okItems.push_back("Association ternaire détectée.");
        else res.missingItems.push_back("Une association ternaire (3 branches) est attendue.");
    }
    if (ex.requireRelativeId) {
        ++res.total;
        if (st.hasRelativeId) res.okItems.push_back("Identifiant relatif détecté.");
        else res.missingItems.push_back("Un lien d'identifiant relatif (1,1) est attendu.");
    }

    res.passed = int(res.okItems.size());
    return res;
}

inline std::vector<QuizQuestion> builtinQuiz() {
    return {
        {
            "Dans la méthode Merise, quel modèle représente les entités et associations sans se soucier du SGBD ?",
            {"Le MPD (Modèle Physique de Données)", "Le MCD (Modèle Conceptuel de Données)", "Le script SQL DDL", "Le MLD (Modèle Logique de Données)"},
            1,
            "Le MCD décrit le domaine métier au niveau conceptuel, indépendamment de la technologie de base de données."
        },
        {
            "Que signifie la cardinalité (0,N) placée entre l'entité CLIENT et l'association PASSER ?",
            {"Une commande peut appartenir à 0 ou plusieurs clients", "Un client peut passer 0 ou plusieurs commandes", "Un client passe obligatoirement au moins 1 commande", "L'association ne peut pas avoir d'attributs"},
            1,
            "Les cardinalités se lisent depuis l'entité : un CLIENT participe 0 fois minimum et N fois maximum à PASSER."
        },
        {
            "En MLD relationnel, comment transforme-t-on une association binaire de cardinalités (0,N) — (1,1) ?",
            {"On crée obligatoirement une table associative", "On fusionne les deux tables en une seule", "La clé primaire du côté N migre en clé étrangère dans la table du côté 1", "On supprime l'association sans rien migrer"},
            2,
            "Dans une relation 1-N, la clé étrangère migre vers la table portant la cardinalité maximale 1."
        },
        {
            "Comment se traduit une association N-N portant un attribut « quantite » ?",
            {"L'attribut quantite est dupliqué dans les deux tables", "L'association devient une table associative avec clé primaire composée des deux clés étrangères et colonne quantite", "On place quantite dans l'entité la plus grande", "On ignore quantite dans le MPD"},
            1,
            "Toute association N-N (ou ternaire) génère une table associative portant ses propres attributs."
        },
        {
            "Quel mot-clé SQL génère une clé primaire auto-incrémentée en PostgreSQL ?",
            {"AUTO_INCREMENT", "AUTOINCREMENT", "SERIAL", "IDENTITY_INT"},
            2,
            "MySQL utilise AUTO_INCREMENT, SQLite utilise INTEGER PRIMARY KEY AUTOINCREMENT, et PostgreSQL utilise SERIAL (ou GENERATED AS IDENTITY)."
        },
        {
            "Qu'est-ce qu'une association réflexive ?",
            {"Une association sans cardinalité", "Une association qui relie une entité à elle-même", "Une association entre 3 entités différentes", "Une association qui n'apparaît que dans le MCT"},
            1,
            "Par exemple, EMPLOYE encadre EMPLOYE : il faut préciser des rôles (manager / subordonné) sur les deux branches."
        },
        {
            "Que signifie la contrainte d'héritage « XT » en Merise 2 ?",
            {"Totalité seule", "Exclusion seule", "Partition : exclusion ET totalité", "Héritage multiple autorisé"},
            2,
            "X = exclusion (une occurrence n'appartient qu'à une seule sous-entité), T = totalité (elle appartient obligatoirement à une sous-entité)."
        },
        {
            "Quel est l'effet d'un identifiant relatif (1,1) sur une entité faible LIGNE rattachée à COMMANDE ?",
            {"LIGNE perd sa propre clé", "La clé primaire de LIGNE devient composée : (id_commande, num_ligne)", "COMMANDE récupère la clé de LIGNE", "Aucune clé étrangère n'est créée"},
            1,
            "L'identifiant du parent migre dans la clé primaire composée de l'entité faible et reste une clé étrangère."
        },
        {
            "Une relation est en 2FN si elle est en 1FN et que :",
            {"Toutes ses colonnes sont de type VARCHAR", "Aucun attribut non-clé ne dépend que d'une partie d'une clé candidate", "Elle possède exactement une clé primaire entière", "Elle ne contient aucune clé étrangère"},
            1,
            "La deuxième forme normale élimine les dépendances fonctionnelles partielles vis-à-vis d'une clé candidate composée."
        },
        {
            "Quelle anomalie la 3FN élimine-t-elle en plus de la 2FN ?",
            {"Les noms en double", "Les dépendances transitives (attribut non-clé déterminant un autre attribut non-clé)", "Les types numériques", "Les associations binaires"},
            1,
            "En 3FN, tout attribut non-clé dépend directement de la clé, de toute la clé et rien que de la clé."
        },
        {
            "Pourquoi faut-il éviter de nommer une table « ORDER » ou « GROUP » ?",
            {"Ce sont des noms trop courts", "Ce sont des mots réservés SQL qui provoquent des erreurs de syntaxe sans échappement", "Ils sont interdits en UTF-8", "Ils ne peuvent pas avoir de clé primaire"},
            1,
            "Merise Studio affiche automatiquement un avertissement SQL-001/SQL-002 lorsque vous utilisez un mot réservé SQL."
        },
        {
            "Que vérifie la rétro-ingénierie SQL -> MCD de Merise Studio ?",
            {"Uniquement les commentaires", "Les tables associatives (PK entièrement composée de FK) pour les convertir en associations", "La vitesse des requêtes SELECT", "Le thème graphique de la base"},
            1,
            "Une table dont la clé primaire est entièrement formée de clés étrangères est automatiquement reconnue comme une association en MCD."
        }
    };
}

inline std::vector<GlossaryEntry> builtinGlossary() {
    return {
        {"Entité", "MCD", "Objet concret ou abstrait du domaine métier doté d'une existence propre (ex. CLIENT, PRODUIT)."},
        {"Association", "MCD", "Lien sémantique entre deux ou plusieurs entités, pouvant porter des attributs (ex. CONTENIR : quantite)."},
        {"Cardinalité", "MCD", "Couple (min, max) précisant combien de fois une occurrence d'une entité participe à une association (0,1 - 1,1 - 0,N - 1,N)."},
        {"Identifiant (PK)", "MCD / MLD", "Attribut ou groupe d'attributs permettant d'identifier de manière unique chaque occurrence d'une entité."},
        {"Identifiant relatif", "Merise 2", "Identifiant local d'une entité faible qui n'est unique qu'en combinaison avec l'identifiant d'une entité parente via un lien (1,1)."},
        {"Association réflexive", "MCD", "Association reliant deux fois la même entité avec des rôles distincts (ex. manager / subordonné)."},
        {"Association ternaire", "MCD", "Association reliant simultanément 3 entités ; se transforme en table associative à clé composée de 3 FK."},
        {"Héritage", "Merise 2", "Relation de spécialisation / généralisation entre une super-entité (mère) et des sous-entités (filles)."},
        {"Contrainte XT / X / T", "Merise 2", "X = exclusion entre sous-types ou associations ; T = totalité (couverture complète) ; XT = partition."},
        {"CIF", "Merise 2", "Contrainte d'Intégrité Fonctionnelle : indique qu'une ou plusieurs entités déterminent de façon unique une autre entité."},
        {"MLD", "Logique", "Modèle Logique de Données : ensemble de relations (tables) avec clés primaires (#) et clés étrangères (*)."},
        {"MPD", "Physique", "Modèle Physique de Données : implémentation SQL concrète pour un SGBD cible (PostgreSQL, MySQL, SQLite)."},
        {"Clé étrangère (FK)", "MLD / SQL", "Colonne d'une table référençant la clé primaire d'une autre table pour garantir l'intégrité référentielle."},
        {"Dépendance fonctionnelle", "Normalisation", "Relation X -> Y indiquant qu'une valeur de X détermine une unique valeur de Y."},
        {"Couverture minimale", "Normalisation", "Ensemble équivalent minimal de DF sans attribut superflu ni dépendance redondante."},
        {"1FN / 2FN / 3FN / BCNF", "Normalisation", "Niveaux successifs d'élimination des groupes répétitifs, dépendances partielles et transitives."},
        {"MCT / MOT", "Traitements", "Modèles Conceptuel et Organisationnel des Traitements : événements, synchronisations, opérations et règles d'émission."},
        {"Synchronisation", "MCT / MOT", "Condition logique (ET / OU) entre événements entrants déclenchant une opération."}
    };
}

inline std::vector<TutorialStep> builtinTutorial() {
    return {
        {
            "Étape 1 : Placer vos premières entités",
            "Utilisez la palette de gauche (section « MCD / Merise 2 ») pour glisser une « Entité » sur la page, ou utilisez l'outil Entité (menu Insertion).",
            "Maintenez la grille active pour un alignement propre ; vous pouvez aussi utiliser Disposition -> Auto-agencer."
        },
        {
            "Étape 2 : Ajouter les attributs sans syntaxe",
            "Sélectionnez votre entité : le panneau « Propriétés » à droite affiche un tableau visuel. Ajoutez vos attributs, choisissez le type SQL et cochez PK / NN / UQ / AI.",
            "Aucune syntaxe « # » ou « : » n'est obligatoire : le schéma se met à jour automatiquement."
        },
        {
            "Étape 3 : Relier avec une association",
            "Insérez une « Association » entre deux entités, activez l'outil « Liaison » puis cliquez sur la première forme et la seconde. Cliquez sur le lien pour définir les cardinalités (0,N, 1,1...).",
            "Pour une association réflexive, reliez deux fois la même entité et précisez un rôle sur chaque lien."
        },
        {
            "Étape 4 : Vérifier votre modèle",
            "Ouvrez « Modèle -> Vérifier le MCD ». Merise Studio liste chaque erreur, conseil ou information avec son code et une suggestion de correction.",
            "Les formes présentant une erreur sont automatiquement sélectionnées sur la page."
        },
        {
            "Étape 5 : Générer le MLD, le SQL et le dictionnaire",
            "Cliquez sur « Modèle -> Générer MLD, SQL et dictionnaire… » ou ouvrez le panneau « Fenêtre -> SQL en direct » pour suivre l'aperçu SQL en temps réel.",
            "Vous pouvez exporter le dictionnaire de données en CSV pour vos rapports de projet."
        },
        {
            "Étape 6 : Rétro-ingénierie et normalisation",
            "Dans « Modèle -> Éditeur SQL interactif », collez un script CREATE TABLE puis cliquez sur « SQL -> MCD » ou « SQL -> MPD ». Testez ensuite vos relations dans « Dépendances fonctionnelles & Normalisation ».",
            "Utilisez Ctrl+Z à tout moment pour revenir en arrière en toute sécurité."
        }
    };
}

} // namespace merise::learn
