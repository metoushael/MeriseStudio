#include "settingsdialog.h"
#include "../canvas/shapes.h"
#include "../core/i18n.h"

#include <QColorDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFontMetricsF>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonDocument>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QSettings>
#include <QVBoxLayout>

namespace merise {

// Live preview widget showing an Entity + Association + Link with active font & colors
class FontPreviewWidget : public QWidget
{
public:
    explicit FontPreviewWidget(QWidget* parent = nullptr)
        : QWidget(parent)
    {
        setMinimumHeight(140);
    }

    void setPreview(const AppSettings& s)
    {
        m_settings = s;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        const ThemePalette pal = m_settings.themeId == QStringLiteral("custom")
            ? m_settings.customPalette : themeById(m_settings.themeId);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), pal.pageBg);
        p.setPen(QPen(pal.pageBorder, 1));
        p.drawRect(rect().adjusted(0, 0, -1, -1));

        auto drawBox = [&](QRectF r, bool rounded, const QColor& hdr, const QColor& fill,
                           const QString& title, const QStringList& lines) {
            QFont f(m_settings.fontFamily);
            f.setPixelSize(qMax(9, m_settings.fontPixelSize));
            QFont b = f;
            b.setBold(true);
            const qreal hh = QFontMetricsF(f).height() + 12.0;
            const qreal lh = QFontMetricsF(f).height() + 4.0;
            QPainterPath path;
            path.addRoundedRect(r, rounded ? 12.0 : 3.0, rounded ? 12.0 : 3.0);
            p.fillPath(path, fill);
            p.save();
            p.setClipPath(path);
            p.fillRect(QRectF(r.left(), r.top(), r.width(), hh), hdr);
            p.restore();
            p.setPen(QPen(pal.shapeBorder, 1.3));
            p.drawPath(path);
            p.drawLine(QPointF(r.left(), r.top() + hh), QPointF(r.right(), r.top() + hh));
            p.setFont(b);
            p.setPen(pal.shapeText);
            p.drawText(QRectF(r.left(), r.top(), r.width(), hh), Qt::AlignCenter, title);
            qreal y = r.top() + hh + 5.0;
            for (const QString& ln : lines) {
                QFont fi = f;
                QString t = ln;
                if (t.startsWith('#')) { fi.setUnderline(true); t = t.mid(1); }
                p.setFont(fi);
                p.drawText(QRectF(r.left() + 10, y, r.width() - 16, lh), Qt::AlignVCenter | Qt::AlignLeft, t);
                y += lh;
            }
        };

        const qreal cy = height() / 2.0;
        const QRectF rEnt(28, cy - 46, 170, 92);
        const QRectF rAsc(width() - 198, cy - 34, 170, 68);
        p.setPen(QPen(pal.linkColor, 1.4));
        p.drawLine(QPointF(rEnt.right(), cy), QPointF(rAsc.left(), cy));
        QFont cf(m_settings.fontFamily);
        cf.setPixelSize(qMax(8, m_settings.fontPixelSize - 2));
        cf.setBold(true);
        p.setFont(cf);
        p.setPen(pal.cardColor);
        p.drawText(QRectF(rEnt.right() + 6, cy - 22, 40, 18), Qt::AlignLeft, QStringLiteral("0,N"));

        drawBox(rEnt, false, pal.entityHeader, pal.entityFill,
                QStringLiteral("CLIENT"), {QStringLiteral("#id_client : INT"), QStringLiteral("nom : VARCHAR")});
        drawBox(rAsc, true, pal.assocHeader, pal.assocFill,
                QStringLiteral("PASSER"), {QStringLiteral("date_cmd : DATE")});
    }

private:
    AppSettings m_settings;
};

