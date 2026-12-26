<div align="center">

<img src="logo/merise-studio-icone.png" alt="Logo Merise Studio" width="96">

# Merise Studio

**Modélisez, vérifiez et comprenez vos schémas Merise — gratuitement, sur ordinateur et Android.**

[![Build Desktop](https://img.shields.io/github/actions/workflow/status/metoushael/MeriseStudio/build.yml?style=flat-square&label=desktop)](https://github.com/metoushael/MeriseStudio/actions/workflows/build.yml)
[![Build Android](https://img.shields.io/github/actions/workflow/status/metoushael/MeriseStudio/android.yml?style=flat-square&label=android)](https://github.com/metoushael/MeriseStudio/actions/workflows/android.yml)
[![Version](https://img.shields.io/github/v/release/metoushael/MeriseStudio?style=flat-square&label=version&color=AFAA9C)](https://github.com/metoushael/MeriseStudio/releases/latest)
[![Téléchargements](https://img.shields.io/github/downloads/metoushael/MeriseStudio/total?style=flat-square&label=t%C3%A9l%C3%A9chargements)](https://github.com/metoushael/MeriseStudio/releases)
[![Licence MIT](https://img.shields.io/badge/licence-MIT-4B5563?style=flat-square)](LICENSE)

![C++17](https://img.shields.io/badge/C%2B%2B17-1F1F1F?style=flat-square&logo=cplusplus&logoColor=white)
![Qt 6](https://img.shields.io/badge/Qt_6-41CD52?style=flat-square&logo=qt&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-064F8C?style=flat-square&logo=cmake&logoColor=white)

[Télécharger](#télécharger) · [Aperçu](#aperçu) · [Fonctionnalités](#fonctionnalités) · [Raccourcis](#raccourcis-utiles) · [Compiler](#compiler-depuis-les-sources) · [Contribuer](#contribuer)

<br>

<img src="docs/capture.png" alt="Interface de Merise Studio avec un schéma Merise 2 complet" width="900">
<br><sub>Exemple Merise 2 intégré : héritage (XT), association réflexive, association n-aire et identifiant relatif.</sub>

</div>

---

## Pourquoi Merise Studio ?

Merise Studio est un outil open source pensé pour les **étudiants, enseignants et développeurs** qui veulent concevoir leurs modèles **MCD, MLD, MPD, MCT et MOT** sans dépendre d'une licence propriétaire.

- **Gratuit et open source** (licence MIT), sans compte ni connexion requise.
- **Multiplateforme** : Windows, macOS, Linux et Android.
- **Bilingue français / anglais** : interface traduite intégralement et choix de la langue dès l'installateur Windows.
- **Pédagogique** : vérification automatique du modèle, rétro-ingénierie SQL, dépendances fonctionnelles, leçons et exercices corrigés.

---

## Télécharger

| Plateforme | Fichier | Source |
| --- | --- | --- |
| Windows (64 bits) | `MeriseStudio-Setup.exe` | [Dernière release](https://github.com/metoushael/MeriseStudio/releases/latest) |
| macOS 12+ (Intel & Apple Silicon) | `MeriseStudio-Mac.dmg` | [Dernière release](https://github.com/metoushael/MeriseStudio/releases/latest) |
| Linux (x86_64, archive recommandée) | `MeriseStudio-Linux-x86_64.tar.gz` (inclut `Lancer-Merise-Studio.sh`) | [Dernière release](https://github.com/metoushael/MeriseStudio/releases/latest) |
| Linux (x86_64, AppImage seule) | `MeriseStudio-Linux-x86_64.AppImage` | [Dernière release](https://github.com/metoushael/MeriseStudio/releases/latest) |
| Android 8+ (APK `arm64-v8a` / `armeabi-v7a`) | `MeriseStudio-Android-*.apk` | [Artefacts CI Android](https://github.com/metoushael/MeriseStudio/actions/workflows/android.yml) |

<details>
<summary><strong>Instructions au premier lancement</strong></summary>

Les binaires desktop ne sont pas encore signés par un certificat commercial.

- **Windows** : cliquez sur *Informations complémentaires* puis *Exécuter quand même*. L'installateur propose le choix de langue (**Français** / **English**) dès le démarrage.
- **macOS** : ouvrez *Réglages Système → Confidentialité et sécurité → Ouvrir quand même*.
- **Linux** (recommandé) : extrayez `MeriseStudio-Linux-x86_64.tar.gz` puis double-cliquez sur **`Lancer-Merise-Studio.sh`** (ou clic droit → *Exécuter comme un programme*). Le script rend automatiquement l'AppImage exécutable et bascule sur `--appimage-extract-and-run` si `libfuse2` est absent.
- **Linux** (ligne de commande) :
  ```bash
  chmod +x MeriseStudio-Linux-x86_64.AppImage
  ./MeriseStudio-Linux-x86_64.AppImage
  ```
- **Android** : téléchargez l'APK `arm64-v8a` (téléphones récents) ou `armeabi-v7a` (appareils plus anciens), puis autorisez l'installation depuis cette source.

</details>

---

## Aperçu

<div align="center">
<img src="docs/exemple.png" alt="MCD de gestion de commandes" width="840">
<br><sub>Un MCD classique de gestion de commandes : entités <code>CLIENT</code>, <code>COMMANDE</code>, <code>PRODUIT</code> et associations <code>PASSER</code> / <code>CONTENIR</code>.</sub>
</div>

---

## Fonctionnalités

### Modélisation Merise 2
- Diagrammes **MCD, MLD, MPD, MCT et MOT**.
- Associations binaires, **réflexives** et **n-aires**, **héritage (XT)**, **CIF**, contraintes et **identifiants relatifs**.
- Zone de travail **auto-extensible** avec sauts de page, grille complète, règles et mini-carte.
- Vérification du modèle (`F5`) avec erreurs, avertissements SQL et suggestions.
- Dictionnaire de données généré automatiquement et exportable en **CSV**.

### SQL Studio intégré
- Panneau **SQL en direct** ancré à droite par défaut (onglet avec *Propriétés*, *Calques* et *Historique*).
- **Auto-complétion** façon VS Code (`Ctrl+Espace` ou dès 2 caractères) : mots-clés, types, fonctions et noms des tables/entités/colonnes du schéma actif.
- **Auto-formatage** SQL (`Ctrl+Maj+F` ou bouton *Formater*).
- **6 thèmes d'éditeur** : Auto, Clair classique, VS Code Dark, Monokai, Dracula, Solarized Light.
- **Persistance garantie** : le script SQL est enregistré avec le projet (`.merise`) et n'est jamais effacé lors d'une conversion `SQL → MCD`, `SQL → MPD` ou d'un changement d'onglet.
- **Synchronisation bidirectionnelle** optionnelle (`Sync. auto SQL ↔ Schéma`) et diagnostic instantané avec saut à la ligne au clic.
- Support de **PostgreSQL**, **MySQL** et **SQLite** (import et export `.sql`).

### Calques et confort d'édition
- **Calques complets** : ajout, renommage, cases à cocher de visibilité, verrouillage, compteur d'éléments, isolation, tout afficher, affectation de sélection (formes et liens associés).
- Suppression contrôlée d'un calque non vide : déplacer le contenu vers un autre calque ou supprimer aussi ses formes.
- **Mode plein écran** (`F11` pour activer/quitter, `Échap` pour quitter) afin d'examiner de grands schémas sans distraction.
- Multi-onglets, glisser-déposer, guides d'alignement intelligents, alignement/distribution, groupement, annuler/rétablir, sauvegarde automatique et récupération après plantage.
- Exports **PNG**, **SVG** et **PDF** (page unique ou multi-pages).
- Thèmes clair, sombre et personnalisé (accent par défaut `#AFAA9C`), interface **FR / EN** complète.

### Normalisation et apprentissage
- Calcul des **dépendances fonctionnelles**, fermeture d'attributs, clés candidates et vérification des formes normales jusqu'à la **BCNF**.
- Leçons progressives, exercices corrigés, quiz, tutoriel interactif et glossaire.
- Mode enseignant pour créer et partager des exercices au format `.mex.json`.

### Application mobile Android
- Application native **Qt 6 / QML** située dans `mobile/`.
- Édition tactile de schémas Merise, validation, aperçu SQL et exercices accessibles hors ligne.
- Builds automatisés et signés pour `arm64-v8a` et `armeabi-v7a` via GitHub Actions.

---

## Premiers pas

1. Glissez deux **entités** sur la page (ex. `CLIENT` et `COMMANDE`).
2. Ajoutez une **association** et reliez-la aux entités.
3. Renseignez les attributs, les types, l'identifiant et les cardinalités dans **Propriétés**.
4. Appuyez sur **`F5`** pour vérifier la cohérence du modèle.
5. Appuyez sur **`F6`** (ou ouvrez l'onglet **SQL en direct**) pour générer et personnaliser le **MLD / SQL**.

---

## Raccourcis utiles

| Action | Raccourci |
| --- | --- |
| Nouveau / Ouvrir / Enregistrer | `Ctrl+N` / `Ctrl+O` / `Ctrl+S` |
| Annuler / Rétablir | `Ctrl+Z` / `Ctrl+Y` |
| Dupliquer / Supprimer | `Ctrl+D` / `Suppr` |
| Grouper / Dégrouper | `Ctrl+G` / `Ctrl+Maj+G` |
| Plein écran (schéma agrandi) | `F11` (`Échap` pour quitter) |
| Zoom + / - / 100 % / Ajuster | `Ctrl++` / `Ctrl+-` / `Ctrl+0` / `Ctrl+1` |
| Vérifier le MCD | `F5` |
| Générer MLD et SQL | `F6` |
| Auto-complétion SQL | `Ctrl+Espace` |
| Formater le SQL | `Ctrl+Maj+F` |
| Paramètres (et onglet Raccourcis) | `Ctrl+,` |

> Tous les raccourcis sont consultables et personnalisables dans *Aide → Raccourcis clavier…*

---

## Compiler depuis les sources

### Desktop (Linux, macOS, Windows)

Prérequis : **Qt 6** (`Widgets`, `Svg`, `Test`), **CMake 3.16+** et un compilateur **C++17**.

```bash
git clone https://github.com/metoushael/MeriseStudio.git
cd MeriseStudio
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

<details>
<summary><strong>Organisation du dépôt</strong></summary>

```text
src/app        fenêtre principale, menus, barres d'outils et mode plein écran
src/canvas     zone de dessin extensible, formes, liens, calques et exports
src/core       moteur Merise 2, parseur SQL, normalisation, traduction FR/EN, réglages
src/ui         SQL Studio, inspecteur, calques, paramètres, apprentissage et mode enseignant
mobile/        application Android native Qt 6 / QML et ses tests
packaging/     scripts de lancement Linux, icônes et fichier .desktop
tests/         tests unitaires C++17 et Qt Test
docs/          captures d'écran utilisées dans la documentation
```

</details>

---

## Contribuer

Les retours d'étudiants, d'enseignants et de développeurs sont les bienvenus :

- **Signaler un bug** : [ouvrez une issue](https://github.com/metoushael/MeriseStudio/issues) en précisant votre système d'exploitation, les étapes pour reproduire et, si possible, une capture d'écran.
- **Proposer une amélioration** : forkez le dépôt, créez une branche dédiée, puis ouvrez une *pull request*.

---

## Auteurs et licence

Créé par **Metoushela Walker** et **Digital Mind**.  
Distribué sous licence **[MIT](LICENSE)**.

<div align="center">

<br>

<a href="https://github.com/metoushael/MeriseStudio/graphs/contributors">
  <img src="https://contrib.rocks/image?repo=metoushael/MeriseStudio" alt="Contributeurs">
</a>

<br><br>

<sub>Si Merise Studio vous est utile, pensez à laisser une étoile au dépôt.</sub>

</div>
