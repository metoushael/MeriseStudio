#include "mainwindow.h"
#include "merise.h"
#include <QDialog>
#include <QPlainTextEdit>
#include <QVBoxLayout>
#include <QAction>
#include <QCloseEvent>
#include <QDockWidget>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QJsonDocument>
#include <QListWidget>
#include <QMessageBox>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QSaveFile>
#include <QStatusBar>
#include <QTabWidget>
#include <QToolBar>
#include <QToolBox>
#include <functional>

static QPixmap shapeThumb(Kind k)
{
    ShapeItem s(k, defaultText(k));
    QPixmap pm(64, 40);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF b = s.body();
    const qreal sc = qMin(56.0 / b.width(), 32.0 / b.height());
    p.translate(32, 20);
    p.scale(sc, sc);
    QStyleOptionGraphicsItem opt;
    s.paint(&p, &opt, nullptr);
    return pm;
}

static QPixmap linkThumb(bool arrow)
{
    QPixmap pm(64, 40);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor("#3B3B3B"), 1.5));
    p.drawLine(8, 20, 56, 20);
    if (arrow) {
        p.setBrush(QColor("#3B3B3B"));
        p.drawPolygon(QPolygonF() << QPointF(56, 20) << QPointF(46, 15) << QPointF(46, 25));
    }
    return pm;
}

MainWindow::MainWindow()
{
    scene = new DiagramScene(this);
    view = new DiagramView(scene);
    setCentralWidget(view);
    buildPalette();
    buildRibbon();

    connect(scene, &DiagramScene::toolChanged, this, [this](int t) {
        statusBar()->showMessage(
            t == DiagramScene::Place   ? tr("Cliquez sur la page pour placer la forme.") :
            t == DiagramScene::Connect ? tr("Glissez d'une forme à une autre pour les relier. Échap pour terminer.") :
                                         tr("Double-clic sur une forme ou une liaison pour la modifier. Ctrl + molette pour zoomer."));
    });
    connect(scene->undo, &QUndoStack::cleanChanged, this, [this](bool) { updateTitle(); });
    statusBar()->showMessage(tr("Prêt."));
    updateTitle();

    setStyleSheet(QStringLiteral(
        "QMainWindow{background:#F3F3F3;}"
        "QTabWidget::pane{border:0;border-top:1px solid #D0D0D0;background:#F7F7F7;}"
        "QTabBar{background:#2B579A;}"
        "QTabBar::tab{color:#E8EEF8;padding:7px 20px;background:#2B579A;border:0;}"
        "QTabBar::tab:selected{background:#F7F7F7;color:#2B579A;font-weight:600;}"
        "QTabBar::tab:hover:!selected{background:#3E6DB5;}"
        "QToolBar{background:#F7F7F7;border:0;spacing:2px;padding:4px 8px;}"
        "QToolBar::separator{background:#D0D0D0;width:1px;margin:4px 8px;}"
        "QToolButton{padding:6px 12px;border:1px solid transparent;border-radius:3px;color:#222;}"
        "QToolButton:hover{background:#E1E9F5;border-color:#B7C9E6;}"
        "QToolButton:checked,QToolButton:pressed{background:#CBDCF3;border-color:#8FB0DE;}"
        "QToolBox::tab{background:#EDEFF2;color:#222;font-weight:600;padding:6px;}"
        "QToolBox::tab:selected{background:#DCE6F4;color:#1F3864;}"
        "QListWidget{background:white;border:0;outline:0;}"
        "QListWidget::item{padding:6px 8px;}"
        "QListWidget::item:selected{background:#CBDCF3;color:#111;}"
        "QDockWidget::title{background:#EDEFF2;padding:6px;font-weight:600;}"
        "QStatusBar{background:#2B579A;color:white;}"));
}