SettingsDialog::SettingsDialog(QWidget* parent)
    : QDialog(parent), m_draft(SettingsManager::instance().settings())
{
    setWindowTitle(tr("Paramètres — Merise Studio"));
    resize(840, 600);

    auto* mainLay = new QVBoxLayout(this);
    auto* bodyLay = new QHBoxLayout;
    mainLay->addLayout(bodyLay, 1);

    m_nav = new QListWidget;
    m_nav->setFixedWidth(220);
    m_nav->setSpacing(4);
    m_nav->setUniformItemSizes(true);
    m_nav->setFrameShape(QFrame::StyledPanel);
    const QStringList navLabels = {
        tr("Apparence & Thèmes"),
        tr("Polices & Aperçu"),
        tr("Grille & Magnétisme"),
        tr("Page & Export"),
        tr("Raccourcis clavier"),
        tr("Sauvegarde & Langue")
    };
    for (const QString& lbl : navLabels) {
        auto* it = new QListWidgetItem(lbl, m_nav);
        it->setSizeHint(QSize(200, 36));
    }
    bodyLay->addWidget(m_nav);

    m_pages = new QStackedWidget;
    m_pages->addWidget(buildThemePage());
    m_pages->addWidget(buildFontPage());
    m_pages->addWidget(buildGridPage());
    m_pages->addWidget(buildPageExportPage());
    m_pages->addWidget(buildShortcutsPage());
    m_pages->addWidget(buildSaveLangPage());
    bodyLay->addWidget(m_pages, 1);

    connect(m_nav, &QListWidget::currentRowChanged, m_pages, &QStackedWidget::setCurrentIndex);
    m_nav->setCurrentRow(0);

    // Bottom button row
    auto* footer = new QHBoxLayout;
    auto* btnExport = new QPushButton(tr("Exporter…"));
    auto* btnImport = new QPushButton(tr("Importer…"));
    auto* btnReset = new QPushButton(tr("Valeurs par défaut"));
    footer->addWidget(btnExport);
    footer->addWidget(btnImport);
    footer->addWidget(btnReset);
    footer->addStretch();

    auto* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Apply | QDialogButtonBox::Cancel);
    box->button(QDialogButtonBox::Ok)->setText(tr("OK"));
    box->button(QDialogButtonBox::Apply)->setText(tr("Appliquer"));
    box->button(QDialogButtonBox::Cancel)->setText(tr("Annuler"));
    footer->addWidget(box);
    mainLay->addLayout(footer);

    connect(btnExport, &QPushButton::clicked, this, &SettingsDialog::exportConfig);
    connect(btnImport, &QPushButton::clicked, this, &SettingsDialog::importConfig);
    connect(btnReset, &QPushButton::clicked, this, [this]() {
        if (QMessageBox::question(this, tr("Réinitialiser"),
                tr("Restaurer tous les paramètres par défaut ?")) != QMessageBox::Yes) return;
        m_draft = AppSettings::fromJson(QJsonObject());
        loadDraftIntoWidgets();
    });
    connect(box->button(QDialogButtonBox::Apply), &QPushButton::clicked, this, [this]() { applyDraft(false); });
    connect(box, &QDialogButtonBox::accepted, this, [this]() { applyDraft(true); });
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);

    loadDraftIntoWidgets();
}

