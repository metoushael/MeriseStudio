<div align="center">

<img src="https://capsule-render.vercel.app/api?type=waving&color=0:1F1F1F,100:D97706&height=200&section=header&text=Merise%20Studio&fontSize=58&fontColor=FFFFFF&fontAlignY=38&desc=Modelisez.%20Verifiez.%20Comprenez.&descAlignY=60" alt="Bannière Merise Studio" width="100%">

<img src="logo/merise-studio-icone.svg" alt="Merise Studio" width="360">

**Apprendre et pratiquer Merise, gratuitement, sur Windows, macOS et Linux.**

<img src="https://readme-typing-svg.demolab.com?font=Fira+Code&size=22&pause=1200&color=D97706&center=true&vCenter=true&width=600&lines=Dessinez+vos+MCD;G%C3%A9n%C3%A9rez+le+MLD+et+le+SQL;Apprenez+Merise+pas+%C3%A0+pas" alt="Fonctions principales">

[![Build](https://img.shields.io/github/actions/workflow/status/UTILISATEUR/MeriseStudio/build.yml?style=for-the-badge&label=build)](https://github.com/UTILISATEUR/MeriseStudio/actions)
[![Version](https://img.shields.io/github/v/release/UTILISATEUR/MeriseStudio?style=for-the-badge&label=version&color=D97706)](https://github.com/UTILISATEUR/MeriseStudio/releases/latest)
[![Téléchargements](https://img.shields.io/github/downloads/UTILISATEUR/MeriseStudio/total?style=for-the-badge&label=t%C3%A9l%C3%A9chargements)](https://github.com/UTILISATEUR/MeriseStudio/releases)
[![Étoiles](https://img.shields.io/github/stars/UTILISATEUR/MeriseStudio?style=for-the-badge&label=%C3%A9toiles)](https://github.com/UTILISATEUR/MeriseStudio/stargazers)

![C++](https://img.shields.io/badge/C%2B%2B17-1F1F1F?style=for-the-badge&logo=cplusplus&logoColor=white)
![Qt](https://img.shields.io/badge/Qt_6-41CD52?style=for-the-badge&logo=qt&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-064F8C?style=for-the-badge&logo=cmake&logoColor=white)

[Télécharger](#télécharger) · [Fonctionnalités](#fonctionnalités) · [Premiers pas](#premiers-pas) · [Contribuer](#contribuer)

<img src="docs/capture.png" alt="Interface de Merise Studio" width="900">

</div>

---

## Pourquoi Merise Studio ?

Tous les étudiants n'ont pas de licence Microsoft Visio. Merise Studio leur offre un outil de bureau en français pour dessiner leurs modèles, les vérifier et comprendre le passage à la base de données.

## Aperçu

<div align="center">
<img src="docs/exemple.png" alt="Un MCD de gestion de commandes" width="900">
<br><em>Un MCD simple : clients, commandes et produits.</em>
</div>

## Télécharger

| Système | Fichier |
| --- | --- |
| Windows (64 bits) | `MeriseStudio-Setup.exe` |
| macOS 12+ (Intel et Apple Silicon) | `MeriseStudio-Mac.dmg` |
| Linux (x86_64) | `MeriseStudio-Linux-x86_64.AppImage` |

**[Dernière version](https://github.com/UTILISATEUR/MeriseStudio/releases/latest)**

<details>
<summary>Au premier lancement</summary>

L'application n'est pas signée par un éditeur certifié.

- **Windows** : *Informations complémentaires* puis *Exécuter quand même*.
- **macOS** : *Réglages Système → Confidentialité et sécurité → Ouvrir quand même*.
- **Linux** : `chmod +x MeriseStudio-Linux-x86_64.AppImage`, puis lancez le fichier.

</details>

## Fonctionnalités

### Modélisation
- MCD, MLD, MPD, MCT et MOT
- Associations binaires, réflexives et n-aires, héritage, CIF, identifiants relatifs
- Vérification du modèle avec suggestions
- Dictionnaire de données exportable en CSV

### SQL et normalisation
- Génération pour PostgreSQL, MySQL et SQLite
- Rétro-ingénierie SQL vers MCD ou MPD
- Dépendances fonctionnelles, clés candidates, formes normales jusqu'à la BCNF

### Apprentissage
- Leçons progressives, exercices corrigés, quiz, tutoriel et glossaire
- Mode enseignant pour créer et partager des exercices (`.mex.json`)

### Confort
- Panneaux ancrables, onglets, règles, mini-carte
- Glisser-déposer, guides d'alignement, menus au clic droit, annuler et rétablir
- Thèmes, couleurs et raccourcis personnalisables
- Export PNG, PDF et SVG, sauvegarde automatique

## Premiers pas

1. Glissez deux **entités** sur la page.
2. Ajoutez une **association** et reliez-la aux entités.
3. Renseignez les attributs, l'identifiant et les cardinalités dans **Propriétés**.
4. Lancez la **vérification** du modèle.
5. Générez le **MLD** et le **SQL**.

## Compiler depuis les sources

Prérequis : Qt 6 (Widgets, Svg, Test), CMake 3.16+ et un compilateur C++17.

```bash
git clone https://github.com/UTILISATEUR/MeriseStudio.git
cd MeriseStudio
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

<details>
<summary>Organisation du code</summary>

```text
src/app      fenêtre principale
src/canvas   zone de dessin et formes
src/core     règles Merise, SQL, normalisation, réglages
src/ui       panneaux et boîtes de dialogue
tests        tests automatisés
```

</details>

## Contribuer

Les retours d'étudiants et d'enseignants sont précieux.

- **Un bug ?** [Ouvrez une issue](https://github.com/UTILISATEUR/MeriseStudio/issues) avec votre système, les étapes et une capture.
- **Une amélioration ?** Forkez, créez une branche, puis proposez une *pull request*.

## Auteurs

Créé par **Metoushela Walker** et **Digital Mind**.

<div align="center">

**Si Merise Studio vous aide, laissez une étoile au dépôt !**

</div>

## Contributeurs

<div align="center">

<a href="https://github.com/UTILISATEUR/MeriseStudio/graphs/contributors">
  <img src="https://contrib.rocks/image?repo=UTILISATEUR/MeriseStudio" alt="Contributeurs">
</a>

<img src="https://capsule-render.vercel.app/api?type=waving&color=0:1F1F1F,100:D97706&height=120&section=footer" alt="" width="100%">

</div>
