#pragma once

#include <QByteArray>
#include <QColor>
#include <QFont>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QMarginsF>
#include <QObject>
#include <QPageLayout>
#include <QPageSize>
#include <QPalette>
#include <QSizeF>
#include <QString>
#include <QStringList>

namespace merise {

enum class GridStyle {
    Lines = 0,
    Dots = 1
};

enum class SnapTarget {
    TopLeft = 0,
    Center = 1
};

enum class PageFormat {
    A4 = 0,
    A3 = 1,
    Letter = 2,
    Legal = 3,
    Custom = 4
};

struct ThemePalette {
    QString id;
    QString name;
    bool isDark = false;

    // UI chrome
    QColor uiBg;
    QColor uiPanelBg;
    QColor uiHeaderBg;
    QColor uiBorder;
    QColor textPrimary;
    QColor textSecondary;
    QColor accent;
    QColor accentText;
    QColor selection;
    QColor hoverBg;

    // Canvas
    QColor workspaceBg;
    QColor pageBg;
    QColor pageBorder;
    QColor gridMinor;
    QColor gridMajor;
    QColor rulerBg;
    QColor rulerText;
    QColor rulerTick;
    QColor guideColor;
    QColor handleColor;

    // Diagram shapes
    QColor shapeBorder;
    QColor shapeText;
    QColor entityHeader;
    QColor entityFill;
    QColor assocHeader;
    QColor assocFill;
    QColor tableHeader;
    QColor tableFill;
    QColor eventFill;
    QColor operationHeader;
    QColor operationFill;
    QColor actorFill;
    QColor decisionFill;
    QColor generalFill;
    QColor linkColor;
    QColor cardColor;
    QColor cardBg;

    QJsonObject toJson() const;
    static ThemePalette fromJson(const QJsonObject& obj, const ThemePalette& fallback);
};

struct AppSettings {
    // Appearance
    QString themeId = QStringLiteral("light_neutral");
    ThemePalette customPalette;

    // Typography (strictly pixelSize for exact Screen / PNG / SVG / PDF parity!)
    QString fontFamily = QStringLiteral("Segoe UI");
    int fontPixelSize = 13;

    // Grid & Snap
    bool showGrid = true;
    int gridSize = 20;
    GridStyle gridStyle = GridStyle::Lines;
    bool showPageShadow = true;

    bool snapToGrid = true;
    SnapTarget snapTarget = SnapTarget::TopLeft;
    bool showSmartGuides = true;
    int guideTolerance = 6;

    // Viewport overlays
    bool showRulers = true;
    bool showMinimap = true;

    // Page & Export
    PageFormat pageFormat = PageFormat::A4;
    QPageLayout::Orientation pageOrientation = QPageLayout::Landscape;
    double pageMarginMm = 12.0;
    double customPageWidthMm = 297.0;
    double customPageHeightMm = 210.0;

    // Autosave & Recovery
    bool autoSaveEnabled = true;
    int autoSaveIntervalMinutes = 2;
    bool crashRecoveryEnabled = true;

    // Language
    QString language = QStringLiteral("fr");

    // SQL Editor theme ("auto", "light", "vscode_dark", "monokai", "dracula", "solarized_light")
    QString sqlEditorTheme = QStringLiteral("auto");

    // Keyboard shortcuts (actionId -> portable key sequence string)
    QMap<QString, QString> shortcuts;

    // UI toolbar preference
    bool toolbarShowText = false;

    QJsonObject toJson() const;
    static AppSettings fromJson(const QJsonObject& obj);

    QSizeF pageSizePixels(double dpi = 96.0) const;
    QPageLayout pageLayout() const;
    QFont shapeFont(bool bold = false) const;
    QFont cardFont() const;
};

struct ShortcutDefinition {
    QString id;
    QString category;
    QString label;
    QString defaultSequence;
};

QList<ThemePalette> builtInThemes();
ThemePalette themeById(const QString& id);
QList<ShortcutDefinition> defaultShortcutDefinitions();
QMap<QString, QString> defaultShortcutsMap();

class SettingsManager : public QObject
{
    Q_OBJECT
public:
    static SettingsManager& instance();

    const AppSettings& settings() const { return m_settings; }
    AppSettings& mutableSettings() { return m_settings; }

    ThemePalette activePalette() const;
    QString shortcut(const QString& actionId) const;
    QPalette buildPalette() const;
    QString buildStyleSheet() const;

    void apply(const AppSettings& next, bool persist = true);
    void setTheme(const QString& themeId);
    void setShowGrid(bool on);
    void setSnapToGrid(bool on);
    void setShowRulers(bool on);
    void setShowMinimap(bool on);
    void setShowSmartGuides(bool on);

    void load();
    void save() const;
    void resetDefaults();

    // Persistence of window layout & recent files
    QStringList recentFiles() const;
    void addRecentFile(const QString& path);
    void clearRecentFiles();

    void saveWindowState(const QByteArray& geometry, const QByteArray& state) const;
    QByteArray loadWindowGeometry() const;
    QByteArray loadWindowState() const;

signals:
    void settingsChanged();

private:
    explicit SettingsManager(QObject* parent = nullptr);
    AppSettings m_settings;
};

} // namespace merise