void MainWindow::buildPalette()
{
    struct Entry { QString name; int id; };   // id >= 0 : forme ; -1 : liaison ; -2 : liaison fléchée
    auto* box = new QToolBox;
    auto page = [&](const QString& title, const QList<Entry>& entries) {
        auto* list = new QListWidget;
        list->setIconSize(QSize(64, 40));
        list->setFocusPolicy(Qt::NoFocus);
        for (const Entry& e : entries) {
            QPixmap pm = e.id >= 0 ? shapeThumb(Kind(e.id)) : linkThumb(e.id == -2);
            auto* it = new QListWidgetItem(QIcon(pm), e.name, list);
            it->setData(Qt::UserRole, e.id);
        }
        connect(list, &QListWidget::itemClicked, this, [this](QListWidgetItem* it) {
            const int id = it->data(Qt::UserRole).toInt();
            if (id >= 0) scene->setTool(DiagramScene::Place, Kind(id));
            else scene->setTool(DiagramScene::Connect, Kind::Entity, id == -2);
        });
        box->addItem(list, title);
    };
    page(tr("MCD"), {{tr("Entité"), int(Kind::Entity)}, {tr("Association"), int(Kind::Association)}, {tr("Liaison"), -1}});
    page(tr("MLD / MPD"), {{tr("Table"), int(Kind::Table)}, {tr("Liaison fléchée"), -2}});
    page(tr("MCT / MOT"), {{tr("Événement"), int(Kind::Event)}, {tr("Opération"), int(Kind::Operation)},
                           {tr("Acteur / domaine"), int(Kind::Actor)}, {tr("Condition"), int(Kind::Decision)},
                           {tr("Flux"), -2}});
    page(tr("Général"), {{tr("Rectangle"), int(Kind::Rect)}, {tr("Ellipse"), int(Kind::Ellipse)},
                         {tr("Texte"), int(Kind::Text)}, {tr("Ligne"), -1}, {tr("Flèche"), -2}});

    auto* dock = new QDockWidget(tr("Formes"));
    dock->setWidget(box);
    dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
    dock->setMinimumWidth(230);
    addDockWidget(Qt::LeftDockWidgetArea, dock);
}

