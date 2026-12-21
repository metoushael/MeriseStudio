# Merise Studio 2.0

Logiciel de bureau libre en français pour la modélisation **Merise 2** (MCD, MLD, MPD, MCT, MOT), conçu pour les étudiants, enseignants et concepteurs qui ne disposent pas de Microsoft Visio.

**Créateurs :** Metoushela Walker et Digital Mind.

---

## Fonctionnalités principales

### Interface bureau complète
- Barre de menus native : **Fichier, Édition, Affichage, Insertion, Disposition, Modèle, Apprendre, Fenêtre, Aide**.
- Barre d'outils vectorielle (icônes dessinées en `QPainter`, adaptées au thème actif), onglets multi-documents, règles graduées, mini-carte, barre d'état.
- Panneaux ancrables et déplaçables (disposition sauvegardée) : *Formes*, *Propriétés*, *Calques*, *Historique*, *Mini-carte*, *SQL en direct*.
- Glisser-déposer fluide, poignées de redimensionnement (8 poignées), 4 ports de connexion sur chaque forme, guides d'alignement intelligents, copie / collage / duplication / groupement / verrouillage / Annuler-Rétablir (`Ctrl+Z`).
- Menus contextuels (clic droit sur une forme, une liaison ou la page).
- **Exports haute fidélité** : PNG, **PDF** (polices en pixels pour une netteté identique à l'écran) et **SVG** vectoriel.
- Sauvegarde automatique et récupération après incident.

### Paramètres & personnalisation
- 6 thèmes intégrés (clairs et sombres, **aucun bleu imposé**) + thème personnalisé complet.
- Choix des couleurs, polices, grille (lignes / points, pas configurable), magnétisme (*TopLeft*, *Center*, *Disabled*), raccourcis clavier personnalisables, format de page (A4, A3, Letter…), sauvegarde automatique et langue.

### Modélisation Merise 2 avancée
- **MCD, MLD, MPD, MCT, MOT** : entités, associations (binaires, **réflexives** avec rôles et courbes parallèles, **ternaires / n-aires**), **héritage** (`XT`, `X`, `T`), **CIF**, **contraintes ensemblistes** (`X, T, XT, I, E, S`), **identifiants relatifs** (`1,1`), **tables**, **événements**, **opérations**, **synchronisations**, **acteurs**.
- **Inspecteur visuel sans syntaxe** : tableau éditable pour les attributs (`Nom`, `Type SQL`, `PK`, `NN`, `UQ`, `AI`, `Défaut`, réordonnement monter/descendre) — aucune syntaxe `#` ou `:` à mémoriser.
- **Vérification structurée** du modèle (erreurs, conseils, informations avec code règle et suggestion) incluant la détection des **mots réservés SQL**.
- **Génération MLD & SQL multi-SGBD** : **PostgreSQL**, **MySQL**, **SQLite** (stratégie table-par-sous-classe pour l'héritage, clés composées pour les identifiants relatifs et ternaires, clés étrangères différées `ALTER TABLE` pour PostgreSQL/MySQL et en ligne + `PRAGMA foreign_keys = ON` pour SQLite).
- **Dictionnaire de données** consultable et exportable en CSV (`;`).
- **Auto-agencement automatique** du schéma (avec support `Ctrl+Z`).
- Format de fichier **`.merise` v3** (rétrocompatible v1/v2).

### Éditeur SQL bidirectionnel & Normalisation
- **Éditeur SQL interactif** (fenêtre dédiée ou panneau ancrable *SQL en direct*) :
  - Coloration syntaxique adaptée au thème actif.
  - Aperçu temps réel **Schéma -> SQL** (PostgreSQL, MySQL, SQLite).
  - Rétro-ingénierie **SQL -> MPD** (tables + clés étrangères) et **SQL -> MCD** (détection automatique des tables associatives).
  - Diagnostics en français avec numéro de ligne, suggestion et saut au clic.
  - Ouverture / enregistrement `.sql` et copie.
- **Dépendances fonctionnelles & Normalisation** : import depuis l'entité sélectionnée, calcul de la **fermeture transitive ($X^+$)**, **clés candidates minimales**, **couverture minimale** et vérification **1FN / 2FN / 3FN / BCNF** avec explications.

### Module Apprendre & Mode Enseignant
- **6 leçons progressives** avec chargement d'exemples directement dans l'éditeur.
- **3 exercices corrigés intégrés** avec indices progressifs et évaluation automatique du schéma actif.
- **Quiz interactif (12 questions)** avec explication immédiate après chaque réponse.
- **Tutoriel guidé (6 étapes)**.
- **Glossaire Merise / SQL (18 définitions)** avec recherche instantanée.
- **Mode enseignant** : création, test, import et export de paquets d'exercices **`.mex.json`** (énoncé, indices, critères automatiques, corrigé intégré).

---

## Compilation & tests automatisés

### Prérequis
- Compilateur C++17 (GCC, Clang ou MSVC 2022)
- CMake >= 3.16
- Qt 6 (`Widgets`, `Svg`, optionnellement `Test` pour les tests Qt)

### Compiler et lancer les tests

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Tests automatisés inclus :
- `test_geometry` (C++17 pur) : snapping, alignements, distributions, guides.
- `test_layout` (C++17 pur) : auto-agencement hiérarchique et ressorts, suppression des chevauchements.
- `test_sql_parser` (C++17 pur) : analyse DDL multi-SGBD et diagnostics.
- `test_fd` (C++17 pur) : fermeture transitive, clés candidates, couverture minimale, 1FN-BCNF.
- `test_learning` (C++17 pur) : leçons, exercices, évaluateur, quiz, glossaire, tutoriel.
- `test_qt_canvas` (Qt Test) : visibilité de la grille, polices `pixelSize`, exports PNG/PDF/SVG, disposition, thèmes/paramètres, Merise 2 complet, sérialisation v3, mots réservés SQL, auto-agencement/Undo, dictionnaire, aller-retour SQL -> MPD/MCD, évaluation d'exercices et format `.mex.json`.

---

## Packaging & Releases automatiques

Le workflow GitHub Actions (`.github/workflows/build.yml`) compile, teste et génère automatiquement les paquets sur chaque push :

- **Windows** (`windows-2022`, MSVC x64) : `MeriseStudio-Setup.exe` (installateur Inno Setup en français avec association `.merise`).
- **macOS** (`macos-15`, binaire universel `x86_64;arm64`, macOS 12+) : `MeriseStudio-Mac.dmg`.
- **Linux** (`ubuntu-22.04`, GCC/Ninja) : `MeriseStudio-Linux-x86_64.AppImage`.

Pour publier une version officielle sur GitHub Releases, poussez un tag `v*` :

```bash
git tag v2.0.0
git push origin v2.0.0
```

Le job `release` crée alors automatiquement la release GitHub et y attache les trois installateurs.

---

## Sources d'inspiration et licences vérifiées

Aucune portion de code propriétaire ou sous licence incompatible (GPL / AGPL) n'a été copiée. Les projets suivants ont été étudiés uniquement comme références fonctionnelles ou ergonomiques :

- **Mocodo** (licence MIT) — approche pédagogique MCD <-> MLD / SQL.
- **AnalyseSI** (licence GNU GPL) — chaîne MCD -> MLD -> SQL hors-ligne (inspiration conceptuelle uniquement).
- **Katyusha! MCD** (licence GNU GPL) — multi-SGBD et identifiants relatifs (inspiration conceptuelle uniquement).
- **JMerise** (logiciel propriétaire) — référence Merise 2 (inspiration fonctionnelle uniquement).
- **drawDB** (licence AGPL-3.0) — ergonomie SQL <-> schéma (inspiration UI/UX uniquement).
- **draw.io / diagrams.net** (Apache-2.0, restrictions sur les icônes/stencils) — ergonomie bureau ; toutes les icônes de Merise Studio sont originales et dessinées par code.
- **Qt Advanced Docking System** (LGPL-2.1+) — étudié ; les panneaux natifs `QDockWidget` ont été retenus pour limiter les dépendances externes.
- **Qt 6** (`Widgets`, `Svg`, `Test`, licence LGPL-3.0) — bibliothèque graphique multiplateforme.
