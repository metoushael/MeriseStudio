#pragma once

#include "../core/settings.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QFontComboBox>
#include <QLineEdit>
#include <QListWidget>
#include <QPair>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <functional>

namespace merise {

class SettingsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit SettingsDialog(QWidget* parent = nullptr);
    void setCurrentPage(int index);

private:
    AppSettings m_draft;
    QListWidget* m_nav = nullptr;
    QStackedWidget* m_pages = nullptr;

    // Appearance & theme
    QComboBox* m_themeCombo = nullptr;
    QComboBox* m_sqlThemeCombo = nullptr;
    QCheckBox* m_customIsDark = nullptr;
    QList<QPair<QPushButton*, std::function<QColor&(ThemePalette&)>>> m_colorButtons;

    // Typography
    QFontComboBox* m_fontFamily = nullptr;
    QSpinBox* m_fontPixelSize = nullptr;
    class FontPreviewWidget* m_fontPreview = nullptr;

    // Grid & Snap
    QCheckBox* m_showGrid = nullptr;
    QSpinBox* m_gridSize = nullptr;
    QComboBox* m_gridStyle = nullptr;
    QCheckBox* m_showPageShadow = nullptr;
    QCheckBox* m_snapToGrid = nullptr;
    QComboBox* m_snapTarget = nullptr;
    QCheckBox* m_showSmartGuides = nullptr;
    QSpinBox* m_guideTolerance = nullptr;

    // Page & Viewport
    QComboBox* m_pageFormat = nullptr;
    QComboBox* m_pageOrientation = nullptr;
    QDoubleSpinBox* m_pageMargin = nullptr;
    QDoubleSpinBox* m_customW = nullptr;
    QDoubleSpinBox* m_customH = nullptr;
    QCheckBox* m_showRulers = nullptr;
    QCheckBox* m_showMinimap = nullptr;
    QCheckBox* m_toolbarShowText = nullptr;

    // Shortcuts
    QLineEdit* m_shortcutFilter = nullptr;
    QTableWidget* m_shortcutTable = nullptr;

    // Autosave & Language
    QCheckBox* m_autoSave = nullptr;
    QSpinBox* m_autoSaveMinutes = nullptr;
    QCheckBox* m_crashRecovery = nullptr;
    QComboBox* m_language = nullptr;

    QWidget* buildThemePage();
    QWidget* buildFontPage();
    QWidget* buildGridPage();
    QWidget* buildPageExportPage();
    QWidget* buildShortcutsPage();
    QWidget* buildSaveLangPage();

    void loadDraftIntoWidgets();
    void readWidgetsIntoDraft();
    void refreshColorButtons();
    void populateShortcutsTable();
    void applyDraft(bool closeAfter);
    void exportConfig();
    void importConfig();
};

} // namespace merise