QWidget* SettingsDialog::buildThemePage()
{
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto* w = new QWidget;
    auto* lay = new QVBoxLayout(w);

    auto* themeBox = new QGroupBox(tr("Thème de l'interface et des schémas"));
    auto* tForm = new QFormLayout(themeBox);
    m_themeCombo = new QComboBox;
    for (const auto& th : builtInThemes()) {
        m_themeCombo->addItem(th.name, th.id);
    }
    m_themeCombo->addItem(tr("Personnalisé"), QStringLiteral("custom"));
    tForm->addRow(tr("Thème actif :"), m_themeCombo);

    m_sqlThemeCombo = new QComboBox;
    m_sqlThemeCombo->addItem(tr("Auto (thème actif)"), QStringLiteral("auto"));
    m_sqlThemeCombo->addItem(tr("Clair classique"), QStringLiteral("light"));
    m_sqlThemeCombo->addItem(QStringLiteral("VS Code Dark"), QStringLiteral("vscode_dark"));
    m_sqlThemeCombo->addItem(QStringLiteral("Monokai"), QStringLiteral("monokai"));
    m_sqlThemeCombo->addItem(QStringLiteral("Dracula"), QStringLiteral("dracula"));
    m_sqlThemeCombo->addItem(QStringLiteral("Solarized Light"), QStringLiteral("solarized_light"));
    tForm->addRow(tr("Thème de l'éditeur SQL :"), m_sqlThemeCombo);

    auto* btnClone = new QPushButton(tr("Copier ce thème vers « Personnalisé »"));
    m_customIsDark = new QCheckBox(tr("Le thème personnalisé est sombre"));
    tForm->addRow(QString(), btnClone);
    tForm->addRow(QString(), m_customIsDark);
    lay->addWidget(themeBox);

    auto* colorBox = new QGroupBox(tr("Couleurs du thème personnalisé (aucun bleu imposé)"));
    auto* grid = new QGridLayout(colorBox);
    grid->setHorizontalSpacing(14);
    grid->setVerticalSpacing(6);

    auto addColor = [&](int row, int col, const QString& label, std::function<QColor&(ThemePalette&)> getter) {
        auto* lbl = new QLabel(label);
        auto* btn = new QPushButton;
        btn->setMinimumWidth(90);
        btn->setCursor(Qt::PointingHandCursor);
        m_colorButtons.append({btn, getter});
        connect(btn, &QPushButton::clicked, this, [this, getter]() {
            if (m_draft.themeId != QStringLiteral("custom")) {
                m_draft.customPalette = themeById(m_draft.themeId);
                m_draft.customPalette.id = QStringLiteral("custom");
                m_draft.customPalette.name = tr("Personnalisé");
                m_draft.themeId = QStringLiteral("custom");
                m_themeCombo->setCurrentIndex(m_themeCombo->findData(QStringLiteral("custom")));
                m_customIsDark->setChecked(m_draft.customPalette.isDark);
            }
            QColor& target = getter(m_draft.customPalette);
            const QColor chosen = QColorDialog::getColor(target, this, tr("Choisir une couleur"));
            if (!chosen.isValid()) return;
            target = chosen;
            refreshColorButtons();
            if (m_fontPreview) m_fontPreview->setPreview(m_draft);
        });
        grid->addWidget(lbl, row, col * 2);
        grid->addWidget(btn, row, col * 2 + 1);
    };

    addColor(0, 0, tr("Accent principal :"),       [](ThemePalette& p) -> QColor& { return p.accent; });
    addColor(0, 1, tr("Sélection :"),              [](ThemePalette& p) -> QColor& { return p.selection; });
    addColor(1, 0, tr("Fond d'espace :"),          [](ThemePalette& p) -> QColor& { return p.workspaceBg; });
    addColor(1, 1, tr("Fond de page :"),           [](ThemePalette& p) -> QColor& { return p.pageBg; });
    addColor(2, 0, tr("Grille fine :"),            [](ThemePalette& p) -> QColor& { return p.gridMinor; });
    addColor(2, 1, tr("Grille principale :"),      [](ThemePalette& p) -> QColor& { return p.gridMajor; });
    addColor(3, 0, tr("En-tête Entité :"),         [](ThemePalette& p) -> QColor& { return p.entityHeader; });
    addColor(3, 1, tr("En-tête Association :"),    [](ThemePalette& p) -> QColor& { return p.assocHeader; });
    addColor(4, 0, tr("En-tête Table :"),          [](ThemePalette& p) -> QColor& { return p.tableHeader; });
    addColor(4, 1, tr("En-tête Opération :"),      [](ThemePalette& p) -> QColor& { return p.operationHeader; });
    addColor(5, 0, tr("Bordure formes :"),         [](ThemePalette& p) -> QColor& { return p.shapeBorder; });
    addColor(5, 1, tr("Texte formes :"),           [](ThemePalette& p) -> QColor& { return p.shapeText; });
    addColor(6, 0, tr("Liaisons :"),               [](ThemePalette& p) -> QColor& { return p.linkColor; });
    addColor(6, 1, tr("Cardinalités :"),           [](ThemePalette& p) -> QColor& { return p.cardColor; });
    addColor(7, 0, tr("Guides d'alignement :"),    [](ThemePalette& p) -> QColor& { return p.guideColor; });
    addColor(7, 1, tr("Poignées :"),               [](ThemePalette& p) -> QColor& { return p.handleColor; });
    lay->addWidget(colorBox);
    lay->addStretch();

    connect(m_themeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        m_draft.themeId = m_themeCombo->currentData().toString();
        refreshColorButtons();
        if (m_fontPreview) m_fontPreview->setPreview(m_draft);
    });
    connect(m_customIsDark, &QCheckBox::toggled, this, [this](bool on) {
        m_draft.customPalette.isDark = on;
        m_draft.customPalette.uiBg = on ? QColor("#232325") : QColor("#F4F4F5");
        m_draft.customPalette.uiPanelBg = on ? QColor("#2B2B2E") : QColor("#FFFFFF");
        m_draft.customPalette.uiHeaderBg = on ? QColor("#323236") : QColor("#EAECEF");
        m_draft.customPalette.uiBorder = on ? QColor("#414147") : QColor("#D4D4D8");
        m_draft.customPalette.textPrimary = on ? QColor("#F2F2F3") : QColor("#18181B");
        m_draft.customPalette.textSecondary = on ? QColor("#A6A6AD") : QColor("#52525B");
        m_draft.customPalette.hoverBg = on ? QColor("#3B3B40") : QColor("#E4E4E7");
        m_draft.customPalette.accentText = on ? QColor("#18181B") : QColor("#FFFFFF");
        m_draft.customPalette.cardBg = m_draft.customPalette.pageBg;
    });
    connect(btnClone, &QPushButton::clicked, this, [this]() {
        const QString id = m_themeCombo->currentData().toString();
        if (id != QStringLiteral("custom")) {
            m_draft.customPalette = themeById(id);
            m_draft.customPalette.id = QStringLiteral("custom");
            m_draft.customPalette.name = tr("Personnalisé");
            m_draft.themeId = QStringLiteral("custom");
            m_themeCombo->setCurrentIndex(m_themeCombo->findData(QStringLiteral("custom")));
            m_customIsDark->setChecked(m_draft.customPalette.isDark);
            refreshColorButtons();
        }
    });

    scroll->setWidget(w);
    return scroll;
}