void MainWindow::buildRibbon()
{
    auto* tabs = new QTabWidget;
    tabs->setDocumentMode(true);
    setMenuWidget(tabs);

    auto bar = [&](const QString& name) {
        auto* tb = new QToolBar;
        tb->setMovable(false);
        tb->setToolButtonStyle(Qt::ToolButtonTextOnly);
        tabs->addTab(tb, name);
        return tb;
    };
    auto add = [&](QToolBar* tb, const QString& text, const QString& keys, std::function<void()> fn) {
        auto* a = new QAction(text, this);
        if (!keys.isEmpty()) { a->setShortcut(QKeySequence(keys)); addAction(a); }   // actif même si l'onglet est masqué
        connect(a, &QAction::triggered, this, [fn] { fn(); });
        tb->addAction(a);
        return a;
    };
    auto toggle = [&](QToolBar* tb, const QString& text, bool on, std::function<void(bool)> fn) {
        auto* a = new QAction(text, this);
        a->setCheckable(true);
        a->setChecked(on);
        connect(a, &QAction::toggled, this, [fn](bool c) { fn(c); });
        tb->addAction(a);
    };

    // --- Fichier
    QToolBar* f = bar(tr("Fichier"));
    add(f, tr("Nouveau"), "Ctrl+N", [this] { newDoc(); });
    add(f, tr("Ouvrir"), "Ctrl+O", [this] { open(); });
    add(f, tr("Enregistrer"), "Ctrl+S", [this] { save(false); });
    add(f, tr("Enregistrer sous"), "Ctrl+Shift+S", [this] { save(true); });
    f->addSeparator();
    add(f, tr("Exporter en PNG"), "", [this] { exportPng(); });
    add(f, tr("Exporter en PDF"), "", [this] { exportPdf(); });
    f->addSeparator();
    add(f, tr("Quitter"), "Ctrl+Q", [this] { close(); });

    // --- Accueil
    QToolBar* h = bar(tr("Accueil"));
    QAction* u = scene->undo->createUndoAction(this, tr("Annuler"));
    u->setShortcut(QKeySequence("Ctrl+Z"));
    QAction* r = scene->undo->createRedoAction(this, tr("Rétablir"));
    r->setShortcut(QKeySequence("Ctrl+Y"));
    addAction(u); addAction(r);
    h->addAction(u); h->addAction(r);
    h->addSeparator();
    add(h, tr("Pointeur"), "", [this] { scene->setTool(DiagramScene::Pointer); });
    add(h, tr("Liaison"), "", [this] { scene->setTool(DiagramScene::Connect, Kind::Entity, false); });
    add(h, tr("Liaison fléchée"), "", [this] { scene->setTool(DiagramScene::Connect, Kind::Entity, true); });
    h->addSeparator();
    add(h, tr("Supprimer"), "", [this] { scene->removeSelected(); });
    add(h, tr("Tout sélectionner"), "Ctrl+A", [this] { for (QGraphicsItem* it : scene->items()) it->setSelected(true); });

    // --- Apprendre
    QToolBar* m = bar(tr("Apprendre"));
    auto verify = [this](bool announceSuccess) {
        const merise::Report rep = merise::check(scene);
        scene->clearSelection();
        for (ShapeItem* s : rep.faulty) s->setSelected(true);
        QString msg;
        if (!rep.errors.isEmpty()) msg += tr("À corriger :\n• ") + rep.errors.join("\n• ") + "\n\n";
        if (!rep.warnings.isEmpty()) msg += tr("Conseils :\n• ") + rep.warnings.join("\n• ");
        if (msg.isEmpty() && announceSuccess) msg = tr("Aucune erreur détectée dans ce MCD.");
        if (!rep.errors.isEmpty() || announceSuccess) QMessageBox::information(this, tr("Vérification"), msg);
        return rep.errors.isEmpty();
    };
    add(m, tr("Vérifier le MCD"), "F5", [verify] { verify(true); });
    add(m, tr("Générer MLD et SQL"), "F6", [this, verify] {
        if (!verify(false)) return;
        const merise::Result res = merise::convert(scene);
        QDialog dlg(this);
        dlg.setWindowTitle(tr("MLD et SQL"));
        dlg.resize(720, 520);
        auto* pages = new QTabWidget;
        auto page = [&](const QString& title, const QString& text) {
            auto* edit = new QPlainTextEdit(text);
            edit->setReadOnly(true);
            pages->addTab(edit, title);
        };
        page(tr("MLD"), res.mld);
        page(tr("SQL (MySQL / PostgreSQL)"), res.sql);
        auto* layout = new QVBoxLayout(&dlg);
        layout->addWidget(pages);
        dlg.exec();
    });
    add(m, tr("Charger un exemple"), "", [this] { if (maybeSave()) merise::loadExample(scene); });

    // --- Disposition
    QToolBar* d = bar(tr("Disposition"));
    add(d, tr("Aligner à gauche"), "", [this] { scene->alignSelected(0); });
    add(d, tr("Aligner en haut"), "", [this] { scene->alignSelected(1); });
    add(d, tr("Centrer horizontalement"), "", [this] { scene->alignSelected(2); });
    add(d, tr("Centrer verticalement"), "", [this] { scene->alignSelected(3); });
    d->addSeparator();
    toggle(d, tr("Magnétisme de la grille"), true, [](bool c) { snapOn() = c; });
    toggle(d, tr("Afficher la grille"), true, [this](bool c) { scene->showGrid = c; scene->invalidate(QRectF(), QGraphicsScene::BackgroundLayer); });

    // --- Affichage
    QToolBar* v = bar(tr("Affichage"));
    add(v, tr("Zoom +"), "Ctrl++", [this] { view->zoomBy(1.25); });
    add(v, tr("Zoom -"), "Ctrl+-", [this] { view->zoomBy(0.8); });
    add(v, tr("100 %"), "Ctrl+0", [this] { view->zoomReset(); });
    add(v, tr("Ajuster au contenu"), "", [this] {
        if (scene->items().isEmpty()) return;
        view->fitInView(scene->itemsBoundingRect().adjusted(-40, -40, 40, 40), Qt::KeepAspectRatio);
    });
}

void MainWindow::updateTitle()
{
    const QString name = filePath.isEmpty() ? tr("Sans titre") : QFileInfo(filePath).fileName();
    setWindowTitle(QStringLiteral("%1%2 — Merise Studio").arg(name, scene->undo->isClean() ? QString() : QStringLiteral(" *")));
}

