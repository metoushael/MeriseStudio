#include "mainwindow.h"

#include "../core/merise.h"
#include "../ui/aboutdialog.h"
#include "../ui/exercisepackage.h"
#include "../ui/fddialog.h"
#include "../ui/inspectorwidgets.h"
#include "../ui/learndialog.h"
#include "../ui/palettewidget.h"
#include "../ui/settingsdialog.h"
#include "../ui/sqleditorwidget.h"
#include "../ui/teacherdialog.h"

#include <QApplication>
#include <QCloseEvent>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHeaderView>
#include <QJsonDocument>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QShortcut>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStyleHints>
#include <QTableWidget>
#include <QTextStream>
#include <QTime>
#include <QUuid>
#include <QVBoxLayout>

namespace merise {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setDockNestingEnabled(true);
    setTabPosition(Qt::RightDockWidgetArea, QTabWidget::North);
    setTabPosition(Qt::LeftDockWidgetArea, QTabWidget::North);

    // Central multi-document tab widget
    m_tabs = new QTabWidget(this);
    m_tabs->setDocumentMode(true);
    m_tabs->setTabsClosable(true);
    m_tabs->setMovable(true);

    auto* addTabBtn = new QToolButton;
    addTabBtn->setText(QStringLiteral("+"));
    addTabBtn->setToolTip(tr("Nouvel onglet (Ctrl+N)"));
    addTabBtn->setAutoRaise(true);
    connect(addTabBtn, &QToolButton::clicked, this, [this]() { createNewTab(); });
    m_tabs->setCornerWidget(addTabBtn, Qt::TopRightCorner);

    setCentralWidget(m_tabs);

    connect(m_tabs, &QTabWidget::tabCloseRequested, this, &MainWindow::closeTab);
    connect(m_tabs, &QTabWidget::currentChanged, this, &MainWindow::onCurrentTabChanged);

    buildDocks();
    buildMenusAndToolbar();
    buildStatusBar();

    m_defaultDockState = saveState();

    // Restore persisted window geometry & dock layout
    auto& sm = SettingsManager::instance();
    const QByteArray geo = sm.loadWindowGeometry();
    const QByteArray state = sm.loadWindowState();
    if (!geo.isEmpty()) restoreGeometry(geo);
    else resize(1360, 860);
    if (!state.isEmpty()) restoreState(state);

    m_autoSaveTimer = new QTimer(this);
    connect(m_autoSaveTimer, &QTimer::timeout, this, &MainWindow::performAutoSave);

    connect(&sm, &SettingsManager::settingsChanged, this, &MainWindow::applySettings);

    // Initial blank document
    createNewTab(tr("Sans titre 1"));
    applySettings();
    updateWindowTitle();

    // Defer crash recovery prompt until window is visible
    QTimer::singleShot(150, this, &MainWindow::checkCrashRecovery);
}

DocumentTab* MainWindow::currentDoc()
{
    const int idx = m_tabs->currentIndex();
    if (idx < 0) return nullptr;
    const int di = findDocIndex(m_tabs->widget(idx));
    return di >= 0 ? &m_docs[di] : nullptr;
}

const DocumentTab* MainWindow::currentDoc() const
{
    const int idx = m_tabs->currentIndex();
    if (idx < 0) return nullptr;
    const int di = findDocIndex(m_tabs->widget(idx));
    return di >= 0 ? &m_docs[di] : nullptr;
}

int MainWindow::findDocIndex(QWidget* container) const
{
    for (int i = 0; i < m_docs.size(); ++i) {
        if (m_docs[i].container == container) return i;
    }
    return -1;
}

DocumentTab* MainWindow::createNewTab(const QString& title, const QJsonObject& content)
{
    auto* container = new QWidget;
    auto* grid = new QGridLayout(container);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(0);

    auto* scene = new DiagramScene(container);
    auto* view = new DiagramView(scene, container);
    auto* hRuler = new RulerWidget(Qt::Horizontal, view, container);
    auto* vRuler = new RulerWidget(Qt::Vertical, view, container);
    auto* corner = new QWidget(container);
    corner->setFixedSize(22, 22);

    const bool showRulers = SettingsManager::instance().settings().showRulers;
    hRuler->setVisible(showRulers);
    vRuler->setVisible(showRulers);
    corner->setVisible(showRulers);

    grid->addWidget(corner, 0, 0);
    grid->addWidget(hRuler, 0, 1);
    grid->addWidget(vRuler, 1, 0);
    grid->addWidget(view, 1, 1);

    DocumentTab doc;
    doc.container = container;
    doc.scene = scene;
    doc.view = view;
    doc.hRuler = hRuler;
    doc.vRuler = vRuler;
    doc.corner = corner;
    doc.autosaveId = QUuid::createUuid().toString(QUuid::WithoutBraces);

    if (!content.isEmpty()) {
        scene->fromJson(content);
    }
    scene->undo->setClean();

    connect(scene, &DiagramScene::toolChanged, this, [this, scene](int t) {
        if (currentDoc() && currentDoc()->scene == scene) {
            m_palette->syncToolState(t, scene->arrowLinks);
            m_statusMsg->setText(
                t == DiagramScene::Place   ? tr("Cliquez sur la page pour placer la forme. Échap pour annuler.") :
                t == DiagramScene::Connect ? tr("Glissez d'une forme à une autre (ou sur elle-même) pour les relier. Échap pour terminer.") :
                                             tr("Glissez les formes depuis la palette, utilisez les points sur les bords pour relier, Ctrl+molette pour zoomer."));
        }
    });
    connect(scene, &DiagramScene::statusMessage, this, [this](const QString& msg) {
        m_statusMsg->setText(msg);
    });
    connect(scene, &DiagramScene::modelChanged, this, [this, scene]() {
        if (currentDoc() && currentDoc()->scene == scene) updateActionStates();
    });
    connect(scene->undo, &QUndoStack::cleanChanged, this, [this, container](bool) {
        const int tabIdx = m_tabs->indexOf(container);
        if (tabIdx >= 0) updateTabTitle(tabIdx);
        updateWindowTitle();
    });
    connect(view, &DiagramView::zoomChanged, this, [this, view](qreal z) {
        if (currentDoc() && currentDoc()->view == view) {
            m_statusZoom->setText(QStringLiteral("%1 %").arg(qRound(z * 100.0)));
        }
    });
    connect(view, &DiagramView::cursorScenePosChanged, this, [this, view, hRuler, vRuler](const QPointF& pt) {
        hRuler->setCursorScenePos(pt);
        vRuler->setCursorScenePos(pt);
        if (currentDoc() && currentDoc()->view == view) {
            m_statusCoords->setText(QStringLiteral("X: %1  Y: %2").arg(qRound(pt.x())).arg(qRound(pt.y())));
        }
    });

    m_docs.append(doc);
    const QString tabLabel = title.isEmpty() ? tr("Sans titre %1").arg(m_docs.size()) : title;
    const int newIdx = m_tabs->addTab(container, tabLabel);
    m_tabs->setCurrentIndex(newIdx);
    updateTabTitle(newIdx);
    return &m_docs.last();
}

bool MainWindow::closeTab(int index)
{
    if (index < 0 || index >= m_tabs->count()) return true;
    if (!maybeSaveTab(index)) return false;

    QWidget* container = m_tabs->widget(index);
    const int di = findDocIndex(container);
    if (di >= 0) {
        removeAutoSaveFile(m_docs[di]);
        m_docs.removeAt(di);
    }
    m_tabs->removeTab(index);
    delete container;

    if (m_tabs->count() == 0) {
        createNewTab(tr("Sans titre 1"));
    }
    return true;
}

