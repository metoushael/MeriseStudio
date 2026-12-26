#pragma once

#include <QCoreApplication>
#include <QHash>
#include <QString>
#include <QTranslator>

namespace merise {

// Built-in lightweight FR -> EN translator so switching between French and English
// works everywhere (Windows, macOS, Linux) with zero dependency on external .qm files.
class EnglishTranslator : public QTranslator
{
public:
    explicit EnglishTranslator(QObject* parent = nullptr)
        : QTranslator(parent)
    {
        initTable();
    }

    bool isEmpty() const override { return false; }

    QString translate(const char* /*context*/, const char* sourceText,
                      const char* /*disambiguation*/ = nullptr, int /*n*/ = -1) const override
    {
        if (!sourceText) return {};
        const QString src = QString::fromUtf8(sourceText);
        auto it = m_map.constFind(src);
        if (it != m_map.constEnd()) return it.value();
        return {};
    }

    static void applyLanguage(const QString& langCode)
    {
        static EnglishTranslator* s_translator = nullptr;
        if (langCode.startsWith(QStringLiteral("en"), Qt::CaseInsensitive)) {
            if (!s_translator) {
                s_translator = new EnglishTranslator(qApp);
            }
            QCoreApplication::installTranslator(s_translator);
        } else if (s_translator) {
            QCoreApplication::removeTranslator(s_translator);
        }
    }

private:
    QHash<QString, QString> m_map;

    void add(const char* fr, const char* en)
    {
        m_map.insert(QString::fromUtf8(fr), QString::fromUtf8(en));
    }

