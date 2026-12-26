#pragma once

#include "../canvas/diagram.h"
#include "../core/icons.h"
#include "../core/settings.h"

#include <QAction>
#include <QDockWidget>
#include <QLabel>
#include <QList>
#include <QMainWindow>
#include <QMap>
#include <QMenu>
#include <QPair>
#include <QPointer>
#include <QTabWidget>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QUndoStack>
#include <functional>

namespace merise {

class PaletteWidget;
class PropertiesPanel;
class LayersPanel;
class HistoryPanel;
class SqlStudioWidget;

struct DocumentTab {
    QWidget* container = nullptr;
    DiagramScene* scene = nullptr;
    DiagramView* view = nullptr;
    RulerWidget* hRuler = nullptr;
    RulerWidget* vRuler = nullptr;
    QWidget* corner = nullptr;
    QString filePath;
    QString autosaveId;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* e) override;

private:
    QTabWidget* m_tabs = nullptr;
    QList<DocumentTab> m_docs;

    QToolBar* m_toolbar = nullptr;
    QMenu* m_recentMenu = nullptr;

    // Dock panels
    QDockWidget* m_dockPalette = nullptr;
    QDockWidget* m_dockProperties = nullptr;
    QDockWidget* m_dockLayers = nullptr;
    QDockWidget* m_dockHistory = nullptr;
    QDockWidget* m_dockMinimap = nullptr;
    QDockWidget* m_dockSql = nullptr;

    PaletteWidget* m_palette = nullptr;
    PropertiesPanel* m_properties = nullptr;
    LayersPanel* m_layers = nullptr;
    HistoryPanel* m_history = nullptr;
    MinimapWidget* m_minimap = nullptr;
    SqlStudioWidget* m_sqlDock = nullptr;

    // Status bar widgets
    QLabel* m_statusMsg = nullptr;
    QLabel* m_statusCoords = nullptr;
    QLabel* m_statusSel = nullptr;
    QToolButton* m_statusZoom = nullptr;
    QLabel* m_statusGrid = nullptr;
    QLabel* m_statusAutoSave = nullptr;

    // Action registry (for live shortcut & icon refresh)
    QMap<QString, QAction*> m_actions;
    QList<QPair<QAction*, icons::Id>> m_iconActions;

    // Toggle actions synced with SettingsManager
    QAction* m_actGrid = nullptr;
    QAction* m_actSnap = nullptr;
    QAction* m_actRulers = nullptr;
    QAction* m_actMinimap = nullptr;
    QAction* m_actGuides = nullptr;
    QAction* m_actFullscreen = nullptr;
    QAction* m_actUndo = nullptr;
    QAction* m_actRedo = nullptr;
    QPointer<QUndoStack> m_boundUndoStack;

    QTimer* m_autoSaveTimer = nullptr;
    QByteArray m_defaultDockState;
    QByteArray m_preFullscreenState;
    bool m_isFullscreenView = false;

    // Document helpers
    DocumentTab* currentDoc();
    const DocumentTab* currentDoc() const;
    int findDocIndex(QWidget* container) const;
    DocumentTab* createNewTab(const QString& title = QString(), const QJsonObject& content = QJsonObject());
    bool closeTab(int index);
    bool maybeSaveTab(int index);
    bool saveTab(int index, bool saveAs);
    void openDocument(const QString& path = QString());
    void updateTabTitle(int index);
    void updateWindowTitle();
    void onCurrentTabChanged(int index);
    void updateActionStates();

    // Menus, Toolbar, Docks, StatusBar
    QAction* registerAction(const QString& id, const QString& text, icons::Id iconId,
                            std::function<void()> slot, bool checkable = false);
    void buildMenusAndToolbar();
    void buildDocks();
    void buildStatusBar();
    void rebuildRecentFilesMenu();
    void resetDockLayout();
    void toggleFullscreenView();

    // Theme & settings sync
    void applySettings();
    void applyShortcuts();
    void refreshIcons();

    // Exports & model actions
    void exportPng();
    void exportPdf();
    void exportSvg();
    bool verifyCurrentModel(bool announceSuccess);
    void generateMldSql();
    void loadExampleModel();

    // Auto-save & crash recovery
    QString autosaveDir() const;
    void configureAutoSaveTimer();
    void performAutoSave();
    void removeAutoSaveFile(const DocumentTab& doc);
    void checkCrashRecovery();
};

} // namespace merise