QWidget* SettingsDialog::buildFontPage()
{
    auto* w = new QWidget;
    auto* lay = new QVBoxLayout(w);

    auto* box = new QGroupBox(tr("Police des diagrammes (en pixels pour parité Écran / PDF / PNG / SVG)"));
    auto* form = new QFormLayout(box);
    m_fontFamily = new QFontComboBox;
    m_fontPixelSize = new QSpinBox;
    m_fontPixelSize->setRange(9, 28);
    m_fontPixelSize->setSuffix(QStringLiteral(" px"));
    form->addRow(tr("Famille de police :"), m_fontFamily);
    form->addRow(tr("Taille (pixels) :"), m_fontPixelSize);
    lay->addWidget(box);

    auto* prevBox = new QGroupBox(tr("Aperçu en direct"));
    auto* pLay = new QVBoxLayout(prevBox);
    m_fontPreview = new FontPreviewWidget;
    pLay->addWidget(m_fontPreview);
    lay->addWidget(prevBox);
    lay->addStretch();

    auto updatePrev = [this]() {
        m_draft.fontFamily = m_fontFamily->currentFont().family();
        m_draft.fontPixelSize = m_fontPixelSize->value();
        m_fontPreview->setPreview(m_draft);
    };
    connect(m_fontFamily, &QFontComboBox::currentFontChanged, this, [updatePrev](const QFont&) { updatePrev(); });
    connect(m_fontPixelSize, QOverload<int>::of(&QSpinBox::valueChanged), this, [updatePrev](int) { updatePrev(); });

    return w;
}