    void initTable()
    {
        // Top-level menus
        add("&Fichier", "&File");
        add("&Édition", "&Edit");
        add("&Affichage", "&View");
        add("&Insertion", "&Insert");
        add("&Disposition", "&Arrange");
        add("&Modèle", "&Model");
        add("&Apprendre", "&Learn");
        add("&Fenêtre", "&Window");
        add("Ai&de", "&Help");

        // File menu
        add("Nouveau", "New");
        add("Ouvrir…", "Open…");
        add("Ouvrir...", "Open...");
        add("Fichiers récents", "Recent files");
        add("Effacer l'historique", "Clear history");
        add("Enregistrer", "Save");
        add("Enregistrer sous…", "Save as…");
        add("Exporter en PNG…", "Export to PNG…");
        add("Exporter en PDF…", "Export to PDF…");
        add("Exporter en SVG…", "Export to SVG…");
        add("Exporter en SQL…", "Export to SQL…");
        add("Fermer l'onglet", "Close tab");
        add("Quitter", "Quit");

        // Edit menu
        add("Annuler", "Undo");
        add("Rétablir", "Redo");
        add("Couper", "Cut");
        add("Copier", "Copy");
        add("Coller", "Paste");
        add("Dupliquer", "Duplicate");
        add("Supprimer", "Delete");
        add("Tout sélectionner", "Select all");
        add("Verrouiller / déverrouiller", "Lock / unlock");
        add("Grouper", "Group");
        add("Dégrouper", "Ungroup");
        add("Paramètres…", "Settings…");
        add("Paramètres — Merise Studio", "Settings — Merise Studio");

        // View menu
        add("Zoom +", "Zoom in");
        add("Zoom -", "Zoom out");
        add("Zoom 100 %", "Zoom 100%");
        add("Ajuster au contenu", "Fit to content");
        add("Centrer la vue sur le schéma", "Center view on diagram");
        add("Ajuster la page au contenu", "Fit page to content");
        add("Plein écran (Focus schéma)", "Fullscreen (Diagram focus)");
        add("Quitter le plein écran", "Exit fullscreen");
        add("Afficher la grille", "Show grid");
        add("Masquer la grille", "Hide grid");
        add("Règles", "Rulers");
        add("Mini-carte", "Minimap");
        add("Guides intelligents", "Smart guides");
        add("Thème rapide", "Quick theme");

        // Insert / Palette / Tools
        add("Sélection", "Select");
        add("Liaison", "Link");
        add("Flèche", "Arrow");
        add("Entité", "Entity");
        add("Association", "Association");
        add("Table MPD", "PDM Table");
        add("Événement", "Event");
        add("Opération", "Operation");
        add("Acteur", "Actor");
        add("Décision", "Decision");
        add("Rectangle", "Rectangle");
        add("Ellipse", "Ellipse");
        add("Texte", "Text");
        add("Héritage", "Inheritance");
        add("Synchronisation", "Synchronization");
        add("Contrainte", "Constraint");
        add("Filtrer les formes…", "Filter shapes…");
        add("Général", "General");

        // Arrange menu
        add("Aligner à gauche", "Align left");
        add("Aligner au centre", "Align center");
        add("Aligner à droite", "Align right");
        add("Aligner en haut", "Align top");
        add("Aligner au milieu", "Align middle");
        add("Aligner en bas", "Align bottom");
        add("Distribuer horizontalement", "Distribute horizontally");
        add("Distribuer verticalement", "Distribute vertically");
        add("Même largeur", "Same width");
        add("Même hauteur", "Same height");
        add("Même taille", "Same size");
        add("Taille automatique", "Auto size");
        add("Premier plan", "Bring to front");
        add("Arrière-plan", "Send to back");
        add("Avancer", "Bring forward");
        add("Reculer", "Send backward");
        add("Auto-disposition", "Auto-layout");

        // Model menu
        add("Vérifier le MCD", "Check CDM");
        add("Générer MLD & SQL…", "Generate LDM & SQL…");
        add("Dictionnaire de données…", "Data dictionary…");
        add("Importer du SQL…", "Import SQL…");
        add("Normalisation & Dépendances fonctionnelles…", "Normalization & Functional dependencies…");
        add("Charger l'exemple E-commerce", "Load E-commerce example");
        add("Charger l'exemple Merise 2 complet", "Load complete Merise 2 example");

        // Window / Docks
        add("Formes", "Shapes");
        add("Propriétés", "Properties");
        add("Calques", "Layers");
        add("Historique", "History");
        add("SQL en direct", "Live SQL");
        add("Barre principale", "Main toolbar");
        add("Onglet suivant", "Next tab");
        add("Onglet précédent", "Previous tab");

        // Help menu & About
        add("Raccourcis clavier…", "Keyboard shortcuts…");
        add("À propos de Merise Studio…", "About Merise Studio…");
        add("À propos de Merise Studio", "About Merise Studio");
        add("À propos de Qt…", "About Qt…");
        add("Présentation", "Overview");
        add("Sources & Licences", "Sources & Licenses");

        // Settings dialog
        add("Apparence & Thèmes", "Appearance & Themes");
        add("Polices & Aperçu", "Fonts & Preview");
        add("Grille & Magnétisme", "Grid & Snap");
        add("Page & Export", "Page & Export");
        add("Raccourcis clavier", "Keyboard shortcuts");
        add("Sauvegarde & Langue", "Autosave & Language");
        add("Exporter…", "Export…");
        add("Importer…", "Import…");
        add("Valeurs par défaut", "Defaults");
        add("Appliquer", "Apply");
        add("Réinitialiser", "Reset");
        add("Thème de l'interface et des schémas", "UI and diagram theme");
        add("Thème actif :", "Active theme:");
        add("Personnalisé", "Custom");
        add("Copier ce thème vers « Personnalisé »", "Copy theme to Custom");
        add("Le thème personnalisé est sombre", "Custom theme is dark");
        add("Couleurs du thème personnalisé (aucun bleu imposé)", "Custom theme colors");
        add("Accent principal :", "Primary accent:");
        add("Sélection :", "Selection:");
        add("Fond d'espace :", "Workspace background:");
        add("Fond de page :", "Page background:");
        add("Grille fine :", "Minor grid:");
        add("Grille principale :", "Major grid:");
        add("En-tête Entité :", "Entity header:");
        add("En-tête Association :", "Association header:");
        add("En-tête Table :", "Table header:");
        add("En-tête Opération :", "Operation header:");
        add("Bordure formes :", "Shape border:");
        add("Texte formes :", "Shape text:");
        add("Liaisons :", "Links:");
        add("Cardinalités :", "Cardinalities:");
        add("Guides d'alignement :", "Alignment guides:");
        add("Poignées :", "Handles:");
        add("Police des diagrammes (en pixels pour parité Écran / PDF / PNG / SVG)", "Diagram font (pixels for Screen / PDF / PNG / SVG parity)");
        add("Famille de police :", "Font family:");
        add("Taille (pixels) :", "Size (pixels):");
        add("Aperçu en direct", "Live preview");
        add("Grille", "Grid");
        add("Afficher la grille sur la page", "Show grid on page");
        add("Espacement :", "Spacing:");
        add("Style :", "Style:");
        add("Lignes", "Lines");
        add("Points", "Dots");
        add("Afficher l'ombre de la feuille", "Show page shadow");
        add("Magnétisme & Guides d'alignement", "Snap & Alignment guides");
        add("Activer le magnétisme de la grille", "Enable snap to grid");
        add("Point d'aimantation :", "Snap target:");
        add("Coin supérieur gauche (bords alignés)", "Top-left corner (aligned edges)");
        add("Centre de la forme", "Shape center");
        add("Afficher les guides intelligents lors du déplacement", "Show smart guides while dragging");
        add("Tolérance des guides :", "Guide tolerance:");
        add("Format de page & export PDF", "Page format & PDF export");
        add("Format :", "Format:");
        add("Orientation :", "Orientation:");
        add("Paysage", "Landscape");
        add("Portrait", "Portrait");
        add("Marges :", "Margins:");
        add("Largeur personnalisée :", "Custom width:");
        add("Hauteur personnalisée :", "Custom height:");
        add("Interface & affichage par défaut", "Default UI & display");
        add("Afficher les règles horizontale et verticale", "Show horizontal and vertical rulers");
        add("Afficher la mini-carte", "Show minimap");
        add("Afficher le texte sous les icônes de la barre d'outils", "Show text under toolbar icons");
        add("Rechercher une action…", "Search actions…");
        add("Réinitialiser les raccourcis", "Reset shortcuts");
        add("Catégorie", "Category");
        add("Action", "Action");
        add("Raccourci", "Shortcut");
        add("Défaut", "Default");
        add("Sauvegarde automatique et récupération", "Autosave & crash recovery");
        add("Activer la sauvegarde automatique", "Enable autosave");
        add("Intervalle :", "Interval:");
        add("Proposer la récupération après fermeture inattendue", "Offer recovery after unexpected close");
        add("Langue de l'interface", "Interface language");
        add("Langue :", "Language:");
        add("Éditeur SQL :", "SQL Editor:");
        add("Thème de l'éditeur SQL :", "SQL editor theme:");
        add("Redémarrez Merise Studio pour appliquer la nouvelle langue à tous les menus.",
            "Restart Merise Studio to apply the new language to all menus.");
        add("La traduction anglaise complète est intégrée.",
            "Full English translation is built-in.");

        // SQL editor
        add("Aperçu direct", "Live preview");
        add("Sync auto", "Auto sync");
        add("Maj SQL", "Refresh SQL");
        add("Schéma → SQL", "Schema → SQL");
        add("Formater", "Format");
        add("Analyser", "Analyze");
        add("SQL → MPD (Tables)", "SQL → PDM (Tables)");
        add("SQL → MPD", "SQL → PDM");
        add("SQL → MCD", "SQL → CDM");
        add("Ouvrir .sql", "Open .sql");
        add("Enregistrer .sql", "Save .sql");
        add("Niveau", "Level");
        add("Ligne", "Line");
        add("Diagnostic", "Diagnostic");
        add("Suggestion", "Suggestion");
        add("Prêt.", "Ready.");
        add("Erreur", "Error");
        add("Conseil", "Warning");
        add("Info", "Info");
        add("SQL copié dans le presse-papiers.", "SQL copied to clipboard.");
        add("SQL formaté.", "SQL formatted.");
        add("Auto (thème)", "Auto (theme)");
        add("Clair", "Light");
        add("VS Code Dark", "VS Code Dark");
        add("Monokai", "Monokai");
        add("Dracula", "Dracula");
        add("Solarized Light", "Solarized Light");
        add("Import SQL impossible", "SQL import failed");
        add("Aucun document actif.", "No active document.");
        add("Générer le script SQL depuis le schéma actif.", "Generate SQL script from active diagram.");
        add("Formater automatiquement le script SQL (Ctrl+Maj+F).", "Auto-format SQL script (Ctrl+Shift+F).");
        add("Vérifier la syntaxe SQL et lister les erreurs expliquées.", "Check SQL syntax and list diagnostics.");
        add("Met à jour le schéma automatiquement quand le SQL est valide.", "Auto-updates diagram when SQL is valid.");
        add("Régénère automatiquement le SQL dès que le schéma change.", "Auto-regenerates SQL when diagram changes.");

        // Layers panel
        add("Les calques organisent vos formes (ex: Fond, Métier, Notes).", "Layers organize your shapes (e.g. Base, Business, Notes).");
        add("Ajouter un calque", "Add layer");
        add("+ Calque", "+ Layer");
        add("Supprimer le calque", "Delete layer");
        add("Suppr.", "Delete");
        add("Renommer", "Rename");
        add("Renommer le calque", "Rename layer");
        add("Afficher / masquer le calque", "Show / hide layer");
        add("Verrouiller / déverrouiller le calque", "Lock / unlock layer");
        add("Verrouiller", "Lock");
        add("Isoler", "Isolate");
        add("Tout afficher", "Show all");
        add("Affecter", "Assign");
        add("Affecter sélection", "Assign selection");
        add("Déplacer les formes sélectionnées vers le calque actif", "Move selected shapes to the active layer");
        add(" [verrouillé]", " [locked]");
        add(" [masqué]", " [hidden]");
        add("Nom :", "Name:");
        add("Fermer", "Close");

        // Exports & PDF options
        add("Export PDF", "PDF Export");
        add("Le schéma est vide.", "The diagram is empty.");
        add("Options d'export PDF", "PDF export options");
        add("Comment exporter l'ensemble du schéma en PDF ?", "How would you like to export the full diagram to PDF?");
        add("Ajuster tout le schéma sur une seule page", "Fit the entire diagram onto a single page");
        add("Exporter en PDF", "Export to PDF");
        add("Document PDF (*.pdf)", "PDF Document (*.pdf)");
        add("Échec de l'export PDF.", "PDF export failed.");
        add("1 page", "1 page");
        add("Schéma recentré sur la page.", "Diagram recentered on page.");

        // New Desktop strings (Fullscreen, SQL Studio, Layers dialogs)
        add("Plein écran", "Fullscreen");
        add("Agrandir le schéma en plein écran (F11 / Échap)", "Expand diagram fullscreen (F11 / Esc)");
        add("Mode plein écran actif (F11 ou Échap pour quitter).", "Fullscreen mode active (F11 or Esc to exit).");
        add("Mode normal restauré.", "Normal view restored.");
        add("Thème de l'éditeur SQL :", "SQL editor theme:");
        add("Auto (thème actif)", "Auto (active theme)");
        add("Clair classique", "Classic Light");
        add("Thème visuel de l'éditeur SQL.", "Visual theme for the SQL editor.");
        add("Indenter et mettre en forme le SQL (Ctrl+Maj+F).", "Indent and format SQL (Ctrl+Shift+F).");
        add("Sync. auto SQL ↔ Schéma", "Auto sync SQL <-> Diagram");
        add("Prêt. (Ctrl+Espace : suggestions)", "Ready. (Ctrl+Space: autocomplete)");
        add("Synchronisé SQL → MPD (%1 table(s)).", "Synced SQL -> PDM (%1 table(s)).");
        add("Import MPD réussi (%1 tables). Script SQL conservé.", "PDM import succeeded (%1 tables). SQL script preserved.");
        add("Import MCD réussi (%1 tables converties). Script SQL conservé.", "CDM import succeeded (%1 tables converted). SQL script preserved.");
        add("Rétro-ingénierie : détecte les tables associatives et génère un MCD.", "Reverse engineering: detects associative tables and builds a CDM.");
        add("Déplacer vers un autre calque", "Move to another layer");
        add("Supprimer aussi les formes", "Also delete shapes");
        add("Au moins un calque doit être conservé.", "At least one layer must be kept.");
        add("Calque %1", "Layer %1");
        add("Sélectionnez d'abord une ou plusieurs formes sur le schéma.", "Select one or more shapes on the diagram first.");
        add("Le calque « %1 » contient %2 forme(s). Que faire de son contenu ?", "Layer \"%1\" contains %2 shape(s). What should happen to its contents?");
        add("Synchronisation bidirectionnelle : le SQL valide met à jour le schéma, et les modifications du schéma mettent à jour le SQL uniquement si vous n'avez pas saisi de script personnalisé.",
            "Two-way sync: valid SQL updates the diagram, and diagram edits update SQL only when no custom script has been entered.");
    }
};

} // namespace merise
