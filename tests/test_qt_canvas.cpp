#include "../src/canvas/diagram.h"
#include "../src/core/merise.h"
#include "../src/core/settings.h"

#include <QFile>
#include <QImage>
#include <QTemporaryDir>
#include <QtTest/QtTest>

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
};

QTEST_MAIN(TestMeriseCanvas)
#include "test_qt_canvas.moc"