bool MainWindow::maybeSaveTab(int index)
{
    QWidget* container = m_tabs->widget(index);
    const int di = findDocIndex(container);
    if (di < 0) return true;
    DocumentTab& doc = m_docs[di];
    if (doc.scene->undo->isClean()) return true;

    m_tabs->setCurrentIndex(index);
    const QString name = doc.filePath.isEmpty()
        ? m_tabs->tabText(index).remove(QStringLiteral(" *"))
        : QFileInfo(doc.filePath).fileName();
    const auto ans = QMessageBox::question(
        this,
        tr("Merise Studio"),
        tr("Enregistrer les modifications dans « %1 » ?").arg(name),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    if (ans == QMessageBox::Save) return saveTab(index, false);
    return ans == QMessageBox::Discard;
}

bool MainWindow::saveTab(int index, bool saveAs)
{
    QWidget* container = m_tabs->widget(index);
    const int di = findDocIndex(container);
    if (di < 0) return false;
    DocumentTab& doc = m_docs[di];

    QString p = doc.filePath;
    if (saveAs || p.isEmpty()) {
        p = QFileDialog::getSaveFileName(this, tr("Enregistrer le schéma"), p, tr("Schéma Merise (*.merise)"));
        if (p.isEmpty()) return false;
        if (!p.endsWith(QStringLiteral(".merise"), Qt::CaseInsensitive)) p += QStringLiteral(".merise");
    }

    QSaveFile f(p);
    if (!f.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible d'écrire le fichier."));
        return false;
    }
    f.write(QJsonDocument(doc.scene->toJson()).toJson(QJsonDocument::Indented));
    if (!f.commit()) {
        QMessageBox::warning(this, tr("Erreur"), tr("Échec de l'enregistrement."));
        return false;
    }

    doc.filePath = p;
    doc.scene->undo->setClean();
    removeAutoSaveFile(doc);
    SettingsManager::instance().addRecentFile(p);
    rebuildRecentFilesMenu();
    updateTabTitle(index);
    updateWindowTitle();
    m_statusMsg->setText(tr("Enregistré : %1").arg(QFileInfo(p).fileName()));
    return true;
}

void MainWindow::openDocument(const QString& requestedPath)
{
    QString p = requestedPath;
    if (p.isEmpty()) {
        p = QFileDialog::getOpenFileName(this, tr("Ouvrir un schéma"), QString(), tr("Schéma Merise (*.merise)"));
        if (p.isEmpty()) return;
    }

    // If already open in a tab, just focus it
    for (int i = 0; i < m_tabs->count(); ++i) {
        const int di = findDocIndex(m_tabs->widget(i));
        if (di >= 0 && QFileInfo(m_docs[di].filePath) == QFileInfo(p)) {
            m_tabs->setCurrentIndex(i);
            return;
        }
    }

    QFile f(p);
    if (!f.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de lire le fichier :\n%1").arg(p));
        return;
    }
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        QMessageBox::warning(this, tr("Erreur"), tr("Fichier .merise invalide."));
        return;
    }

    // Reuse an untouched single empty tab
    DocumentTab* cur = currentDoc();
    if (m_tabs->count() == 1 && cur && cur->filePath.isEmpty()
        && cur->scene->undo->isClean() && cur->scene->allShapes().isEmpty()) {
        cur->scene->undo->clear();
        cur->scene->fromJson(doc.object());
        cur->filePath = p;
        cur->scene->undo->setClean();
        updateTabTitle(m_tabs->currentIndex());
    } else {
        DocumentTab* tab = createNewTab(QFileInfo(p).fileName(), doc.object());
        tab->filePath = p;
        tab->scene->undo->setClean();
        updateTabTitle(m_tabs->currentIndex());
    }

    SettingsManager::instance().addRecentFile(p);
    rebuildRecentFilesMenu();
    updateWindowTitle();
    if (DocumentTab* active = currentDoc()) active->view->fitContent();
}

void MainWindow::updateTabTitle(int index)
{
    if (index < 0 || index >= m_tabs->count()) return;
    const int di = findDocIndex(m_tabs->widget(index));
    if (di < 0) return;
    const DocumentTab& doc = m_docs[di];
    QString base = doc.filePath.isEmpty()
        ? m_tabs->tabText(index).remove(QStringLiteral(" *"))
        : QFileInfo(doc.filePath).fileName();
    if (base.isEmpty()) base = tr("Sans titre");
    if (!doc.scene->undo->isClean()) base += QStringLiteral(" *");
    m_tabs->setTabText(index, base);
}

void MainWindow::updateWindowTitle()
{
    const DocumentTab* doc = currentDoc();
    if (!doc) {
        setWindowTitle(QStringLiteral("Merise Studio"));
        return;
    }
    const QString name = doc->filePath.isEmpty()
        ? m_tabs->tabText(m_tabs->currentIndex())
        : QFileInfo(doc->filePath).fileName() + (doc->scene->undo->isClean() ? QString() : QStringLiteral(" *"));
    setWindowTitle(QStringLiteral("%1 — Merise Studio").arg(name));
}

void MainWindow::onCurrentTabChanged(int)
{
    DocumentTab* doc = currentDoc();
    if (!doc) {
        if (m_boundUndoStack) {
            disconnect(m_boundUndoStack, &QUndoStack::canUndoChanged, m_actUndo, &QAction::setEnabled);
            disconnect(m_boundUndoStack, &QUndoStack::canRedoChanged, m_actRedo, &QAction::setEnabled);
            m_boundUndoStack.clear();
        }
        m_properties->setScene(nullptr);
        m_layers->setScene(nullptr);
        m_history->setStack(nullptr);
        m_minimap->setView(nullptr);
        if (m_sqlDock) m_sqlDock->setScene(nullptr);
        return;
    }

    m_properties->setScene(doc->scene);
    m_layers->setScene(doc->scene);
    m_history->setStack(doc->scene->undo);
    m_minimap->setView(doc->view);
    if (m_sqlDock) m_sqlDock->setScene(doc->scene);
    m_palette->syncToolState(int(doc->scene->tool), doc->scene->arrowLinks);
    m_statusZoom->setText(QStringLiteral("%1 %").arg(qRound(doc->view->zoomFactor() * 100.0)));

    // Rebind Undo / Redo actions cleanly to the active tab's stack
    if (m_actUndo && m_actRedo) {
        if (m_boundUndoStack) {
            disconnect(m_boundUndoStack, &QUndoStack::canUndoChanged, m_actUndo, &QAction::setEnabled);
            disconnect(m_boundUndoStack, &QUndoStack::canRedoChanged, m_actRedo, &QAction::setEnabled);
        }
        disconnect(m_actUndo, &QAction::triggered, nullptr, nullptr);
        disconnect(m_actRedo, &QAction::triggered, nullptr, nullptr);
        m_boundUndoStack = doc->scene->undo;
        connect(m_actUndo, &QAction::triggered, m_boundUndoStack, &QUndoStack::undo);
        connect(m_actRedo, &QAction::triggered, m_boundUndoStack, &QUndoStack::redo);
        connect(m_boundUndoStack, &QUndoStack::canUndoChanged, m_actUndo, &QAction::setEnabled);
        connect(m_boundUndoStack, &QUndoStack::canRedoChanged, m_actRedo, &QAction::setEnabled);
        m_actUndo->setEnabled(m_boundUndoStack->canUndo());
        m_actRedo->setEnabled(m_boundUndoStack->canRedo());
    }

    updateActionStates();
    updateWindowTitle();
}

void MainWindow::updateActionStates()
{
    const DocumentTab* doc = currentDoc();
    const int nShapes = doc ? doc->scene->selectedShapes().size() : 0;
    const int nLinks = doc ? doc->scene->selectedLinks().size() : 0;
    const int nTotal = nShapes + nLinks;

    if (m_statusSel) {
        m_statusSel->setText(nTotal == 0 ? tr("Aucune sélection")
            : tr("%1 sélectionné(s)").arg(nTotal));
    }

    auto setEn = [&](const QString& id, bool on) {
        if (m_actions.contains(id)) m_actions[id]->setEnabled(on);
    };
    setEn(QStringLiteral("edit.cut"), nShapes > 0);
    setEn(QStringLiteral("edit.copy"), nShapes > 0);
    setEn(QStringLiteral("edit.duplicate"), nShapes > 0);
    setEn(QStringLiteral("edit.delete"), nTotal > 0);
    setEn(QStringLiteral("edit.group"), nShapes >= 2);
    setEn(QStringLiteral("edit.ungroup"), nShapes >= 1);
    setEn(QStringLiteral("layout.align_left"), nShapes >= 2);
    setEn(QStringLiteral("layout.align_right"), nShapes >= 2);
    setEn(QStringLiteral("layout.align_top"), nShapes >= 2);
    setEn(QStringLiteral("layout.align_bottom"), nShapes >= 2);
    setEn(QStringLiteral("layout.align_ch"), nShapes >= 2);
    setEn(QStringLiteral("layout.align_cv"), nShapes >= 2);
    setEn(QStringLiteral("layout.dist_h"), nShapes >= 3);
    setEn(QStringLiteral("layout.dist_v"), nShapes >= 3);
    setEn(QStringLiteral("layout.match_w"), nShapes >= 2);
    setEn(QStringLiteral("layout.match_h"), nShapes >= 2);
    setEn(QStringLiteral("layout.front"), nShapes >= 1);
    setEn(QStringLiteral("layout.back"), nShapes >= 1);
}