QWidget* SettingsDialog::buildGridPage()
{
    auto* w = new QWidget;
    auto* lay = new QVBoxLayout(w);

    auto* gBox = new QGroupBox(tr("Grille"));
    auto* gForm = new QFormLayout(gBox);
    m_showGrid = new QCheckBox(tr("Afficher la grille sur la page"));
    m_gridSize = new QSpinBox;
    m_gridSize->setRange(5, 100);
    m_gridSize->setSuffix(QStringLiteral(" px"));
    m_gridStyle = new QComboBox;
    m_gridStyle->addItem(tr("Lignes"), int(GridStyle::Lines));
    m_gridStyle->addItem(tr("Points"), int(GridStyle::Dots));
    m_showPageShadow = new QCheckBox(tr("Afficher l'ombre de la feuille"));
    gForm->addRow(m_showGrid);
    gForm->addRow(tr("Espacement :"), m_gridSize);
    gForm->addRow(tr("Style :"), m_gridStyle);
    gForm->addRow(m_showPageShadow);
    lay->addWidget(gBox);

    auto* sBox = new QGroupBox(tr("Magnétisme & Guides d'alignement"));
    auto* sForm = new QFormLayout(sBox);
    m_snapToGrid = new QCheckBox(tr("Activer le magnétisme de la grille"));
    m_snapTarget = new QComboBox;
    m_snapTarget->addItem(tr("Coin supérieur gauche (bords alignés)"), int(SnapTarget::TopLeft));
    m_snapTarget->addItem(tr("Centre de la forme"), int(SnapTarget::Center));
    m_showSmartGuides = new QCheckBox(tr("Afficher les guides intelligents lors du déplacement"));
    m_guideTolerance = new QSpinBox;
    m_guideTolerance->setRange(2, 24);
    m_guideTolerance->setSuffix(QStringLiteral(" px"));
    sForm->addRow(m_snapToGrid);
    sForm->addRow(tr("Point d'aimantation :"), m_snapTarget);
    sForm->addRow(m_showSmartGuides);
    sForm->addRow(tr("Tolérance des guides :"), m_guideTolerance);
    lay->addWidget(sBox);
    lay->addStretch();

    return w;
}

QWidget* SettingsDialog::buildPageExportPage()
{
    auto* w = new QWidget;
    auto* lay = new QVBoxLayout(w);

    auto* pBox = new QGroupBox(tr("Format de page & export PDF"));
    auto* pForm = new QFormLayout(pBox);
    m_pageFormat = new QComboBox;
    m_pageFormat->addItem(QStringLiteral("A4 (210 × 297 mm)"), int(PageFormat::A4));
    m_pageFormat->addItem(QStringLiteral("A3 (297 × 420 mm)"), int(PageFormat::A3));
    m_pageFormat->addItem(QStringLiteral("Letter (216 × 279 mm)"), int(PageFormat::Letter));
    m_pageFormat->addItem(QStringLiteral("Legal (216 × 356 mm)"), int(PageFormat::Legal));
    m_pageFormat->addItem(tr("Personnalisé"), int(PageFormat::Custom));
    m_pageOrientation = new QComboBox;
    m_pageOrientation->addItem(tr("Paysage"), int(QPageLayout::Landscape));
    m_pageOrientation->addItem(tr("Portrait"), int(QPageLayout::Portrait));
    m_pageMargin = new QDoubleSpinBox; m_pageMargin->setRange(0, 60); m_pageMargin->setSuffix(QStringLiteral(" mm"));
    m_customW = new QDoubleSpinBox; m_customW->setRange(50, 2000); m_customW->setSuffix(QStringLiteral(" mm"));
    m_customH = new QDoubleSpinBox; m_customH->setRange(50, 2000); m_customH->setSuffix(QStringLiteral(" mm"));
    pForm->addRow(tr("Format :"), m_pageFormat);
    pForm->addRow(tr("Orientation :"), m_pageOrientation);
    pForm->addRow(tr("Marges :"), m_pageMargin);
    pForm->addRow(tr("Largeur personnalisée :"), m_customW);
    pForm->addRow(tr("Hauteur personnalisée :"), m_customH);
    lay->addWidget(pBox);

    auto* vBox = new QGroupBox(tr("Interface & affichage par défaut"));
    auto* vForm = new QFormLayout(vBox);
    m_showRulers = new QCheckBox(tr("Afficher les règles horizontale et verticale"));
    m_showMinimap = new QCheckBox(tr("Afficher la mini-carte"));
    m_toolbarShowText = new QCheckBox(tr("Afficher le texte sous les icônes de la barre d'outils"));
    vForm->addRow(m_showRulers);
    vForm->addRow(m_showMinimap);
    vForm->addRow(m_toolbarShowText);
    lay->addWidget(vBox);
    lay->addStretch();

    auto syncCustom = [this]() {
        const bool isCustom = m_pageFormat->currentData().toInt() == int(PageFormat::Custom);
        m_customW->setEnabled(isCustom);
        m_customH->setEnabled(isCustom);
    };
    connect(m_pageFormat, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [syncCustom](int) { syncCustom(); });

    return w;
}

