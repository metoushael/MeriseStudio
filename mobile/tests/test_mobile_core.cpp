#include "../src/mobilecontroller.h"
#include "../src/mobileengine.h"
#include "../src/mobileexporter.h"
#include "../src/mobiletypes.h"

#include <QFile>
#include <QImage>
#include <QJsonDocument>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlError>
#include <QQuickStyle>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QtTest/QtTest>

using namespace merise_mobile;

class TestMobileCore : public QObject
{
    Q_OBJECT

private slots:
    void testJsonV3RoundTripCompatibility()
    {
        DocumentData d1;
        loadCompleteExample(d1);
        const QJsonObject j = documentToJson(d1);
        QCOMPARE(j.value(QStringLiteral("app")).toString(), QStringLiteral("MeriseStudio"));
        QCOMPARE(j.value(QStringLiteral("version")).toInt(), 3);

        DocumentData d2;
        documentFromJson(d2, j);
        QCOMPARE(d2.shapes.size(), d1.shapes.size());
        QCOMPARE(d2.links.size(), d1.links.size());

        const auto st = computeModelStats(d2);
        QVERIFY(st.hasInheritance);
        QVERIFY(st.hasReflexive);
        QVERIFY(st.hasTernary);
        QVERIFY(st.hasRelativeId);
    }

    void testMldAndSqlAllDialects()
    {
        DocumentData doc;
        loadSimpleExample(doc);
        const auto rep = checkDocument(doc);
        QCOMPARE(rep.errorCount, 0);

        const auto mysql = generateMldAndSql(doc, SqlDialect::MySQL);
        QVERIFY(mysql.mld.contains(QStringLiteral("CLIENT")));
        QVERIFY(mysql.sql.contains(QStringLiteral("ENGINE=InnoDB")));
        QVERIFY(mysql.sql.contains(QStringLiteral("FOREIGN KEY")));

        const auto pg = generateMldAndSql(doc, SqlDialect::PostgreSQL);
        QVERIFY(pg.sql.contains(QStringLiteral("CREATE TABLE client")));

        const auto sq = generateMldAndSql(doc, SqlDialect::SQLite);
        QVERIFY(sq.sql.contains(QStringLiteral("PRAGMA foreign_keys = ON")));
        QVERIFY(sq.sql.contains(QStringLiteral("INTEGER")));

        QVERIFY(!mysql.dictionary.isEmpty());
    }

    void testSqlImportMcdAndMpd()
    {
        const QString ddl = QStringLiteral(
            "CREATE TABLE client (id_client INT PRIMARY KEY, nom VARCHAR(80));\n"
            "CREATE TABLE commande (num_cmd INT PRIMARY KEY, id_client INT REFERENCES client(id_client));\n"
        );
        DocumentData mcd;
        const auto r1 = importSqlToDocument(mcd, ddl, true);
        QVERIFY(r1.ok);
        QVERIFY(r1.tablesImported == 2);
        QVERIFY(mcd.shapes.size() == 3); // 2 entities + 1 generated association

        DocumentData mpd;
        const auto r2 = importSqlToDocument(mpd, ddl, false);
        QVERIFY(r2.ok);
        QCOMPARE(mpd.shapes.size(), 2);
        QCOMPARE(mpd.links.size(), 1);
    }

    void testLargeDiagramExportsWithoutClipping()
    {
        DocumentData doc;
        doc.ensureDefaultLayer();
        const QRectF base = pageRect(PageFormat::A4, true);
        const qreal dx = base.width() * 0.9;
        const qreal dy = base.height() * 0.9;

        auto place = [&](const QString& label, qreal x, qreal y) {
            ShapeData s;
            s.uid = doc.nextUid++;
            s.kind = Kind::Entity;
            s.text = label + QStringLiteral("\n#id : INT");
            s.syncAttributesFromText();
            s.autoSize();
            s.x = x;
            s.y = y;
            doc.shapes.append(s);
        };
        place(QStringLiteral("ENT_TL"), -dx, -dy);
        place(QStringLiteral("ENT_TR"), dx, -dy);
        place(QStringLiteral("ENT_BL"), -dx, dy);
        place(QStringLiteral("ENT_BR"), dx, dy);

        QRectF gridRect;
        const auto dims = pageGridDimensions(doc, PageFormat::A4, true, &gridRect);
        QVERIFY(dims.first >= 2);
        QVERIFY(dims.second >= 2);

        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        // PNG has ink in all 4 outer quadrants
        const QString pngPath = dir.filePath(QStringLiteral("large.png"));
        QVERIFY(exportDocumentToPng(doc, PageFormat::A4, true, pngPath));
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

        // SVG contains all 4 labels
        const QString svgPath = dir.filePath(QStringLiteral("large.svg"));
        QVERIFY(exportDocumentToSvg(doc, PageFormat::A4, true, svgPath));
        QFile sf(svgPath);
        QVERIFY(sf.open(QIODevice::ReadOnly));
        const QString svgText = QString::fromUtf8(sf.readAll());
        QVERIFY(svgText.contains(QStringLiteral("ENT_TL")));
        QVERIFY(svgText.contains(QStringLiteral("ENT_TR")));
        QVERIFY(svgText.contains(QStringLiteral("ENT_BL")));
        QVERIFY(svgText.contains(QStringLiteral("ENT_BR")));

        // PDF page counts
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
        const QString pdfFit = dir.filePath(QStringLiteral("fit.pdf"));
        QVERIFY(exportDocumentToPdf(doc, PageFormat::A4, true, PdfExportMode::FitOnePage, pdfFit));
        QCOMPARE(countPdfPages(pdfFit), 1);

        const QString pdfMulti = dir.filePath(QStringLiteral("multi.pdf"));
        QVERIFY(exportDocumentToPdf(doc, PageFormat::A4, true, PdfExportMode::MultiPage, pdfMulti));
        QCOMPARE(countPdfPages(pdfMulti), dims.first * dims.second);
        QVERIFY(countPdfPages(pdfMulti) >= 4);
    }

    void testLearningEvaluationMatchesDesktop()
    {
        const auto exos = merise::learn::builtinExercises();
        QVERIFY(exos.size() >= 3);

        DocumentData simple;
        loadSimpleExample(simple);
        QCOMPARE(merise::learn::evaluateExercise(exos[0], computeModelStats(simple)).percent(), 100);

        DocumentData complete;
        loadCompleteExample(complete);
        QCOMPARE(merise::learn::evaluateExercise(exos[2], computeModelStats(complete)).percent(), 100);
    }

    void testQmlMainLoadsWithoutErrors()
    {
        QQuickStyle::setStyle(QStringLiteral("Material"));
        MobileController ctrl;
        QQmlApplicationEngine engine;
        QStringList warnings;
        QObject::connect(&engine, &QQmlApplicationEngine::warnings, &engine,
                         [&warnings](const QList<QQmlError>& errs) {
            for (const auto& e : errs) warnings << e.toString();
        });
        engine.rootContext()->setContextProperty(QStringLiteral("ctrl"), &ctrl);
        engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
        QCoreApplication::processEvents();
        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.join(QStringLiteral("\n"))));
        QVERIFY2(!engine.rootObjects().isEmpty(), "qrc:/qml/Main.qml failed to create root object");
    }
};

QTEST_MAIN(TestMobileCore)
#include "test_mobile_core.moc"