bool MainWindow::maybeSave()
{
    if (scene->undo->isClean()) return true;
    const auto b = QMessageBox::question(this, tr("Merise Studio"), tr("Enregistrer les modifications ?"),
                                         QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    if (b == QMessageBox::Save) return save(false);
    return b == QMessageBox::Discard;
}

void MainWindow::closeEvent(QCloseEvent* e)
{
    if (maybeSave()) e->accept(); else e->ignore();
}

void MainWindow::newDoc()
{
    if (!maybeSave()) return;
    scene->undo->clear();
    scene->fromJson(QJsonObject());
    filePath.clear();
    scene->undo->setClean();
    updateTitle();
}

bool MainWindow::save(bool saveAs)
{
    QString p = filePath;
    if (saveAs || p.isEmpty()) {
        p = QFileDialog::getSaveFileName(this, tr("Enregistrer le schéma"), filePath, tr("Schéma Merise (*.merise)"));
        if (p.isEmpty()) return false;
        if (!p.endsWith(".merise", Qt::CaseInsensitive)) p += ".merise";
    }
    QSaveFile f(p);
    if (!f.open(QIODevice::WriteOnly)) { QMessageBox::warning(this, tr("Erreur"), tr("Impossible d'écrire le fichier.")); return false; }
    f.write(QJsonDocument(scene->toJson()).toJson(QJsonDocument::Indented));
    if (!f.commit()) { QMessageBox::warning(this, tr("Erreur"), tr("Échec de l'enregistrement.")); return false; }
    filePath = p;
    scene->undo->setClean();
    updateTitle();
    return true;
}

void MainWindow::open()
{
    if (!maybeSave()) return;
    const QString p = QFileDialog::getOpenFileName(this, tr("Ouvrir un schéma"), QString(), tr("Schéma Merise (*.merise)"));
    if (p.isEmpty()) return;
    QFile f(p);
    if (!f.open(QIODevice::ReadOnly)) { QMessageBox::warning(this, tr("Erreur"), tr("Impossible de lire le fichier.")); return; }
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) { QMessageBox::warning(this, tr("Erreur"), tr("Fichier invalide.")); return; }
    scene->undo->clear();
    scene->fromJson(doc.object());
    filePath = p;
    scene->undo->setClean();
    updateTitle();
}

void MainWindow::exportPng()
{
    if (scene->items().isEmpty()) { QMessageBox::information(this, tr("Export"), tr("Le schéma est vide.")); return; }
    QString p = QFileDialog::getSaveFileName(this, tr("Exporter en PNG"), QString(), tr("Image PNG (*.png)"));
    if (p.isEmpty()) return;
    if (!p.endsWith(".png", Qt::CaseInsensitive)) p += ".png";
    scene->clearSelection();
    const QRectF r = scene->itemsBoundingRect().adjusted(-10, -10, 10, 10);
    QImage img((r.size() * 2).toSize(), QImage::Format_ARGB32);
    img.fill(Qt::white);
    scene->exporting = true;
    { QPainter pt(&img); pt.setRenderHint(QPainter::Antialiasing); scene->render(&pt, QRectF(), r); }
    scene->exporting = false;
    if (!img.save(p)) QMessageBox::warning(this, tr("Erreur"), tr("Échec de l'export."));
}

void MainWindow::exportPdf()
{
    if (scene->items().isEmpty()) { QMessageBox::information(this, tr("Export"), tr("Le schéma est vide.")); return; }
    QString p = QFileDialog::getSaveFileName(this, tr("Exporter en PDF"), QString(), tr("Document PDF (*.pdf)"));
    if (p.isEmpty()) return;
    if (!p.endsWith(".pdf", Qt::CaseInsensitive)) p += ".pdf";
    scene->clearSelection();
    const QRectF r = scene->itemsBoundingRect().adjusted(-10, -10, 10, 10);
    scene->exporting = true;
    {
        QPdfWriter w(p);
        w.setPageLayout(QPageLayout(QPageSize(QPageSize::A4), QPageLayout::Landscape, QMarginsF(12, 12, 12, 12), QPageLayout::Millimeter));
        w.setTitle(QStringLiteral("Schéma Merise"));
        QPainter pt(&w);
        if (pt.isActive()) { pt.setRenderHint(QPainter::Antialiasing); scene->render(&pt, QRectF(), r, Qt::KeepAspectRatio); }
    }
    scene->exporting = false;
}