QWidget* SettingsDialog::buildShortcutsPage()
{
    auto* w = new QWidget;
    auto* lay = new QVBoxLayout(w);

    auto* topRow = new QHBoxLayout;
    m_shortcutFilter = new QLineEdit;
    m_shortcutFilter->setPlaceholderText(tr("Rechercher une action…"));
    m_shortcutFilter->setClearButtonEnabled(true);
    auto* btnResetSc = new QPushButton(tr("Réinitialiser les raccourcis"));
    topRow->addWidget(m_shortcutFilter, 1);
    topRow->addWidget(btnResetSc);
    lay->addLayout(topRow);

    m_shortcutTable = new QTableWidget;
    m_shortcutTable->setColumnCount(4);
    m_shortcutTable->setHorizontalHeaderLabels({tr("Catégorie"), tr("Action"), tr("Raccourci"), tr("Défaut")});
    m_shortcutTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_shortcutTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_shortcutTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_shortcutTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_shortcutTable->verticalHeader()->setVisible(false);
    lay->addWidget(m_shortcutTable, 1);

    connect(m_shortcutFilter, &QLineEdit::textChanged, this, [this](const QString& q) {
        for (int r = 0; r < m_shortcutTable->rowCount(); ++r) {
            const bool match = q.isEmpty()
                || m_shortcutTable->item(r, 0)->text().contains(q, Qt::CaseInsensitive)
                || m_shortcutTable->item(r, 1)->text().contains(q, Qt::CaseInsensitive);
            m_shortcutTable->setRowHidden(r, !match);
        }
    });
    connect(btnResetSc, &QPushButton::clicked, this, [this]() {
        m_draft.shortcuts = defaultShortcutsMap();
        populateShortcutsTable();
    });

    return w;
}

QWidget* SettingsDialog::buildSaveLangPage()
{
    auto* w = new QWidget;
    auto* lay = new QVBoxLayout(w);

    auto* aBox = new QGroupBox(tr("Sauvegarde automatique et récupération"));
    auto* aForm = new QFormLayout(aBox);
    m_autoSave = new QCheckBox(tr("Activer la sauvegarde automatique"));
    m_autoSaveMinutes = new QSpinBox;
    m_autoSaveMinutes->setRange(1, 60);
    m_autoSaveMinutes->setSuffix(tr(" min"));
    m_crashRecovery = new QCheckBox(tr("Proposer la récupération après fermeture inattendue"));
    aForm->addRow(m_autoSave);
    aForm->addRow(tr("Intervalle :"), m_autoSaveMinutes);
    aForm->addRow(m_crashRecovery);
    lay->addWidget(aBox);

    auto* lBox = new QGroupBox(tr("Langue de l'interface"));
    auto* lForm = new QFormLayout(lBox);
    m_language = new QComboBox;
    m_language->addItem(QStringLiteral("Français"), QStringLiteral("fr"));
    m_language->addItem(QStringLiteral("English"), QStringLiteral("en"));
    lForm->addRow(tr("Langue :"), m_language);
    auto* note = new QLabel(tr("Redémarrez Merise Studio pour appliquer la nouvelle langue à tous les menus."));
    note->setWordWrap(true);
    lForm->addRow(note);
    lay->addWidget(lBox);
    lay->addStretch();

    return w;
}

void SettingsDialog::refreshColorButtons()
{
    ThemePalette pal = m_draft.themeId == QStringLiteral("custom")
        ? m_draft.customPalette : themeById(m_draft.themeId);
    for (int i = 0; i < m_colorButtons.size(); ++i) {
        QPushButton* btn = m_colorButtons[i].first;
        const QColor display = m_colorButtons[i].second(pal);
        const bool dark = display.lightnessF() < 0.55;
        btn->setText(display.name().toUpper());
        btn->setStyleSheet(QStringLiteral("background-color:%1;color:%2;border:1px solid #888;border-radius:3px;padding:3px 6px;font-weight:600;")
                           .arg(display.name(), dark ? QStringLiteral("#FFFFFF") : QStringLiteral("#111111")));
    }
}

