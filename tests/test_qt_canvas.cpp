#include "../src/canvas/diagram.h"
#include "../src/core/i18n.h"
#include "../src/core/merise.h"
#include "../src/core/settings.h"
#include "../src/ui/exercisepackage.h"
#include "../src/ui/sqleditorwidget.h"

#include <QFile>
#include <QImage>
#include <QPainter>
#include <QRegularExpression>
#include <QSet>
#include <QTemporaryDir>
#include <QtTest/QtTest>
#include <cmath>

using namespace merise;

class TestMeriseCanvas : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        auto s = AppSettings::fromJson(QJsonObject());
        s.themeId = QStringLiteral("light_neutral");
        s.showGrid = true;
        s.gridSize = 20;
        s.gridStyle = GridStyle::Lines;
        s.snapToGrid = true;
        s.snapTarget = SnapTarget::TopLeft;
        SettingsManager::instance().apply(s, false);
    }

    void testGridVisibleAndNoViewBackgroundBrush()
    {
        DiagramScene scene;
        DiagramView view(&scene);

        // Bug 2 fix: view MUST NOT override scene backgroundBrush
        QCOMPARE(view.backgroundBrush().style(), Qt::NoBrush);

        // Render blank background at 1:1 to verify grid lines are actually painted
        QImage img(200, 200, QImage::Format_ARGB32);
        img.fill(Qt::magenta);
        {
            QPainter p(&img);
            scene.render(&p, QRectF(0, 0, 200, 200), QRectF(-100, -100, 200, 200));
        }
        const QColor pageWhite = SettingsManager::instance().activePalette().pageBg;
        bool sawGridPixel = false;
        bool sawPageWhite = false;
        for (int y = 0; y < img.height(); ++y) {
            for (int x = 0; x < img.width(); ++x) {
                const QColor c = img.pixelColor(x, y);
                if (c == pageWhite) sawPageWhite = true;
                else if (c != Qt::magenta) sawGridPixel = true;
            }
        }
        QVERIFY(sawPageWhite);
        QVERIFY(sawGridPixel);
    }

    void testFontsUsePixelSizeForPdfParity()
    {
        // Bug 1 fix: fonts must NEVER use pointSize
        const QFont base = ShapeItem::baseFont();
        const QFont card = ShapeItem::cardFont();
        QVERIFY(base.pixelSize() > 0);
        QCOMPARE(base.pointSize(), -1);
        QVERIFY(card.pixelSize() > 0);
        QCOMPARE(card.pointSize(), -1);
    }

    void testExportsPngPdfSvg()
    {
        DiagramScene scene;
        loadExample(&scene);

        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        // PNG regression
        const QString pngPath = dir.filePath(QStringLiteral("test.png"));
        QVERIFY(scene.exportToPng(pngPath));
        QImage png(pngPath);
        QVERIFY(!png.isNull());
        QVERIFY(png.width() > 200 && png.height() > 100);
        QCOMPARE(png.pixelColor(0, 0), QColor(Qt::white));

        // PDF fix verification
        const QString pdfPath = dir.filePath(QStringLiteral("test.pdf"));
        QVERIFY(scene.exportToPdf(pdfPath));
        QFile pdfFile(pdfPath);
        QVERIFY(pdfFile.open(QIODevice::ReadOnly));
        const QByteArray pdfData = pdfFile.readAll();
        QVERIFY(pdfData.startsWith("%PDF-"));
        QVERIFY(pdfData.size() > 1000);

        // SVG vector export
        const QString svgPath = dir.filePath(QStringLiteral("test.svg"));
        QVERIFY(scene.exportToSvg(svgPath));
        QFile svgFile(svgPath);
        QVERIFY(svgFile.open(QIODevice::ReadOnly));
        const QByteArray svgData = svgFile.readAll();
        QVERIFY(svgData.contains("<svg"));
        QVERIFY(svgData.contains("CLIENT"));
    }

    void testSnapTopLeftAlignsOddShapesOntoGrid()
    {
        DiagramScene scene;
        auto* s = scene.addShapeAt(Kind::Entity, QPointF(12, 17));
        // Left & top edges must fall cleanly on 20px grid lines
        const QRectF b = s->sceneBody();
        QCOMPARE(qRound(b.left()) % 20, 0);
        QCOMPARE(qRound(b.top()) % 20, 0);
    }

    void testDispositionAlignDistributeMatchSizeZOrder()
    {
        DiagramScene scene;
        const bool old = snapSuspended();
        snapSuspended() = true;
        auto* a = scene.addShapeAt(Kind::Entity, QPointF(-200, 0), QStringLiteral("A\n#id_a"));
        auto* b = scene.addShapeAt(Kind::Entity, QPointF(-40, 60), QStringLiteral("B\n#id_b\nlong_attribute_name"));
        auto* c = scene.addShapeAt(Kind::Entity, QPointF(200, 120), QStringLiteral("C\n#id_c"));
        snapSuspended() = old;

        a->setSelected(true);
        b->setSelected(true);
        c->setSelected(true);

        scene.alignSelected(geom::AlignMode::Top);
        QVERIFY(qAbs(a->sceneBody().top() - b->sceneBody().top()) < 1e-3);
        QVERIFY(qAbs(a->sceneBody().top() - c->sceneBody().top()) < 1e-3);

        scene.distributeSelected(geom::DistributeMode::Horizontal);
        const qreal gap1 = b->sceneBody().left() - a->sceneBody().right();
        const qreal gap2 = c->sceneBody().left() - b->sceneBody().right();
        QVERIFY(qAbs(gap1 - gap2) < 1e-3);

        scene.matchSizeSelected(geom::MatchSizeMode::Width);
        QVERIFY(qAbs(a->size.width() - b->size.width()) < 1e-3);
        QVERIFY(qAbs(c->size.width() - b->size.width()) < 1e-3);

        scene.clearSelection();
        a->setSelected(true);
        scene.zOrderSelected(DiagramScene::BringToFront);
        QVERIFY(a->zValue() > b->zValue());
        QVERIFY(a->zValue() > c->zValue());
    }

    void testUndoRedoDuplicateAndGrouping()
    {
        DiagramScene scene;
        const QJsonObject before = scene.toJson();
        auto* a = scene.addShapeAt(Kind::Entity, QPointF(0, 0), QStringLiteral("A\n#id"));
        auto* b = scene.addShapeAt(Kind::Association, QPointF(200, 0), QStringLiteral("REL"));
        scene.commit(QStringLiteral("Init"), before);
        QCOMPARE(scene.allShapes().size(), 2);

        a->setSelected(true);
        b->setSelected(true);
        scene.groupSelected();
        QVERIFY(!a->groupId.isEmpty());
        QCOMPARE(a->groupId, b->groupId);

        scene.duplicateSelected();
        QCOMPARE(scene.allShapes().size(), 4);

        scene.undo->undo();
        QCOMPARE(scene.allShapes().size(), 2);
        scene.undo->redo();
        QCOMPARE(scene.allShapes().size(), 4);
    }

    void testReflexiveLinkAndSafeTeardown()
    {
        auto* scene = new DiagramScene;
        auto* e = scene->addShapeAt(Kind::Entity, QPointF(0, 0), QStringLiteral("EMPLOYE\n#id_emp"));
        auto* l = scene->addLink(e, e, false, QStringLiteral("0,N"), QStringLiteral("0,1"));
        QVERIFY(l->isReflexive());

        const QJsonObject json = scene->toJson();
        scene->fromJson(json);
        QCOMPARE(scene->allLinks().size(), 1);
        QVERIFY(scene->allLinks().first()->isReflexive());

        // Delete scene directly without wipe() to verify null-safe destructor
        delete scene;
    }

    void testLayersVisibilityAndLock()
    {
        DiagramScene scene;
        auto* a = scene.addShapeAt(Kind::Entity, QPointF(0, 0), QStringLiteral("E1\n#id"));
        const QString ly2 = scene.addLayer(QStringLiteral("Notes"));
        a->setSelected(true);
        scene.moveSelectedToLayer(ly2);
        QCOMPARE(a->layerId, ly2);

        scene.setLayerVisible(ly2, false);
        QVERIFY(!a->isVisible());

        scene.setLayerVisible(ly2, true);
        QVERIFY(a->isVisible());
    }

    void testSettingsRoundTripAndThemes()
    {
        const auto themes = builtInThemes();
        QVERIFY(themes.size() >= 6);

        AppSettings s = AppSettings::fromJson(QJsonObject());
        s.themeId = QStringLiteral("custom");
        s.customPalette.accent = QColor("#E11D48");
        s.gridSize = 25;
        s.gridStyle = GridStyle::Dots;
        s.fontPixelSize = 15;
        s.pageFormat = PageFormat::A3;

        const AppSettings restored = AppSettings::fromJson(s.toJson());
        QCOMPARE(restored.themeId, QStringLiteral("custom"));
        QCOMPARE(restored.customPalette.accent, QColor("#E11D48"));
        QCOMPARE(restored.gridSize, 25);
        QCOMPARE(restored.gridStyle, GridStyle::Dots);
        QCOMPARE(restored.fontPixelSize, 15);
        QCOMPARE(restored.pageFormat, PageFormat::A3);
    }

    void testMeriseCheckAndSqlDialects()
    {
        DiagramScene scene;
        loadExample(&scene);
        const Report okRep = check(&scene);
        QVERIFY(okRep.errors.isEmpty());

        const Result pg = convert(&scene, SqlDialect::PostgreSQL);
        QVERIFY(pg.sql.contains(QStringLiteral("CREATE TABLE")));
        QVERIFY(pg.sql.contains(QStringLiteral("ALTER TABLE")));
        QVERIFY(pg.sql.contains(QStringLiteral("ADD CONSTRAINT")));

        const Result sq = convert(&scene, SqlDialect::SQLite);
        QVERIFY(sq.sql.contains(QStringLiteral("PRAGMA foreign_keys = ON")));
        QVERIFY(!sq.sql.contains(QStringLiteral("ALTER TABLE")));
        QVERIFY(sq.sql.contains(QStringLiteral("FOREIGN KEY")));

        // Faulty entity without #identifiant
        scene.addShapeAt(Kind::Entity, QPointF(0, 200), QStringLiteral("BROKEN\nnom"));
        const Report badRep = check(&scene);
        QVERIFY(!badRep.errors.isEmpty());
        QVERIFY(!badRep.faulty.isEmpty());
    }

    void testMerise2CompleteExample()
    {
        DiagramScene scene;
        loadCompleteExample(&scene);
        const Report rep = check(&scene);
        QVERIFY2(rep.errors.isEmpty(), qPrintable(rep.errors.join(QStringLiteral(" | "))));

        // Verify reflexive, ternary, and relative ID info diagnostics were emitted
        bool sawReflexive = false, sawTernary = false, sawRelative = false;
        for (const Issue& iss : rep.issues) {
            if (iss.code == QStringLiteral("ASS-003")) sawReflexive = true;
            if (iss.code == QStringLiteral("ASS-004")) sawTernary = true;
            if (iss.code == QStringLiteral("REL-001")) sawRelative = true;
        }
        QVERIFY(sawReflexive);
        QVERIFY(sawTernary);
        QVERIFY(sawRelative);

        const Result pg = convert(&scene, SqlDialect::PostgreSQL);
        QVERIFY(pg.sql.contains(QStringLiteral("SERIAL")));
        QVERIFY(pg.sql.contains(QStringLiteral("REFERENCES PERSONNE(id_personne)")));
        QVERIFY(pg.sql.contains(QStringLiteral("PRIMARY KEY (id_commande, num_ligne)")));
        QVERIFY(pg.sql.contains(QStringLiteral("id_employe_manager")));
        QVERIFY(pg.sql.contains(QStringLiteral("CREATE TABLE LIVRER")));
        QVERIFY(pg.sql.contains(QStringLiteral("PRIMARY KEY (id_commande, id_produit, id_entrepot)")));

        const Result my = convert(&scene, SqlDialect::MySQL);
        QVERIFY(my.sql.contains(QStringLiteral("AUTO_INCREMENT")));

        const Result sq = convert(&scene, SqlDialect::SQLite);
        QVERIFY(sq.sql.contains(QStringLiteral("AUTOINCREMENT")));
    }

    void testStructuredAttributesRoundTripV3()
    {
        DiagramScene scene;
        auto* e = scene.addShapeAt(Kind::Entity, QPointF(0, 0), QStringLiteral("COMPTE"));
        QList<AttributeDef> attrs;
        attrs << AttributeDef{QStringLiteral("id_compte"), QStringLiteral("INT"), true, true, false, true, {}};
        attrs << AttributeDef{QStringLiteral("email"), QStringLiteral("VARCHAR(120)"), false, true, true, false, {}};
        attrs << AttributeDef{QStringLiteral("solde"), QStringLiteral("DECIMAL(10,2)"), false, true, false, false, QStringLiteral("0.00")};
        scene.applyShapeStructuredProperties(e, QStringLiteral("COMPTE"), attrs, {}, QStringLiteral("Compte bancaire"),
                                             QPointF(20, 40), e->size, false, scene.activeLayerId, true);

        const QJsonObject json = scene.toJson();
        QCOMPARE(json.value(QStringLiteral("version")).toInt(), 3);

        DiagramScene loaded;
        loaded.fromJson(json);
        const auto shapes = loaded.allShapes();
        QCOMPARE(shapes.size(), 1);
        ShapeItem* re = shapes.first();
        QCOMPARE(re->attributes.size(), 3);
        QVERIFY(re->attributes[0].primaryKey);
        QVERIFY(re->attributes[0].autoIncrement);
        QVERIFY(re->attributes[1].unique);
        QVERIFY(re->attributes[1].notNull);
        QCOMPARE(re->attributes[2].defaultValue, QStringLiteral("0.00"));

        const Result my = convert(&loaded, SqlDialect::MySQL);
        QVERIFY(my.sql.contains(QStringLiteral("UNIQUE")));
        QVERIFY(my.sql.contains(QStringLiteral("DEFAULT 0.00")));
        QVERIFY(my.sql.contains(QStringLiteral("AUTO_INCREMENT")));
    }

    void testSqlReservedKeywordWarning()
    {
        DiagramScene scene;
        scene.addShapeAt(Kind::Entity, QPointF(0, 0), QStringLiteral("ORDER\n#id_order : INT\ngroup : VARCHAR(40)"));
        const Report rep = check(&scene);
        bool sawEntityWarn = false, sawAttrWarn = false;
        for (const Issue& iss : rep.issues) {
            if (iss.code == QStringLiteral("SQL-001")) sawEntityWarn = true;
            if (iss.code == QStringLiteral("SQL-002")) sawAttrWarn = true;
        }
        QVERIFY(sawEntityWarn);
        QVERIFY(sawAttrWarn);
    }

    void testAutoLayoutAndUndo()
    {
        DiagramScene scene;
        const bool old = snapSuspended();
        snapSuspended() = true;
        auto* a = scene.addShapeAt(Kind::Entity, QPointF(0, 0), QStringLiteral("A\n#id_a : INT"));
        auto* b = scene.addShapeAt(Kind::Entity, QPointF(10, 10), QStringLiteral("B\n#id_b : INT"));
        auto* c = scene.addShapeAt(Kind::Entity, QPointF(20, 20), QStringLiteral("C\n#id_c : INT"));
        snapSuspended() = old;
        scene.commit(QStringLiteral("setup"), QJsonObject());

        const QPointF origA = a->pos();
        const QPointF origB = b->pos();
        const QPointF origC = c->pos();
        QVERIFY(a->sceneBody().intersects(b->sceneBody()));

        scene.autoLayout();
        QVERIFY(!a->sceneBody().intersects(b->sceneBody()));
        QVERIFY(!b->sceneBody().intersects(c->sceneBody()));

        scene.undo->undo();
        const auto afterUndo = scene.allShapes();
        QCOMPARE(afterUndo.size(), 3);
        bool matchedOrig = false;
        for (ShapeItem* s : afterUndo) {
            if (s->title() == QStringLiteral("A") && s->pos() == origA) matchedOrig = true;
        }
        QVERIFY(matchedOrig);
        Q_UNUSED(origB); Q_UNUSED(origC);
    }

    void testDataDictionary()
    {
        DiagramScene scene;
        loadExample(&scene);
        const auto dict = buildDataDictionary(&scene);
        QVERIFY(dict.size() >= 6);
        bool sawPk = false;
        for (const auto& entry : dict) {
            if (entry.code == QStringLiteral("id_client") && entry.isKey) sawPk = true;
        }
        QVERIFY(sawPk);
    }

    void testSqlRoundTripMpdAndMcd()
    {
        DiagramScene src;
        loadExample(&src);
        const Result pg = convert(&src, SqlDialect::PostgreSQL);
        const Result sq = convert(&src, SqlDialect::SQLite);

        // MPD mode from PostgreSQL DDL (uses ALTER TABLE ADD CONSTRAINT FOREIGN KEY)
        DiagramScene mpd;
        const auto r1 = importSqlToScene(&mpd, pg.sql, false);
        QVERIFY(!r1.hasErrors());
        QCOMPARE(mpd.allShapes().size(), 4); // CLIENT, COMMANDE, PRODUIT, CONTENIR
        QCOMPARE(mpd.allLinks().size(), 3);
        for (ShapeItem* s : mpd.allShapes()) QCOMPARE(s->kind, Kind::Table);

        // MCD mode from SQLite DDL (uses inline FOREIGN KEY)
        DiagramScene mcd;
        const auto r2 = importSqlToScene(&mcd, sq.sql, true);
        QVERIFY(!r2.hasErrors());
        const auto mcdCheck = check(&mcd);
        QVERIFY2(mcdCheck.errors.isEmpty(), qPrintable(mcdCheck.errors.join(QStringLiteral(" | "))));
        QCOMPARE(shapesOf(&mcd, Kind::Entity).size(), 3);      // CLIENT, COMMANDE, PRODUIT
        QCOMPARE(shapesOf(&mcd, Kind::Association).size(), 2); // CONTENIR + LIER_CLIENT
    }

    void testSqlImportRejectsBrokenSql()
    {
        DiagramScene scene;
        const auto res = importSqlToScene(&scene, QStringLiteral("CREATE TABLE BAD (id INT, id2 INT REFERENCES NO_SUCH(x));"), false);
        QVERIFY(res.hasErrors());
        QVERIFY(scene.allShapes().isEmpty());
    }

    void testLearningAndExercisePackage()
    {
        const auto exos = learn::builtinExercises();
        QVERIFY(exos.size() >= 3);

        // Simple example matches exo-commerce 100%
        DiagramScene simple;
        loadExample(&simple);
        const auto ev1 = learn::evaluateExercise(exos[0], computeModelStats(&simple));
        QCOMPARE(ev1.percent(), 100);

        // Complete Merise 2 example matches exo-merise2 100%
        DiagramScene complete;
        loadCompleteExample(&complete);
        const auto stats2 = computeModelStats(&complete);
        QVERIFY(stats2.hasInheritance);
        QVERIFY(stats2.hasReflexive);
        QVERIFY(stats2.hasTernary);
        QVERIFY(stats2.hasRelativeId);
        const auto ev2 = learn::evaluateExercise(exos[2], stats2);
        QCOMPARE(ev2.percent(), 100);

        // Teacher .mex.json save/load round-trip
        ExercisePackage pkg;
        pkg.exercise = exos[0];
        pkg.referenceDiagram = simple.toJson();
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("exo.mex.json"));
        QVERIFY(pkg.saveToFile(path));

        bool ok = false;
        const ExercisePackage loaded = ExercisePackage::loadFromFile(path, &ok);
        QVERIFY(ok);
        QCOMPARE(QString::fromStdString(loaded.exercise.title), QString::fromStdString(exos[0].title));
        QVERIFY(!loaded.referenceDiagram.isEmpty());
    }

    void testLightThemePaletteIsPureWhite()
    {
        SettingsManager::instance().setTheme(QStringLiteral("light_neutral"));
        const ThemePalette tp = SettingsManager::instance().activePalette();
        QVERIFY(!tp.isDark);
        QCOMPARE(tp.uiBg, QColor("#FFFFFF"));
        QCOMPARE(tp.uiPanelBg, QColor("#FFFFFF"));
        const QPalette pal = SettingsManager::instance().buildPalette();
        QCOMPARE(pal.color(QPalette::Active, QPalette::Window), QColor("#FFFFFF"));
        QCOMPARE(pal.color(QPalette::Active, QPalette::Base), QColor("#FFFFFF"));
        QVERIFY(pal.color(QPalette::Active, QPalette::WindowText).lightness() < 80);
        QVERIFY(pal.color(QPalette::Active, QPalette::Button).lightness() > 220);

        // Dark theme flips cleanly
        SettingsManager::instance().setTheme(QStringLiteral("dark_slate"));
        const QPalette darkPal = SettingsManager::instance().buildPalette();
        QVERIFY(darkPal.color(QPalette::Active, QPalette::Window).lightness() < 80);
        QVERIFY(darkPal.color(QPalette::Active, QPalette::WindowText).lightness() > 180);
    }

    void testLargeDiagramExpandsAndExportsWithoutClipping()
    {
        DiagramScene scene;
        const QRectF basePage = scene.pageRect();
        const qreal dx = basePage.width() * 0.9;
        const qreal dy = basePage.height() * 0.9;

        // Place 4 entities outside all 4 corners of the single initial page
        scene.addShapeAt(Kind::Entity, QPointF(-dx, -dy), QStringLiteral("ENT_TL"));
        scene.addShapeAt(Kind::Entity, QPointF(dx, -dy), QStringLiteral("ENT_TR"));
        scene.addShapeAt(Kind::Entity, QPointF(-dx, dy), QStringLiteral("ENT_BL"));
        scene.addShapeAt(Kind::Entity, QPointF(dx, dy), QStringLiteral("ENT_BR"));

        // 1. Scene auto-expands in all 4 directions
        const QRectF sr = scene.sceneRect();
        const QRectF cb = scene.contentBounds(0.0);
        QVERIFY(sr.contains(cb));

        // 2. Page grid expands beyond 1 page in both axes
        QRectF gridRect;
        const QPair<int, int> dims = scene.pageGridDimensions(&gridRect);
        QVERIFY(dims.first >= 2);
        QVERIFY(dims.second >= 2);
        QVERIFY(gridRect.contains(cb));

        // 3. Grid is painted even outside the initial page bounds (draw.io style)
        const QRectF farRect(gridRect.right() + 100.0, gridRect.bottom() + 100.0, 200.0, 200.0);
        QImage bgImg(200, 200, QImage::Format_ARGB32);
        bgImg.fill(Qt::transparent);
        {
            QPainter pt(&bgImg);
            scene.render(&pt, QRectF(0, 0, 200, 200), farRect);
        }
        QSet<QRgb> bgColors;
        for (int y = 0; y < bgImg.height(); ++y)
            for (int x = 0; x < bgImg.width(); ++x)
                bgColors.insert(bgImg.pixel(x, y));
        QVERIFY(bgColors.size() >= 2); // background fill + grid lines

        // 4. Exports contain the entire diagram with zero clipping
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        // PNG: all 4 outer corners contain drawn pixels (entities)
        const QString pngPath = dir.filePath(QStringLiteral("large.png"));
        QVERIFY(scene.exportToPng(pngPath));
        QImage png(pngPath);
        QVERIFY(!png.isNull());
        auto hasInk = [](const QImage& img, const QRect& box) {
            for (int y = box.top(); y < box.bottom(); y += 2) {
                for (int x = box.left(); x < box.right(); x += 2) {
                    const QColor c(img.pixel(x, y));
                    if (c.red() < 245 || c.green() < 245 || c.blue() < 245) return true;
                }
            }
            return false;
        };
        const int qw = qMax(1, png.width() / 4);
        const int qh = qMax(1, png.height() / 4);
        QVERIFY(hasInk(png, QRect(0, 0, qw, qh)));
        QVERIFY(hasInk(png, QRect(png.width() - qw, 0, qw, qh)));
        QVERIFY(hasInk(png, QRect(0, png.height() - qh, qw, qh)));
        QVERIFY(hasInk(png, QRect(png.width() - qw, png.height() - qh, qw, qh)));

        // SVG: all 4 entity labels are present
        const QString svgPath = dir.filePath(QStringLiteral("large.svg"));
        QVERIFY(scene.exportToSvg(svgPath));
        QFile svgFile(svgPath);
        QVERIFY(svgFile.open(QIODevice::ReadOnly));
        const QString svgText = QString::fromUtf8(svgFile.readAll());
        QVERIFY(svgText.contains(QStringLiteral("ENT_TL")));
        QVERIFY(svgText.contains(QStringLiteral("ENT_TR")));
        QVERIFY(svgText.contains(QStringLiteral("ENT_BL")));
        QVERIFY(svgText.contains(QStringLiteral("ENT_BR")));

        // PDF: FitOnePage = 1 page, MultiPage = dims.first * dims.second (>= 4)
        auto countPdfPages = [](const QString& path) {
            QFile f(path);
            if (!f.open(QIODevice::ReadOnly)) return -1;
            const QByteArray bytes = f.readAll();
            if (!bytes.startsWith("%PDF-")) return -1;
            const QString txt = QString::fromLatin1(bytes);
            const QRegularExpression rx(QStringLiteral("/Type\\s*/Page(?![sA-Za-z])"));
            int count = 0;
            auto it = rx.globalMatch(txt);
            while (it.hasNext()) { it.next(); ++count; }
            return count;
        };

        const QString pdfFit = dir.filePath(QStringLiteral("large_fit.pdf"));
        QVERIFY(scene.exportToPdf(pdfFit, DiagramScene::PdfExportMode::FitOnePage));
        QCOMPARE(countPdfPages(pdfFit), 1);

        const QString pdfMulti = dir.filePath(QStringLiteral("large_multi.pdf"));
        QVERIFY(scene.exportToPdf(pdfMulti, DiagramScene::PdfExportMode::MultiPage));
        QCOMPARE(countPdfPages(pdfMulti), dims.first * dims.second);
        QVERIFY(countPdfPages(pdfMulti) >= 4);

        // 5. fitPageToContent recenters content onto pageRect().center()
        scene.fitPageToContent();
        const QPointF diff = scene.contentBounds(0.0).center() - scene.pageRect().center();
        QVERIFY(std::abs(diff.x()) <= SettingsManager::instance().settings().gridSize);
        QVERIFY(std::abs(diff.y()) <= SettingsManager::instance().settings().gridSize);
    }

    void testDefaultAccentIsWarmStoneAndSqlThemePersists()
    {
        SettingsManager::instance().setTheme(QStringLiteral("light_neutral"));
        const ThemePalette tp = SettingsManager::instance().activePalette();
        QCOMPARE(tp.accent, QColor(QStringLiteral("#AFAA9C")));

        AppSettings s = AppSettings::fromJson(QJsonObject());
        s.sqlEditorTheme = QStringLiteral("dracula");
        const AppSettings back = AppSettings::fromJson(s.toJson());
        QCOMPARE(back.sqlEditorTheme, QStringLiteral("dracula"));
    }

    void testSqlFormatterAndScriptPersistence()
    {
        const QString messy = QStringLiteral("create table clients(id int primary key, nom varchar(100) not null, actif bool);");
        const QString formatted = formatSqlText(messy);
        QVERIFY(formatted.contains(QStringLiteral("CREATE TABLE")));
        QVERIFY(formatted.contains(QStringLiteral("PRIMARY KEY")));
        QVERIFY(formatted.contains(QStringLiteral("VARCHAR(100)")));
        QVERIFY(formatted.contains(QStringLiteral("\n    ")));

        DiagramScene scene;
        scene.sqlScript = QStringLiteral("CREATE TABLE DEMO (id INT PRIMARY KEY);");
        const QJsonObject json = scene.toJson();
        DiagramScene restored;
        restored.fromJson(json);
        QCOMPARE(restored.sqlScript, scene.sqlScript);
    }

    void testLayersDeleteIsolateAndLinkMove()
    {
        DiagramScene scene;
        auto* a = scene.addShapeAt(Kind::Entity, QPointF(0, 0), QStringLiteral("A\n#id_a"));
        auto* b = scene.addShapeAt(Kind::Entity, QPointF(200, 0), QStringLiteral("B\n#id_b"));
        auto* l = scene.addLink(a, b, false, QStringLiteral("0,N"), QStringLiteral("1,1"));
        const QString defLayer = scene.activeLayerId;
        const QString ly2 = scene.addLayer(QStringLiteral("Metier"));

        a->setSelected(true);
        b->setSelected(true);
        scene.moveSelectedToLayer(ly2);
        QCOMPARE(a->layerId, ly2);
        QCOMPARE(b->layerId, ly2);
        QCOMPARE(l->layerId, ly2);

        scene.isolateLayer(defLayer);
        QVERIFY(!a->isVisible());
        scene.showAllLayers();
        QVERIFY(a->isVisible());

        // Remove layer WITH shapes deletes both shapes and their link
        const QString ly3 = scene.addLayer(QStringLiteral("Temp"));
        scene.setActiveLayer(ly3);
        auto* tmp = scene.addShapeAt(Kind::Note, QPointF(400, 0), QStringLiteral("Tmp"));
        QCOMPARE(tmp->layerId, ly3);
        QVERIFY(scene.removeLayer(ly3, true));
        QCOMPARE(scene.allShapes().size(), 2);

        // Remove layer WITHOUT shapes moves shapes to fallback layer
        QVERIFY(scene.removeLayer(ly2, false));
        QCOMPARE(scene.allShapes().size(), 2);
        QCOMPARE(scene.allShapes().first()->layerId, defLayer);
    }

    void testBuiltInEnglishTranslator()
    {
        EnglishTranslator trEn;
        QCOMPARE(trEn.translate("MainWindow", "Calques"), QStringLiteral("Layers"));
        QCOMPARE(trEn.translate("MainWindow", "Plein écran"), QStringLiteral("Fullscreen"));
        QCOMPARE(trEn.translate("MainWindow", "Raccourcis clavier"), QStringLiteral("Keyboard shortcuts"));
        QVERIFY(trEn.translate("MainWindow", "TexteInconnuXYZ").isEmpty());
    }
};

QTEST_MAIN(TestMeriseCanvas)
#include "test_qt_canvas.moc"