QAction* MainWindow::registerAction(const QString& id, const QString& text, icons::Id iconId,
                                    std::function<void()> slot, bool checkable)
{
    auto* a = new QAction(text, this);
    a->setCheckable(checkable);
    a->setObjectName(id);
    connect(a, &QAction::triggered, this, [slot](bool) { slot(); });
    addAction(a);
    m_actions.insert(id, a);
    m_iconActions.append({a, iconId});
    return a;
}

void MainWindow::buildDocks()
{
    // Left dock: Tool Palette
    m_palette = new PaletteWidget(this);
    m_dockPalette = new QDockWidget(tr("Formes"), this);
    m_dockPalette->setObjectName(QStringLiteral("DockPalette"));
    m_dockPalette->setWidget(m_palette);
    m_dockPalette->setMinimumWidth(220);
    m_dockPalette->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable | QDockWidget::DockWidgetClosable);
    addDockWidget(Qt::LeftDockWidgetArea, m_dockPalette);

    connect(m_palette, &PaletteWidget::toolChosen, this, [this](DiagramScene::Tool t, Kind k, bool arrow) {
        if (DocumentTab* doc = currentDoc()) {
            doc->scene->setTool(t, k, arrow);
        }
    });

    // Right docks: Properties, Layers, History (tabified!) + Minimap below
    m_properties = new PropertiesPanel(this);
    m_dockProperties = new QDockWidget(tr("Propriétés"), this);
    m_dockProperties->setObjectName(QStringLiteral("DockProperties"));
    m_dockProperties->setWidget(m_properties);
    m_dockProperties->setMinimumWidth(260);
    addDockWidget(Qt::RightDockWidgetArea, m_dockProperties);

    m_layers = new LayersPanel(this);
    m_dockLayers = new QDockWidget(tr("Calques"), this);
    m_dockLayers->setObjectName(QStringLiteral("DockLayers"));
    m_dockLayers->setWidget(m_layers);
    addDockWidget(Qt::RightDockWidgetArea, m_dockLayers);

    m_history = new HistoryPanel(this);
    m_dockHistory = new QDockWidget(tr("Historique"), this);
    m_dockHistory->setObjectName(QStringLiteral("DockHistory"));
    m_dockHistory->setWidget(m_history);
    addDockWidget(Qt::RightDockWidgetArea, m_dockHistory);

    tabifyDockWidget(m_dockProperties, m_dockLayers);
    tabifyDockWidget(m_dockLayers, m_dockHistory);
    m_dockProperties->raise();

    // Right dock tab: live SQL editor & reverse-engineering (default on the right side!)
    m_sqlDock = new SqlStudioWidget(true, this);
    m_dockSql = new QDockWidget(tr("SQL en direct"), this);
    m_dockSql->setObjectName(QStringLiteral("DockSqlRight"));
    m_dockSql->setWidget(m_sqlDock);
    m_dockSql->setMinimumWidth(290);
    m_dockSql->setMinimumHeight(170);
    addDockWidget(Qt::RightDockWidgetArea, m_dockSql);
    tabifyDockWidget(m_dockHistory, m_dockSql);
    m_dockProperties->raise();
    connect(m_sqlDock, &SqlStudioWidget::imported, this, [this] {
        if (auto* d = currentDoc()) d->view->fitContent();
    });

    m_minimap = new MinimapWidget(this);
    m_dockMinimap = new QDockWidget(tr("Mini-carte"), this);
    m_dockMinimap->setObjectName(QStringLiteral("DockMinimap"));
    m_dockMinimap->setWidget(m_minimap);
    splitDockWidget(m_dockProperties, m_dockMinimap, Qt::Vertical);
}