void SettingsDialog::populateShortcutsTable()
{
    const auto defs = defaultShortcutDefinitions();
    m_shortcutTable->setRowCount(defs.size());
    for (int i = 0; i < defs.size(); ++i) {
        const auto& def = defs[i];
        auto* cat = new QTableWidgetItem(def.category);
        cat->setFlags(Qt::ItemIsEnabled);
        auto* lbl = new QTableWidgetItem(def.label);
        lbl->setFlags(Qt::ItemIsEnabled);
        lbl->setData(Qt::UserRole, def.id);
        auto* defItem = new QTableWidgetItem(def.defaultSequence);
        defItem->setFlags(Qt::ItemIsEnabled);

        auto* edit = new QKeySequenceEdit(QKeySequence(m_draft.shortcuts.value(def.id, def.defaultSequence)));
        edit->setMinimumWidth(140);
        connect(edit, &QKeySequenceEdit::keySequenceChanged, this, [this, id = def.id](const QKeySequence& seq) {
            m_draft.shortcuts.insert(id, seq.toString(QKeySequence::PortableText));
        });

        m_shortcutTable->setItem(i, 0, cat);
        m_shortcutTable->setItem(i, 1, lbl);
        m_shortcutTable->setCellWidget(i, 2, edit);
        m_shortcutTable->setItem(i, 3, defItem);
    }
}

void SettingsDialog::loadDraftIntoWidgets()
{
    m_themeCombo->setCurrentIndex(qMax(0, m_themeCombo->findData(m_draft.themeId)));
    if (m_sqlThemeCombo) {
        m_sqlThemeCombo->setCurrentIndex(qMax(0, m_sqlThemeCombo->findData(m_draft.sqlEditorTheme)));
    }
    m_customIsDark->setChecked(m_draft.customPalette.isDark);
    refreshColorButtons();

    m_fontFamily->setCurrentFont(QFont(m_draft.fontFamily));
    m_fontPixelSize->setValue(m_draft.fontPixelSize);
    if (m_fontPreview) m_fontPreview->setPreview(m_draft);

    m_showGrid->setChecked(m_draft.showGrid);
    m_gridSize->setValue(m_draft.gridSize);
    m_gridStyle->setCurrentIndex(qMax(0, m_gridStyle->findData(int(m_draft.gridStyle))));
    m_showPageShadow->setChecked(m_draft.showPageShadow);
    m_snapToGrid->setChecked(m_draft.snapToGrid);
    m_snapTarget->setCurrentIndex(qMax(0, m_snapTarget->findData(int(m_draft.snapTarget))));
    m_showSmartGuides->setChecked(m_draft.showSmartGuides);
    m_guideTolerance->setValue(m_draft.guideTolerance);

    m_pageFormat->setCurrentIndex(qMax(0, m_pageFormat->findData(int(m_draft.pageFormat))));
    m_pageOrientation->setCurrentIndex(qMax(0, m_pageOrientation->findData(int(m_draft.pageOrientation))));
    m_pageMargin->setValue(m_draft.pageMarginMm);
    m_customW->setValue(m_draft.customPageWidthMm);
    m_customH->setValue(m_draft.customPageHeightMm);
    const bool isCustom = (m_draft.pageFormat == PageFormat::Custom);
    m_customW->setEnabled(isCustom);
    m_customH->setEnabled(isCustom);

    m_showRulers->setChecked(m_draft.showRulers);
    m_showMinimap->setChecked(m_draft.showMinimap);
    m_toolbarShowText->setChecked(m_draft.toolbarShowText);

    populateShortcutsTable();

    m_autoSave->setChecked(m_draft.autoSaveEnabled);
    m_autoSaveMinutes->setValue(m_draft.autoSaveIntervalMinutes);
    m_crashRecovery->setChecked(m_draft.crashRecoveryEnabled);
    m_language->setCurrentIndex(qMax(0, m_language->findData(m_draft.language)));
}

void SettingsDialog::readWidgetsIntoDraft()
{
    m_draft.themeId = m_themeCombo->currentData().toString();
    if (m_sqlThemeCombo) m_draft.sqlEditorTheme = m_sqlThemeCombo->currentData().toString();
    m_draft.customPalette.isDark = m_customIsDark->isChecked();
    m_draft.fontFamily = m_fontFamily->currentFont().family();
    m_draft.fontPixelSize = m_fontPixelSize->value();
    m_draft.showGrid = m_showGrid->isChecked();
    m_draft.gridSize = m_gridSize->value();
    m_draft.gridStyle = GridStyle(m_gridStyle->currentData().toInt());
    m_draft.showPageShadow = m_showPageShadow->isChecked();
    m_draft.snapToGrid = m_snapToGrid->isChecked();
    m_draft.snapTarget = SnapTarget(m_snapTarget->currentData().toInt());
    m_draft.showSmartGuides = m_showSmartGuides->isChecked();
    m_draft.guideTolerance = m_guideTolerance->value();
    m_draft.pageFormat = PageFormat(m_pageFormat->currentData().toInt());
    m_draft.pageOrientation = QPageLayout::Orientation(m_pageOrientation->currentData().toInt());
    m_draft.pageMarginMm = m_pageMargin->value();
    m_draft.customPageWidthMm = m_customW->value();
    m_draft.customPageHeightMm = m_customH->value();
    m_draft.showRulers = m_showRulers->isChecked();
    m_draft.showMinimap = m_showMinimap->isChecked();
    m_draft.toolbarShowText = m_toolbarShowText->isChecked();
    m_draft.autoSaveEnabled = m_autoSave->isChecked();
    m_draft.autoSaveIntervalMinutes = m_autoSaveMinutes->value();
    m_draft.crashRecoveryEnabled = m_crashRecovery->isChecked();
    m_draft.language = m_language->currentData().toString();
}

void SettingsDialog::applyDraft(bool closeAfter)
{
    readWidgetsIntoDraft();

    // Detect shortcut conflicts
    QMap<QString, QString> used;
    QStringList conflicts;
    for (const auto& def : defaultShortcutDefinitions()) {
        const QString seq = m_draft.shortcuts.value(def.id).trimmed();
        if (seq.isEmpty()) continue;
        if (used.contains(seq)) {
            conflicts << tr("« %1 » : %2 ↔ %3").arg(seq, used[seq], def.label);
        } else {
            used.insert(seq, def.label);
        }
    }
    if (!conflicts.isEmpty()) {
        QMessageBox::warning(this, tr("Conflit de raccourcis"),
            tr("Les raccourcis suivants sont attribués plusieurs fois :\n• ") + conflicts.join(QStringLiteral("\n• ")));
    }

    const QString prevLang = SettingsManager::instance().settings().language;
    SettingsManager::instance().apply(m_draft, true);
    if (m_draft.language != prevLang) {
        QSettings(QStringLiteral("DigitalMind"), QStringLiteral("MeriseStudio"))
            .setValue(QStringLiteral("language/userChosen"), true);
        EnglishTranslator::applyLanguage(m_draft.language);
        QMessageBox::information(this, tr("Langue de l'interface"),
            tr("Redémarrez Merise Studio pour appliquer la nouvelle langue à tous les menus."));
    }
    if (closeAfter) accept();
}

void SettingsDialog::setCurrentPage(int index)
{
    if (!m_nav) return;
    if (index >= 0 && index < m_nav->count()) {
        m_nav->setCurrentRow(index);
    }
}

void SettingsDialog::exportConfig()
{
    readWidgetsIntoDraft();
    QString path = QFileDialog::getSaveFileName(this, tr("Exporter la configuration"),
        QStringLiteral("merise-studio-config.json"), tr("JSON (*.json)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible d'écrire le fichier."));
        return;
    }
    f.write(QJsonDocument(m_draft.toJson()).toJson(QJsonDocument::Indented));
}

void SettingsDialog::importConfig()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Importer une configuration"),
        QString(), tr("JSON (*.json)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de lire le fichier."));
        return;
    }
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        QMessageBox::warning(this, tr("Erreur"), tr("Fichier JSON invalide."));
        return;
    }
    m_draft = AppSettings::fromJson(doc.object());
    loadDraftIntoWidgets();
}

} // namespace merise