void MainWindow::buildMenusAndToolbar()
{
    auto* mb = menuBar();

    // --------------------------------------------------------- Fichier
    QMenu* mFile = mb->addMenu(tr("&Fichier"));
    QAction* aNew = registerAction(QStringLiteral("file.new"), tr("Nouveau"), icons::Id::New, [this] { createNewTab(); });
    QAction* aOpen = registerAction(QStringLiteral("file.open"), tr("Ouvrir…"), icons::Id::Open, [this] { openDocument(); });
    m_recentMenu = mFile->addMenu(tr("Fichiers récents"));
    QAction* aSave = registerAction(QStringLiteral("file.save"), tr("Enregistrer"), icons::Id::Save, [this] { saveTab(m_tabs->currentIndex(), false); });
    QAction* aSaveAs = registerAction(QStringLiteral("file.save_as"), tr("Enregistrer sous…"), icons::Id::SaveAs, [this] { saveTab(m_tabs->currentIndex(), true); });
    QAction* aCloseTab = registerAction(QStringLiteral("file.close_tab"), tr("Fermer l'onglet"), icons::Id::Delete, [this] { closeTab(m_tabs->currentIndex()); });
    QAction* aExpPng = registerAction(QStringLiteral("file.export_png"), tr("Exporter en PNG…"), icons::Id::ExportPng, [this] { exportPng(); });
    QAction* aExpPdf = registerAction(QStringLiteral("file.export_pdf"), tr("Exporter en PDF…"), icons::Id::ExportPdf, [this] { exportPdf(); });
    QAction* aExpSvg = registerAction(QStringLiteral("file.export_svg"), tr("Exporter en SVG…"), icons::Id::ExportSvg, [this] { exportSvg(); });
    QAction* aSettings = registerAction(QStringLiteral("file.settings"), tr("Paramètres…"), icons::Id::Settings, [this] {
        SettingsDialog dlg(this);
        dlg.exec();
    });
    QAction* aQuit = registerAction(QStringLiteral("file.quit"), tr("Quitter"), icons::Id::Delete, [this] { close(); });

    mFile->addAction(aNew);
    mFile->addAction(aOpen);
    mFile->addMenu(m_recentMenu);
    mFile->addSeparator();
    mFile->addAction(aSave);
    mFile->addAction(aSaveAs);
    mFile->addAction(aCloseTab);
    mFile->addSeparator();
    QMenu* mExp = mFile->addMenu(tr("Exporter"));
    mExp->addAction(aExpPng);
    mExp->addAction(aExpPdf);
    mExp->addAction(aExpSvg);
    mFile->addSeparator();
    mFile->addAction(aSettings);
    mFile->addSeparator();
    mFile->addAction(aQuit);
    rebuildRecentFilesMenu();

    // --------------------------------------------------------- Édition
    QMenu* mEdit = mb->addMenu(tr("&Édition"));
    m_actUndo = registerAction(QStringLiteral("edit.undo"), tr("Annuler"), icons::Id::Undo, [] {});
    m_actRedo = registerAction(QStringLiteral("edit.redo"), tr("Rétablir"), icons::Id::Redo, [] {});
    QAction* aCut = registerAction(QStringLiteral("edit.cut"), tr("Couper"), icons::Id::Cut, [this] { if (auto* d = currentDoc()) d->scene->cutSelected(); });
    QAction* aCopy = registerAction(QStringLiteral("edit.copy"), tr("Copier"), icons::Id::Copy, [this] { if (auto* d = currentDoc()) d->scene->copySelected(); });
    QAction* aPaste = registerAction(QStringLiteral("edit.paste"), tr("Coller"), icons::Id::Paste, [this] { if (auto* d = currentDoc()) d->scene->paste(); });
    QAction* aDup = registerAction(QStringLiteral("edit.duplicate"), tr("Dupliquer"), icons::Id::Duplicate, [this] { if (auto* d = currentDoc()) d->scene->duplicateSelected(); });
    QAction* aDel = registerAction(QStringLiteral("edit.delete"), tr("Supprimer"), icons::Id::Delete, [this] { if (auto* d = currentDoc()) d->scene->removeSelected(); });
    QAction* aAll = registerAction(QStringLiteral("edit.select_all"), tr("Tout sélectionner"), icons::Id::SelectAll, [this] { if (auto* d = currentDoc()) d->scene->selectAllItems(); });
    QAction* aGroup = registerAction(QStringLiteral("edit.group"), tr("Grouper"), icons::Id::Group, [this] { if (auto* d = currentDoc()) d->scene->groupSelected(); });
    QAction* aUngroup = registerAction(QStringLiteral("edit.ungroup"), tr("Dégrouper"), icons::Id::Ungroup, [this] { if (auto* d = currentDoc()) d->scene->ungroupSelected(); });

    mEdit->addAction(m_actUndo);
    mEdit->addAction(m_actRedo);
    mEdit->addSeparator();
    mEdit->addAction(aCut);
    mEdit->addAction(aCopy);
    mEdit->addAction(aPaste);
    mEdit->addAction(aDup);
    mEdit->addAction(aDel);
    mEdit->addSeparator();
    mEdit->addAction(aAll);
    mEdit->addSeparator();
    mEdit->addAction(aGroup);
    mEdit->addAction(aUngroup);

    // --------------------------------------------------------- Affichage
    QMenu* mView = mb->addMenu(tr("&Affichage"));
    QAction* aZoomIn = registerAction(QStringLiteral("view.zoom_in"), tr("Zoom +"), icons::Id::ZoomIn, [this] { if (auto* d = currentDoc()) d->view->zoomBy(1.2); });
    QAction* aZoomOut = registerAction(QStringLiteral("view.zoom_out"), tr("Zoom -"), icons::Id::ZoomOut, [this] { if (auto* d = currentDoc()) d->view->zoomBy(1.0 / 1.2); });
    QAction* aZoom100 = registerAction(QStringLiteral("view.zoom_reset"), tr("Taille réelle (100 %)"), icons::Id::ZoomReset, [this] { if (auto* d = currentDoc()) d->view->zoomReset(); });
    QAction* aFit = registerAction(QStringLiteral("view.zoom_fit"), tr("Ajuster au contenu"), icons::Id::ZoomFit, [this] { if (auto* d = currentDoc()) d->view->fitContent(); });

    m_actGrid = registerAction(QStringLiteral("view.grid"), tr("Afficher la grille"), icons::Id::Grid, [this] {
        auto& sm = SettingsManager::instance();
        sm.setShowGrid(!sm.settings().showGrid);
    }, true);
    m_actRulers = registerAction(QStringLiteral("view.rulers"), tr("Afficher les règles"), icons::Id::Rulers, [this] {
        auto& sm = SettingsManager::instance();
        sm.setShowRulers(!sm.settings().showRulers);
    }, true);
    m_actMinimap = registerAction(QStringLiteral("view.minimap"), tr("Afficher la mini-carte"), icons::Id::Minimap, [this] {
        auto& sm = SettingsManager::instance();
        sm.setShowMinimap(!sm.settings().showMinimap);
    }, true);
    m_actGuides = registerAction(QStringLiteral("view.guides"), tr("Guides d'alignement intelligents"), icons::Id::Guides, [this] {
        auto& sm = SettingsManager::instance();
        sm.setShowSmartGuides(!sm.settings().showSmartGuides);
    }, true);

    mView->addAction(aZoomIn);
    mView->addAction(aZoomOut);
    mView->addAction(aZoom100);
    mView->addAction(aFit);
    mView->addAction(tr("Centrer la vue sur le schéma"), [this] {
        if (auto* d = currentDoc()) d->view->centerOnContent();
    });
    mView->addAction(tr("Ajuster la page au contenu"), [this] {
        if (auto* d = currentDoc()) {
            d->scene->fitPageToContent();
            d->view->centerOnContent();
        }
    });
    m_actFullscreen = new QAction(tr("Plein écran"), this);
    m_actFullscreen->setToolTip(tr("Agrandir le schéma en plein écran (F11 / Échap)"));
    m_actFullscreen->setCheckable(true);
    m_actFullscreen->setShortcut(QKeySequence(Qt::Key_F11));
    m_iconActions.append({m_actFullscreen, icons::Id::ZoomFit});
    connect(m_actFullscreen, &QAction::triggered, this, [this] { toggleFullscreenView(); });
    mView->addAction(m_actFullscreen);
    auto* escFull = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(escFull, &QShortcut::activated, this, [this] {
        if (m_isFullscreenView) toggleFullscreenView();
    });
    mView->addSeparator();
    mView->addAction(m_actGrid);
    mView->addAction(m_actRulers);
    mView->addAction(m_actMinimap);
    mView->addAction(m_actGuides);
    mView->addSeparator();
    QMenu* mTheme = mView->addMenu(tr("Thème rapide"));
    for (const auto& th : builtInThemes()) {
        mTheme->addAction(th.name, [id = th.id] { SettingsManager::instance().setTheme(id); });
    }

    // --------------------------------------------------------- Insertion
    QMenu* mIns = mb->addMenu(tr("&Insertion"));
    QAction* aPtr = registerAction(QStringLiteral("tool.pointer"), tr("Outil Pointeur"), icons::Id::Pointer, [this] { if (auto* d = currentDoc()) d->scene->setTool(DiagramScene::Pointer); });
    QAction* aLink = registerAction(QStringLiteral("tool.connect"), tr("Outil Liaison"), icons::Id::Connect, [this] { if (auto* d = currentDoc()) d->scene->setTool(DiagramScene::Connect, Kind::Entity, false); });
    QAction* aArrow = registerAction(QStringLiteral("tool.connect_arr"), tr("Outil Liaison fléchée"), icons::Id::ConnectArrow, [this] { if (auto* d = currentDoc()) d->scene->setTool(DiagramScene::Connect, Kind::Entity, true); });
    QAction* aInsEnt = registerAction(QStringLiteral("insert.entity"), tr("Entité (MCD)"), icons::Id::Add, [this] { if (auto* d = currentDoc()) d->scene->setTool(DiagramScene::Place, Kind::Entity); });
    QAction* aInsAsc = registerAction(QStringLiteral("insert.assoc"), tr("Association (MCD)"), icons::Id::Add, [this] { if (auto* d = currentDoc()) d->scene->setTool(DiagramScene::Place, Kind::Association); });
    QAction* aInsTbl = registerAction(QStringLiteral("insert.table"), tr("Table (MLD / MPD)"), icons::Id::Add, [this] { if (auto* d = currentDoc()) d->scene->setTool(DiagramScene::Place, Kind::Table); });
    QAction* aInsTxt = registerAction(QStringLiteral("insert.text"), tr("Zone de texte"), icons::Id::Add, [this] { if (auto* d = currentDoc()) d->scene->setTool(DiagramScene::Place, Kind::Text); });

    mIns->addAction(aPtr);
    mIns->addAction(aLink);
    mIns->addAction(aArrow);
    mIns->addSeparator();
    mIns->addAction(aInsEnt);
    mIns->addAction(aInsAsc);
    mIns->addAction(tr("Héritage (XT)"), [this] { if (auto* d = currentDoc()) d->scene->setTool(DiagramScene::Place, Kind::Inheritance); });
    mIns->addAction(tr("CIF (contrainte fonctionnelle)"), [this] { if (auto* d = currentDoc()) d->scene->setTool(DiagramScene::Place, Kind::CIF); });
    mIns->addAction(tr("Contrainte (X / T / I / E / S)"), [this] { if (auto* d = currentDoc()) d->scene->setTool(DiagramScene::Place, Kind::Constraint); });
    mIns->addAction(aInsTbl);
    mIns->addSeparator();
    mIns->addAction(tr("Événement (MCT / MOT)"), [this] { if (auto* d = currentDoc()) d->scene->setTool(DiagramScene::Place, Kind::Event); });
    mIns->addAction(tr("Opération (MCT / MOT)"), [this] { if (auto* d = currentDoc()) d->scene->setTool(DiagramScene::Place, Kind::Operation); });
    mIns->addAction(tr("Synchronisation (MCT / MOT)"), [this] { if (auto* d = currentDoc()) d->scene->setTool(DiagramScene::Place, Kind::Synchronization); });
    mIns->addAction(tr("Acteur / domaine (MOT)"), [this] { if (auto* d = currentDoc()) d->scene->setTool(DiagramScene::Place, Kind::Actor); });
    mIns->addAction(tr("Condition"), [this] { if (auto* d = currentDoc()) d->scene->setTool(DiagramScene::Place, Kind::Decision); });
    mIns->addSeparator();
    mIns->addAction(tr("Rectangle"), [this] { if (auto* d = currentDoc()) d->scene->setTool(DiagramScene::Place, Kind::Rect); });
    mIns->addAction(tr("Ellipse"), [this] { if (auto* d = currentDoc()) d->scene->setTool(DiagramScene::Place, Kind::Ellipse); });
    mIns->addAction(aInsTxt);

    // --------------------------------------------------------- Disposition
    QMenu* mLay = mb->addMenu(tr("&Disposition"));
    QAction* aAL = registerAction(QStringLiteral("layout.align_left"), tr("Aligner à gauche"), icons::Id::AlignLeft, [this] { if (auto* d = currentDoc()) d->scene->alignSelected(geom::AlignMode::Left); });
    QAction* aAR = registerAction(QStringLiteral("layout.align_right"), tr("Aligner à droite"), icons::Id::AlignRight, [this] { if (auto* d = currentDoc()) d->scene->alignSelected(geom::AlignMode::Right); });
    QAction* aAT = registerAction(QStringLiteral("layout.align_top"), tr("Aligner en haut"), icons::Id::AlignTop, [this] { if (auto* d = currentDoc()) d->scene->alignSelected(geom::AlignMode::Top); });
    QAction* aAB = registerAction(QStringLiteral("layout.align_bottom"), tr("Aligner en bas"), icons::Id::AlignBottom, [this] { if (auto* d = currentDoc()) d->scene->alignSelected(geom::AlignMode::Bottom); });
    QAction* aACH = registerAction(QStringLiteral("layout.align_ch"), tr("Centrer horizontalement"), icons::Id::AlignCenterH, [this] { if (auto* d = currentDoc()) d->scene->alignSelected(geom::AlignMode::CenterH); });
    QAction* aACV = registerAction(QStringLiteral("layout.align_cv"), tr("Centrer verticalement"), icons::Id::AlignCenterV, [this] { if (auto* d = currentDoc()) d->scene->alignSelected(geom::AlignMode::CenterV); });
    QAction* aDH = registerAction(QStringLiteral("layout.dist_h"), tr("Distribuer horizontalement"), icons::Id::DistributeH, [this] { if (auto* d = currentDoc()) d->scene->distributeSelected(geom::DistributeMode::Horizontal); });
    QAction* aDV = registerAction(QStringLiteral("layout.dist_v"), tr("Distribuer verticalement"), icons::Id::DistributeV, [this] { if (auto* d = currentDoc()) d->scene->distributeSelected(geom::DistributeMode::Vertical); });
    QAction* aMW = registerAction(QStringLiteral("layout.match_w"), tr("Même largeur"), icons::Id::MatchWidth, [this] { if (auto* d = currentDoc()) d->scene->matchSizeSelected(geom::MatchSizeMode::Width); });
    QAction* aMH = registerAction(QStringLiteral("layout.match_h"), tr("Même hauteur"), icons::Id::MatchHeight, [this] { if (auto* d = currentDoc()) d->scene->matchSizeSelected(geom::MatchSizeMode::Height); });
    QAction* aFront = registerAction(QStringLiteral("layout.front"), tr("Premier plan"), icons::Id::BringFront, [this] { if (auto* d = currentDoc()) d->scene->zOrderSelected(DiagramScene::BringToFront); });
    QAction* aBack = registerAction(QStringLiteral("layout.back"), tr("Arrière-plan"), icons::Id::SendBack, [this] { if (auto* d = currentDoc()) d->scene->zOrderSelected(DiagramScene::SendToBack); });
    m_actSnap = registerAction(QStringLiteral("layout.snap"), tr("Magnétisme de la grille"), icons::Id::Snap, [this] {
        auto& sm = SettingsManager::instance();
        sm.setSnapToGrid(!sm.settings().snapToGrid);
    }, true);

    mLay->addAction(aAL); mLay->addAction(aAR); mLay->addAction(aAT); mLay->addAction(aAB);
    mLay->addAction(aACH); mLay->addAction(aACV);
    mLay->addSeparator();
    mLay->addAction(aDH); mLay->addAction(aDV);
    mLay->addSeparator();
    mLay->addAction(aMW); mLay->addAction(aMH);
    mLay->addSeparator();
    mLay->addAction(aFront); mLay->addAction(aBack);
    mLay->addSeparator();
    mLay->addAction(tr("Auto-agencer le schéma"), [this] {
        if (auto* d = currentDoc()) {
            d->scene->autoLayout();
            d->view->fitContent();
        }
    });
    mLay->addAction(m_actSnap);

    // --------------------------------------------------------- Modèle
    QMenu* mModel = mb->addMenu(tr("&Modèle"));
    QAction* aCheck = registerAction(QStringLiteral("model.check"), tr("Vérifier le MCD"), icons::Id::Check, [this] { verifyCurrentModel(true); });
    QAction* aGen = registerAction(QStringLiteral("model.generate"), tr("Générer MLD, SQL et dictionnaire…"), icons::Id::Generate, [this] { generateMldSql(); });
    QAction* aExample = registerAction(QStringLiteral("model.example"), tr("Charger un exemple simple"), icons::Id::Example, [this] { loadExampleModel(); });
    mModel->addAction(aCheck);
    mModel->addAction(aGen);
    mModel->addAction(tr("Éditeur SQL interactif (SQL ↔ schéma)…"), [this] {
        DocumentTab* doc = currentDoc();
        if (!doc) return;
        QDialog dlg(this);
        dlg.setWindowTitle(tr("Éditeur SQL interactif (PostgreSQL / MySQL / SQLite)"));
        dlg.resize(900, 620);
        auto* studio = new SqlStudioWidget(false, &dlg);
        studio->setScene(doc->scene);
        studio->refreshFromSchema();
        connect(studio, &SqlStudioWidget::imported, &dlg, [&] {
            doc->view->fitContent();
        });
        auto* bb = new QDialogButtonBox(QDialogButtonBox::Close);
        connect(bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        auto* lay = new QVBoxLayout(&dlg);
        lay->addWidget(studio, 1);
        lay->addWidget(bb);
        dlg.exec();
    });
    mModel->addAction(tr("Dépendances fonctionnelles & Normalisation (1FN → BCNF)…"), [this] {
        DocumentTab* doc = currentDoc();
        FunctionalDependencyDialog dlg(doc ? doc->scene : nullptr, this);
        dlg.exec();
    });
    mModel->addSeparator();
    mModel->addAction(aExample);
    mModel->addAction(tr("Charger l'exemple Merise 2 complet (héritage, réflexive, ternaire, ID relatif)"), [this] {
        DocumentTab* doc = currentDoc();
        if (!doc) return;
        if (!doc->scene->undo->isClean() && !maybeSaveTab(m_tabs->currentIndex())) return;
        loadCompleteExample(doc->scene);
        doc->view->fitContent();
    });

    // --------------------------------------------------------- Apprendre
    QMenu* mLearn = mb->addMenu(tr("&Apprendre"));
    auto openLearn = [this](int tab) {
        DocumentTab* doc = currentDoc();
        LearnDialog dlg(doc ? doc->scene : nullptr, tab, this);
        connect(&dlg, &LearnDialog::modelLoaded, this, [this] {
            if (auto* d = currentDoc()) d->view->fitContent();
        });
        dlg.exec();
    };
    mLearn->addAction(tr("Centre d'apprentissage (Leçons, Exercices, Quiz)…"), [openLearn] { openLearn(0); });
    mLearn->addAction(tr("Exercices corrigés…"), [openLearn] { openLearn(1); });
    mLearn->addAction(tr("Quiz interactif…"), [openLearn] { openLearn(2); });
    mLearn->addAction(tr("Tutoriel guidé…"), [openLearn] { openLearn(3); });
    mLearn->addAction(tr("Glossaire Merise / SQL…"), [openLearn] { openLearn(4); });
    mLearn->addSeparator();
    mLearn->addAction(tr("Ouvrir un exercice enseignant (.mex.json)…"), [this] {
        DocumentTab* doc = currentDoc();
        LearnDialog dlg(doc ? doc->scene : nullptr, 1, this);
        connect(&dlg, &LearnDialog::modelLoaded, this, [this] {
            if (auto* d = currentDoc()) d->view->fitContent();
        });
        dlg.openExternalExerciseFile();
        dlg.exec();
    });
    mLearn->addAction(tr("Mode enseignant (créer un exercice)…"), [this] {
        DocumentTab* doc = currentDoc();
        TeacherDialog dlg(doc ? doc->scene : nullptr, this);
        dlg.exec();
    });
    mLearn->addSeparator();
    mLearn->addAction(aCheck);
    mLearn->addAction(aExample);

    // --------------------------------------------------------- Fenêtre
    QMenu* mWin = mb->addMenu(tr("Fe&nêtre"));
    mWin->addAction(m_dockPalette->toggleViewAction());
    mWin->addAction(m_dockProperties->toggleViewAction());
    mWin->addAction(m_dockLayers->toggleViewAction());
    mWin->addAction(m_dockHistory->toggleViewAction());
    mWin->addAction(m_dockMinimap->toggleViewAction());
    mWin->addAction(m_dockSql->toggleViewAction());
    mWin->addSeparator();
    mWin->addAction(tr("Réinitialiser la disposition des panneaux"), [this] { resetDockLayout(); });
    mWin->addSeparator();
    mWin->addAction(tr("Onglet suivant"), [this] {
        if (m_tabs->count() > 1) m_tabs->setCurrentIndex((m_tabs->currentIndex() + 1) % m_tabs->count());
    });
    mWin->addAction(tr("Onglet précédent"), [this] {
        if (m_tabs->count() > 1) m_tabs->setCurrentIndex((m_tabs->currentIndex() - 1 + m_tabs->count()) % m_tabs->count());
    });

    // --------------------------------------------------------- Aide
    QMenu* mHelp = mb->addMenu(tr("Ai&de"));
    mHelp->addAction(tr("Raccourcis clavier…"), [this] {
        SettingsDialog dlg(this);
        dlg.setCurrentPage(4); // Open directly on Raccourcis clavier
        dlg.exec();
    });
    mHelp->addSeparator();
    QAction* aAbout = registerAction(QStringLiteral("help.about"), tr("À propos de Merise Studio…"), icons::Id::About, [this] {
        AboutDialog dlg(this);
        dlg.exec();
    });
    mHelp->addAction(aAbout);
    mHelp->addAction(tr("À propos de Qt…"), [this] { QMessageBox::aboutQt(this); });

    // --------------------------------------------------------- Main Toolbar
    m_toolbar = addToolBar(tr("Barre principale"));
    m_toolbar->setObjectName(QStringLiteral("MainToolbar"));
    m_toolbar->setIconSize(QSize(19, 19));
    m_toolbar->addAction(aNew);
    m_toolbar->addAction(aOpen);
    m_toolbar->addAction(aSave);
    m_toolbar->addSeparator();
    m_toolbar->addAction(aExpPng);
    m_toolbar->addAction(aExpPdf);
    m_toolbar->addAction(aExpSvg);
    m_toolbar->addSeparator();
    m_toolbar->addAction(m_actUndo);
    m_toolbar->addAction(m_actRedo);
    m_toolbar->addSeparator();
    m_toolbar->addAction(aPtr);
    m_toolbar->addAction(aLink);
    m_toolbar->addAction(aArrow);
    m_toolbar->addSeparator();
    m_toolbar->addAction(aAL);
    m_toolbar->addAction(aACH);
    m_toolbar->addAction(aAT);
    m_toolbar->addAction(aACV);
    m_toolbar->addAction(aDH);
    m_toolbar->addAction(aDV);
    m_toolbar->addSeparator();
    m_toolbar->addAction(m_actGrid);
    m_toolbar->addAction(m_actSnap);
    m_toolbar->addAction(m_actRulers);
    m_toolbar->addSeparator();
    m_toolbar->addAction(aZoomOut);
    m_toolbar->addAction(aZoom100);
    m_toolbar->addAction(aZoomIn);
    m_toolbar->addAction(aFit);
    m_toolbar->addAction(m_actFullscreen);
    m_toolbar->addSeparator();
    m_toolbar->addAction(aCheck);
    m_toolbar->addAction(aGen);
    m_toolbar->addSeparator();
    m_toolbar->addAction(aSettings);
}

void MainWindow::buildStatusBar()
{
    auto* sb = statusBar();
    m_statusMsg = new QLabel(tr("Prêt."));
    m_statusCoords = new QLabel(QStringLiteral("X: 0  Y: 0"));
    m_statusSel = new QLabel(tr("Aucune sélection"));
    m_statusGrid = new QLabel;
    m_statusAutoSave = new QLabel;
    m_statusZoom = new QToolButton;
    m_statusZoom->setText(QStringLiteral("100 %"));
    m_statusZoom->setToolTip(tr("Cliquer pour revenir à 100 %"));
    m_statusZoom->setAutoRaise(true);
    connect(m_statusZoom, &QToolButton::clicked, this, [this] {
        if (DocumentTab* doc = currentDoc()) doc->view->zoomReset();
    });

    sb->addWidget(m_statusMsg, 1);
    sb->addPermanentWidget(m_statusAutoSave);
    sb->addPermanentWidget(m_statusGrid);
    sb->addPermanentWidget(m_statusSel);
    sb->addPermanentWidget(m_statusCoords);
    sb->addPermanentWidget(m_statusZoom);
}

void MainWindow::rebuildRecentFilesMenu()
{
    if (!m_recentMenu) return;
    m_recentMenu->clear();
    const QStringList list = SettingsManager::instance().recentFiles();
    if (list.isEmpty()) {
        QAction* empty = m_recentMenu->addAction(tr("(Aucun fichier récent)"));
        empty->setEnabled(false);
        return;
    }
    for (const QString& p : list) {
        m_recentMenu->addAction(QFileInfo(p).fileName(), [this, p] { openDocument(p); })->setToolTip(p);
    }
    m_recentMenu->addSeparator();
    m_recentMenu->addAction(tr("Effacer l'historique"), [this] {
        SettingsManager::instance().clearRecentFiles();
        rebuildRecentFilesMenu();
    });
}

void MainWindow::resetDockLayout()
{
    if (m_isFullscreenView) toggleFullscreenView();
    restoreState(m_defaultDockState);
    m_dockPalette->show();
    m_dockProperties->show();
    m_dockLayers->show();
    m_dockHistory->show();
    if (m_dockSql) m_dockSql->show();
    m_dockMinimap->setVisible(SettingsManager::instance().settings().showMinimap);
    m_dockProperties->raise();
}

void MainWindow::toggleFullscreenView()
{
    if (!m_isFullscreenView) {
        m_preFullscreenState = saveState();
        m_isFullscreenView = true;
        if (m_dockPalette) m_dockPalette->hide();
        if (m_dockProperties) m_dockProperties->hide();
        if (m_dockLayers) m_dockLayers->hide();
        if (m_dockHistory) m_dockHistory->hide();
        if (m_dockMinimap) m_dockMinimap->hide();
        if (m_dockSql) m_dockSql->hide();
        showFullScreen();
        if (m_actFullscreen) m_actFullscreen->setChecked(true);
        if (m_statusMsg) m_statusMsg->setText(tr("Mode plein écran actif (F11 ou Échap pour quitter)."));
    } else {
        m_isFullscreenView = false;
        showNormal();
        if (!m_preFullscreenState.isEmpty()) restoreState(m_preFullscreenState);
        if (m_actFullscreen) m_actFullscreen->setChecked(false);
        if (auto* d = currentDoc()) d->view->centerOnContent();
        if (m_statusMsg) m_statusMsg->setText(tr("Mode normal restauré."));
    }
}

void MainWindow::applySettings()
{
    auto& sm = SettingsManager::instance();
    const auto& st = sm.settings();

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    if (auto* hints = qApp->styleHints()) {
        hints->setColorScheme(sm.activePalette().isDark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
    }
#endif
    qApp->setPalette(sm.buildPalette());
    qApp->setStyleSheet(sm.buildStyleSheet());
    m_toolbar->setToolButtonStyle(st.toolbarShowText ? Qt::ToolButtonTextUnderIcon : Qt::ToolButtonIconOnly);

    // Sync view toggles
    if (m_actGrid) m_actGrid->setChecked(st.showGrid);
    if (m_actSnap) m_actSnap->setChecked(st.snapToGrid);
    if (m_actRulers) m_actRulers->setChecked(st.showRulers);
    if (m_actMinimap) m_actMinimap->setChecked(st.showMinimap);
    if (m_actGuides) m_actGuides->setChecked(st.showSmartGuides);
    m_dockMinimap->setVisible(st.showMinimap);

    for (DocumentTab& doc : m_docs) {
        doc.hRuler->setVisible(st.showRulers);
        doc.vRuler->setVisible(st.showRulers);
        doc.corner->setVisible(st.showRulers);
        doc.scene->refreshAppearance();
        doc.hRuler->update();
        doc.vRuler->update();
    }

    m_statusGrid->setText(tr("Grille %1px %2").arg(st.gridSize).arg(st.snapToGrid ? tr("· Aimant") : QString()));

    refreshIcons();
    applyShortcuts();
    m_palette->refreshIcons();
    m_layers->refreshIcons();
    m_properties->refresh();
    m_minimap->update();
    configureAutoSaveTimer();
}

void MainWindow::applyShortcuts()
{
    auto& sm = SettingsManager::instance();
    for (auto it = m_actions.begin(); it != m_actions.end(); ++it) {
        const QString seq = sm.shortcut(it.key());
        QList<QKeySequence> seqs;
        if (!seq.isEmpty()) seqs.append(QKeySequence(seq));
        if (it.key() == QStringLiteral("edit.redo")) {
            const QKeySequence alt(QStringLiteral("Ctrl+Shift+Z"));
            if (!seqs.contains(alt)) seqs.append(alt);
        }
        it.value()->setShortcuts(seqs);
        it.value()->setShortcutContext(Qt::WindowShortcut);
        QString baseTip = it.value()->text().remove(QLatin1Char('&'));
        if (!seq.isEmpty()) baseTip += QStringLiteral(" (%1)").arg(seq);
        it.value()->setToolTip(baseTip);
    }
}

void MainWindow::refreshIcons()
{
    const QColor ic = SettingsManager::instance().activePalette().textPrimary;
    for (const auto& pair : m_iconActions) {
        pair.first->setIcon(icons::make(pair.second, ic, 19));
    }
}

// ---------------------------------------------------------------- Exports & Model
void MainWindow::exportPng()
{
    DocumentTab* doc = currentDoc();
    if (!doc || doc->scene->items().isEmpty()) {
        QMessageBox::information(this, tr("Export PNG"), tr("Le schéma est vide."));
        return;
    }
    QString p = QFileDialog::getSaveFileName(this, tr("Exporter en PNG"), QString(), tr("Image PNG (*.png)"));
    if (p.isEmpty()) return;
    if (!p.endsWith(QStringLiteral(".png"), Qt::CaseInsensitive)) p += QStringLiteral(".png");
    if (!doc->scene->exportToPng(p)) QMessageBox::warning(this, tr("Erreur"), tr("Échec de l'export PNG."));
    else m_statusMsg->setText(tr("PNG exporté : %1").arg(QFileInfo(p).fileName()));
}

void MainWindow::exportPdf()
{
    DocumentTab* doc = currentDoc();
    if (!doc || doc->scene->items().isEmpty()) {
        QMessageBox::information(this, tr("Export PDF"), tr("Le schéma est vide."));
        return;
    }

    const QPair<int, int> dims = doc->scene->pageGridDimensions();
    const int pageCount = dims.first * dims.second;

    QDialog modeDlg(this);
    modeDlg.setWindowTitle(tr("Options d'export PDF"));
    auto* lay = new QVBoxLayout(&modeDlg);
    lay->addWidget(new QLabel(tr("Comment exporter l'ensemble du schéma en PDF ?")));

    auto* rbFit = new QRadioButton(tr("Ajuster tout le schéma sur une seule page"));
    auto* rbMulti = new QRadioButton(
        tr("Répartir sur plusieurs pages (%1 x %2 = %3 page(s))")
            .arg(dims.first).arg(dims.second).arg(pageCount));
    rbFit->setChecked(true);
    lay->addWidget(rbFit);
    lay->addWidget(rbMulti);

    auto* bb = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(bb, &QDialogButtonBox::accepted, &modeDlg, &QDialog::accept);
    connect(bb, &QDialogButtonBox::rejected, &modeDlg, &QDialog::reject);
    lay->addWidget(bb);
    if (modeDlg.exec() != QDialog::Accepted) return;

    const auto mode = rbMulti->isChecked()
        ? DiagramScene::PdfExportMode::MultiPage
        : DiagramScene::PdfExportMode::FitOnePage;

    QString p = QFileDialog::getSaveFileName(this, tr("Exporter en PDF"), QString(), tr("Document PDF (*.pdf)"));
    if (p.isEmpty()) return;
    if (!p.endsWith(QStringLiteral(".pdf"), Qt::CaseInsensitive)) p += QStringLiteral(".pdf");
    if (!doc->scene->exportToPdf(p, mode)) QMessageBox::warning(this, tr("Erreur"), tr("Échec de l'export PDF."));
    else m_statusMsg->setText(tr("PDF exporté (%1) : %2")
                                  .arg(mode == DiagramScene::PdfExportMode::MultiPage
                                       ? tr("%1 page(s)").arg(pageCount) : tr("1 page"))
                                  .arg(QFileInfo(p).fileName()));
}

void MainWindow::exportSvg()
{
    DocumentTab* doc = currentDoc();
    if (!doc || doc->scene->items().isEmpty()) {
        QMessageBox::information(this, tr("Export SVG"), tr("Le schéma est vide."));
        return;
    }
    QString p = QFileDialog::getSaveFileName(this, tr("Exporter en SVG"), QString(), tr("Image vectorielle SVG (*.svg)"));
    if (p.isEmpty()) return;
    if (!p.endsWith(QStringLiteral(".svg"), Qt::CaseInsensitive)) p += QStringLiteral(".svg");
    if (!doc->scene->exportToSvg(p)) QMessageBox::warning(this, tr("Erreur"), tr("Échec de l'export SVG."));
    else m_statusMsg->setText(tr("SVG exporté : %1").arg(QFileInfo(p).fileName()));
}

bool MainWindow::verifyCurrentModel(bool announceSuccess)
{
    DocumentTab* doc = currentDoc();
    if (!doc) return false;
    const Report rep = check(doc->scene);
    doc->scene->clearSelection();
    for (ShapeItem* s : rep.faulty) s->setSelected(true);

    if (!rep.errors.isEmpty() || !rep.warnings.isEmpty() || !rep.infos.isEmpty() || announceSuccess) {
        QDialog dlg(this);
        dlg.setWindowTitle(tr("Vérification du modèle Merise 2"));
        dlg.resize(760, 440);
        auto* lay = new QVBoxLayout(&dlg);

        auto* header = new QLabel(
            tr("<b>%1 erreur(s)</b> · %2 avertissement(s) · %3 information(s)")
                .arg(rep.errors.size()).arg(rep.warnings.size()).arg(rep.infos.size()));
        lay->addWidget(header);

        if (rep.issues.isEmpty()) {
            lay->addWidget(new QLabel(tr("Aucune erreur détectée dans ce modèle.")));
        } else {
            auto* tbl = new QTableWidget(rep.issues.size(), 4);
            tbl->setHorizontalHeaderLabels({tr("Niveau"), tr("Code"), tr("Diagnostic"), tr("Suggestion")});
            tbl->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
            tbl->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
            tbl->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
            tbl->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
            tbl->setEditTriggers(QAbstractItemView::NoEditTriggers);
            tbl->setSelectionBehavior(QAbstractItemView::SelectRows);
            tbl->setWordWrap(true);
            for (int i = 0; i < rep.issues.size(); ++i) {
                const auto& iss = rep.issues[i];
                const QString lvl = (iss.severity == Severity::Error) ? tr("Erreur")
                                  : (iss.severity == Severity::Warning) ? tr("Conseil")
                                  : tr("Info");
                tbl->setItem(i, 0, new QTableWidgetItem(lvl));
                tbl->setItem(i, 1, new QTableWidgetItem(iss.code));
                tbl->setItem(i, 2, new QTableWidgetItem(iss.message));
                tbl->setItem(i, 3, new QTableWidgetItem(iss.suggestion));
            }
            tbl->resizeRowsToContents();
            lay->addWidget(tbl, 1);
        }

        auto* bb = new QDialogButtonBox(QDialogButtonBox::Close);
        connect(bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        lay->addWidget(bb);
        dlg.exec();
    }
    return rep.errors.isEmpty();
}

void MainWindow::generateMldSql()
{
    DocumentTab* doc = currentDoc();
    if (!doc || !verifyCurrentModel(false)) return;

    const Result resPg = convert(doc->scene, SqlDialect::PostgreSQL);
    const Result resMy = convert(doc->scene, SqlDialect::MySQL);
    const Result resSq = convert(doc->scene, SqlDialect::SQLite);

    QDialog dlg(this);
    dlg.setWindowTitle(tr("MLD, SQL et Dictionnaire de données"));
    dlg.resize(840, 580);
    auto* pages = new QTabWidget;
    auto addTab = [&](const QString& title, const QString& text) {
        auto* edit = new QPlainTextEdit(text);
        edit->setReadOnly(true);
        QFont mono(QStringLiteral("Consolas"));
        mono.setStyleHint(QFont::Monospace);
        mono.setPixelSize(13);
        edit->setFont(mono);
        pages->addTab(edit, title);
    };
    addTab(tr("MLD"), resPg.mld);
    addTab(tr("PostgreSQL"), resPg.sql);
    addTab(tr("MySQL"), resMy.sql);
    addTab(tr("SQLite"), resSq.sql);

    // Onglet Dictionnaire de données
    auto* dictTbl = new QTableWidget(resPg.dictionary.size(), 5);
    dictTbl->setHorizontalHeaderLabels({tr("Entité / Assoc."), tr("Code"), tr("Type"), tr("Contraintes"), tr("Description")});
    dictTbl->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    dictTbl->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    dictTbl->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    dictTbl->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    dictTbl->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    dictTbl->setEditTriggers(QAbstractItemView::NoEditTriggers);
    for (int i = 0; i < resPg.dictionary.size(); ++i) {
        const auto& e = resPg.dictionary[i];
        dictTbl->setItem(i, 0, new QTableWidgetItem(e.entityOrAssoc));
        dictTbl->setItem(i, 1, new QTableWidgetItem(e.isKey ? (QStringLiteral("# ") + e.code) : e.code));
        dictTbl->setItem(i, 2, new QTableWidgetItem(e.type));
        dictTbl->setItem(i, 3, new QTableWidgetItem(e.constraints));
        dictTbl->setItem(i, 4, new QTableWidgetItem(e.description));
    }
    pages->addTab(dictTbl, tr("Dictionnaire (%1)").arg(resPg.dictionary.size()));

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    auto* btnCsv = buttons->addButton(tr("Exporter dictionnaire (CSV)…"), QDialogButtonBox::ActionRole);
    connect(btnCsv, &QPushButton::clicked, &dlg, [&] {
        QString p = QFileDialog::getSaveFileName(&dlg, tr("Exporter le dictionnaire"), QString(), tr("CSV (*.csv)"));
        if (p.isEmpty()) return;
        if (!p.endsWith(QStringLiteral(".csv"), Qt::CaseInsensitive)) p += QStringLiteral(".csv");
        QSaveFile f(p);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return;
        QTextStream ts(&f);
        ts << "Entite_Association;Code;Type;Contraintes;Description\n";
        for (const auto& e : resPg.dictionary) {
            auto esc = [](QString v) { return QStringLiteral("\"") + v.replace('"', QStringLiteral("\"\"")).replace('\n', ' ') + QStringLiteral("\""); };
            ts << esc(e.entityOrAssoc) << ';' << esc(e.code) << ';' << esc(e.type) << ';'
               << esc(e.constraints) << ';' << esc(e.description) << '\n';
        }
        f.commit();
    });
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    auto* lay = new QVBoxLayout(&dlg);
    lay->addWidget(pages, 1);
    lay->addWidget(buttons);
    dlg.exec();
}

void MainWindow::loadExampleModel()
{
    DocumentTab* doc = currentDoc();
    if (!doc) return;
    if (!doc->scene->undo->isClean() && !maybeSaveTab(m_tabs->currentIndex())) return;
    loadExample(doc->scene);
    doc->view->fitContent();
}

// ---------------------------------------------------------------- Auto-save & Recovery
QString MainWindow::autosaveDir() const
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return base + QStringLiteral("/autosave");
}

void MainWindow::configureAutoSaveTimer()
{
    const auto& st = SettingsManager::instance().settings();
    if (st.autoSaveEnabled) {
        m_autoSaveTimer->start(qMax(1, st.autoSaveIntervalMinutes) * 60 * 1000);
    } else {
        m_autoSaveTimer->stop();
        m_statusAutoSave->clear();
    }
}

void MainWindow::performAutoSave()
{
    const auto& st = SettingsManager::instance().settings();
    if (!st.autoSaveEnabled) return;
    QDir dir(autosaveDir());
    if (!dir.exists()) dir.mkpath(QStringLiteral("."));

    bool savedAny = false;
    for (const DocumentTab& doc : m_docs) {
        if (doc.scene->undo->isClean()) continue;
        const QString out = dir.filePath(doc.autosaveId + QStringLiteral(".autosave"));
        QSaveFile f(out);
        if (f.open(QIODevice::WriteOnly)) {
            QJsonObject wrap = doc.scene->toJson();
            wrap[QStringLiteral("_originalPath")] = doc.filePath;
            f.write(QJsonDocument(wrap).toJson(QJsonDocument::Compact));
            if (f.commit()) savedAny = true;
        }
    }
    if (savedAny) {
        m_statusAutoSave->setText(tr("Sauvegarde auto %1").arg(QTime::currentTime().toString(QStringLiteral("HH:mm"))));
    }
}

void MainWindow::removeAutoSaveFile(const DocumentTab& doc)
{
    const QString p = autosaveDir() + QLatin1Char('/') + doc.autosaveId + QStringLiteral(".autosave");
    if (QFile::exists(p)) QFile::remove(p);
}

void MainWindow::checkCrashRecovery()
{
    if (!SettingsManager::instance().settings().crashRecoveryEnabled) return;
    QDir dir(autosaveDir());
    if (!dir.exists()) return;
    const QStringList files = dir.entryList({QStringLiteral("*.autosave")}, QDir::Files);
    if (files.isEmpty()) return;

    const auto ans = QMessageBox::question(
        this,
        tr("Récupération automatique"),
        tr("%1 sauvegarde(s) automatique(s) non fermée(s) ont été trouvée(s).\nSouhaitez-vous les restaurer ?")
            .arg(files.size()),
        QMessageBox::Yes | QMessageBox::No);
    for (const QString& fn : files) {
        const QString fp = dir.filePath(fn);
        if (ans == QMessageBox::Yes) {
            QFile f(fp);
            if (f.open(QIODevice::ReadOnly)) {
                const QJsonDocument d = QJsonDocument::fromJson(f.readAll());
                if (d.isObject()) {
                    DocumentTab* tab = createNewTab(tr("Récupéré"), d.object());
                    tab->scene->undo->push(new SnapshotCommand(tab->scene, tr("Récupération"), QJsonObject(), d.object()));
                }
            }
        }
        QFile::remove(fp);
    }
}

void MainWindow::closeEvent(QCloseEvent* e)
{
    for (int i = m_tabs->count() - 1; i >= 0; --i) {
        if (!maybeSaveTab(i)) {
            e->ignore();
            return;
        }
    }
    for (const DocumentTab& doc : m_docs) removeAutoSaveFile(doc);
    SettingsManager::instance().saveWindowState(saveGeometry(), saveState());
    e->accept();
}

} // namespace merise
