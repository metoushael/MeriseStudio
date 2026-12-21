#pragma once
// Éditeur SQL intégré bidirectionnel (Schéma <-> SQL) avec :
//   - Coloration syntaxique adaptée au thème actif (clair, sombre, personnalisé)
//   - Aperçu temps réel Schéma -> SQL (PostgreSQL, MySQL, SQLite)
//   - Rétro-ingénierie SQL -> MPD (Tables) ou SQL -> MCD (Entités & Associations)
//   - Diagnostic instantané avec erreurs expliquées, numéro de ligne et saut au clic
//   - Copier / Ouvrir .sql / Enregistrer .sql

#include "../canvas/diagram.h"
#include "../core/merise.h"
#include "../core/settings.h"

#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QFont>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSplitter>
#include <QSyntaxHighlighter>
#include <QTableWidget>
#include <QTextBlock>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextStream>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

namespace merise {

// ---------------------------------------------------------------- SqlHighlighter
class SqlHighlighter : public QSyntaxHighlighter
{
    Q_OBJECT
public:
    explicit SqlHighlighter(QTextDocument* parent = nullptr)
        : QSyntaxHighlighter(parent)
    {
        rebuildFormats();
    }

    void rebuildFormats()
    {
        const ThemePalette pal = SettingsManager::instance().activePalette();
        const bool isDark = pal.windowBg.lightness() < 128;

        // Palette adaptative sans imposer le bleu
        const QColor kwColor   = pal.accent;
        const QColor typeColor = isDark ? QColor(QStringLiteral("#7ED6A7")) : QColor(QStringLiteral("#1F6F50"));
        const QColor strColor  = isDark ? QColor(QStringLiteral("#E5C07B")) : QColor(QStringLiteral("#9A5B13"));
        const QColor numColor  = isDark ? QColor(QStringLiteral("#D19A66")) : QColor(QStringLiteral("#A04020"));
        const QColor comColor  = isDark ? QColor(QStringLiteral("#8E96A4")) : QColor(QStringLiteral("#6E7781"));

        m_rules.clear();

        // Keywords
        QTextCharFormat kwFmt;
        kwFmt.setForeground(kwColor);
        kwFmt.setFontWeight(QFont::Bold);
        const QStringList kws = {
            QStringLiteral("CREATE"), QStringLiteral("TABLE"), QStringLiteral("ALTER"),
            QStringLiteral("DROP"), QStringLiteral("IF"), QStringLiteral("NOT"),
            QStringLiteral("EXISTS"), QStringLiteral("PRIMARY"), QStringLiteral("FOREIGN"),
            QStringLiteral("KEY"), QStringLiteral("REFERENCES"), QStringLiteral("CONSTRAINT"),
            QStringLiteral("ADD"), QStringLiteral("UNIQUE"), QStringLiteral("NULL"),
            QStringLiteral("DEFAULT"), QStringLiteral("CHECK"), QStringLiteral("AUTO_INCREMENT"),
            QStringLiteral("AUTOINCREMENT"), QStringLiteral("ON"), QStringLiteral("DELETE"),
            QStringLiteral("UPDATE"), QStringLiteral("CASCADE"), QStringLiteral("SET"),
            QStringLiteral("PRAGMA"), QStringLiteral("INDEX"), QStringLiteral("ENGINE"),
            QStringLiteral("INSERT"), QStringLiteral("INTO"), QStringLiteral("VALUES"),
            QStringLiteral("SELECT"), QStringLiteral("FROM"), QStringLiteral("WHERE")
        };
        for (const QString& k : kws) {
            m_rules.append({QRegularExpression(QStringLiteral("\\b") + k + QStringLiteral("\\b"),
                                               QRegularExpression::CaseInsensitiveOption), kwFmt});
        }

        // Types
        QTextCharFormat typeFmt;
        typeFmt.setForeground(typeColor);
        const QStringList types = {
            QStringLiteral("INT"), QStringLiteral("INTEGER"), QStringLiteral("BIGINT"),
            QStringLiteral("SMALLINT"), QStringLiteral("SERIAL"), QStringLiteral("BIGSERIAL"),
            QStringLiteral("VARCHAR"), QStringLiteral("CHAR"), QStringLiteral("TEXT"),
            QStringLiteral("DECIMAL"), QStringLiteral("NUMERIC"), QStringLiteral("FLOAT"),
            QStringLiteral("DOUBLE"), QStringLiteral("REAL"), QStringLiteral("DATE"),
            QStringLiteral("TIME"), QStringLiteral("DATETIME"), QStringLiteral("TIMESTAMP"),
            QStringLiteral("BOOL"), QStringLiteral("BOOLEAN"), QStringLiteral("BLOB"),
            QStringLiteral("JSON"), QStringLiteral("UUID")
        };
        for (const QString& t : types) {
            m_rules.append({QRegularExpression(QStringLiteral("\\b") + t + QStringLiteral("\\b"),
                                               QRegularExpression::CaseInsensitiveOption), typeFmt});
        }

        // Numbers
        QTextCharFormat numFmt;
        numFmt.setForeground(numColor);
        m_rules.append({QRegularExpression(QStringLiteral("\\b[0-9]+(\\.[0-9]+)?\\b")), numFmt});

        // Strings '...'
        QTextCharFormat strFmt;
        strFmt.setForeground(strColor);
        m_rules.append({QRegularExpression(QStringLiteral("'([^']|'')*'")), strFmt});

        // Line comments -- ...
        m_commentFmt.setForeground(comColor);
        m_commentFmt.setFontItalic(true);
        m_rules.append({QRegularExpression(QStringLiteral("--[^\\n]*")), m_commentFmt});

        rehighlight();
    }

protected:
    void highlightBlock(const QString& text) override
    {
        for (const Rule& r : m_rules) {
            auto it = r.pattern.globalMatch(text);
            while (it.hasNext()) {
                const auto m = it.next();
                setFormat(m.capturedStart(), m.capturedLength(), r.format);
            }
        }
        // Multi-line /* ... */ comments
        setCurrentBlockState(0);
        int start = (previousBlockState() == 1) ? 0 : text.indexOf(QStringLiteral("/*"));
        while (start >= 0) {
            const int end = text.indexOf(QStringLiteral("*/"), start + 2);
            int len = 0;
            if (end < 0) {
                setCurrentBlockState(1);
                len = text.length() - start;
            } else {
                len = end - start + 2;
            }
            setFormat(start, len, m_commentFmt);
            start = text.indexOf(QStringLiteral("/*"), start + len);
        }
    }

private:
    struct Rule {
        QRegularExpression pattern;
        QTextCharFormat format;
    };
    QList<Rule> m_rules;
    QTextCharFormat m_commentFmt;
};

// ---------------------------------------------------------------- SqlStudioWidget
class SqlStudioWidget : public QWidget
{
    Q_OBJECT
public:
    explicit SqlStudioWidget(bool compactDock = false, QWidget* parent = nullptr)
        : QWidget(parent), m_compact(compactDock)
    {
        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(4, 4, 4, 4);
        root->setSpacing(4);

        // Top toolbar row
        auto* bar = new QHBoxLayout;
        bar->setSpacing(4);

        m_dialect = new QComboBox;
        m_dialect->addItem(QStringLiteral("PostgreSQL"), int(SqlDialect::PostgreSQL));
        m_dialect->addItem(QStringLiteral("MySQL"), int(SqlDialect::MySQL));
        m_dialect->addItem(QStringLiteral("SQLite"), int(SqlDialect::SQLite));
        bar->addWidget(m_dialect);

        m_livePreview = new QCheckBox(tr("Aperçu direct"));
        m_livePreview->setChecked(compactDock);
        m_livePreview->setToolTip(tr("Régénère automatiquement le SQL dès que le schéma change."));
        bar->addWidget(m_livePreview);

        auto* btnFromSchema = new QPushButton(compactDock ? tr("Maj SQL") : tr("Schéma → SQL"));
        btnFromSchema->setToolTip(tr("Générer le script SQL depuis le schéma actif."));
        bar->addWidget(btnFromSchema);

        auto* btnAnalyze = new QPushButton(tr("Analyser"));
        btnAnalyze->setToolTip(tr("Vérifier la syntaxe SQL et lister les erreurs expliquées."));
        bar->addWidget(btnAnalyze);

        bar->addStretch();

        if (!compactDock) {
            auto* btnToMpd = new QPushButton(tr("SQL → MPD (Tables)"));
            btnToMpd->setToolTip(tr("Importer ce script SQL sous forme de tables et clés étrangères."));
            bar->addWidget(btnToMpd);
            connect(btnToMpd, &QPushButton::clicked, this, [this] { importSql(false); });

            auto* btnToMcd = new QPushButton(tr("SQL → MCD"));
            btnToMcd->setToolTip(tr("Rétro-ingénierie pédagogique : détecte les tables associatives et génère un MCD."));
            bar->addWidget(btnToMcd);
            connect(btnToMcd, &QPushButton::clicked, this, [this] { importSql(true); });

            auto* btnOpen = new QPushButton(tr("Ouvrir…"));
            bar->addWidget(btnOpen);
            connect(btnOpen, &QPushButton::clicked, this, &SqlStudioWidget::openSqlFile);

            auto* btnSave = new QPushButton(tr("Enregistrer…"));
            bar->addWidget(btnSave);
            connect(btnSave, &QPushButton::clicked, this, &SqlStudioWidget::saveSqlFile);
        }

        auto* btnCopy = new QPushButton(tr("Copier"));
        bar->addWidget(btnCopy);
        root->addLayout(bar);

        // Secondary import buttons in compact dock mode
        if (compactDock) {
            auto* row2 = new QHBoxLayout;
            row2->setSpacing(4);
            auto* btnToMpd = new QPushButton(tr("SQL → MPD"));
            auto* btnToMcd = new QPushButton(tr("SQL → MCD"));
            row2->addWidget(btnToMpd);
            row2->addWidget(btnToMcd);
            root->addLayout(row2);
            connect(btnToMpd, &QPushButton::clicked, this, [this] { importSql(false); });
            connect(btnToMcd, &QPushButton::clicked, this, [this] { importSql(true); });
        }

        // Splitter: SQL editor + diagnostics table
        auto* split = new QSplitter(Qt::Vertical);
        m_editor = new QPlainTextEdit;
        m_editor->setLineWrapMode(QPlainTextEdit::NoWrap);
        m_editor->setPlaceholderText(tr("-- Saisissez votre script SQL (CREATE TABLE / ALTER TABLE)...\n"
                                        "-- Ou cliquez sur « Schéma → SQL » pour générer depuis le diagramme."));
        QFont mono(QStringLiteral("Consolas"));
        mono.setStyleHint(QFont::Monospace);
        mono.setPixelSize(SettingsManager::instance().settings().fontPixelSize);
        m_editor->setFont(mono);
        m_highlighter = new SqlHighlighter(m_editor->document());
        split->addWidget(m_editor);

        auto* diagWrap = new QWidget;
        auto* diagLay = new QVBoxLayout(diagWrap);
        diagLay->setContentsMargins(0, 2, 0, 0);
        diagLay->setSpacing(2);
        m_statusLabel = new QLabel(tr("Prêt."));
        diagLay->addWidget(m_statusLabel);

        m_diagTable = new QTableWidget(0, 4);
        m_diagTable->setHorizontalHeaderLabels({tr("Niveau"), tr("Ligne"), tr("Diagnostic"), tr("Suggestion")});
        m_diagTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        m_diagTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        m_diagTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
        m_diagTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
        m_diagTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_diagTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_diagTable->verticalHeader()->setVisible(false);
        m_diagTable->setMinimumHeight(compactDock ? 80 : 120);
        diagLay->addWidget(m_diagTable, 1);

        split->addWidget(diagWrap);
        split->setStretchFactor(0, 3);
        split->setStretchFactor(1, 1);
        root->addWidget(split, 1);

        // Debounced live SQL check while typing
        m_parseTimer = new QTimer(this);
        m_parseTimer->setSingleShot(true);
        m_parseTimer->setInterval(350);
        connect(m_parseTimer, &QTimer::timeout, this, &SqlStudioWidget::analyzeSql);

        connect(m_editor, &QPlainTextEdit::textChanged, this, [this] {
            if (!m_updatingFromSchema) m_parseTimer->start();
        });
        connect(btnFromSchema, &QPushButton::clicked, this, &SqlStudioWidget::refreshFromSchema);
        connect(btnAnalyze, &QPushButton::clicked, this, &SqlStudioWidget::analyzeSql);
        connect(btnCopy, &QPushButton::clicked, this, [this] {
            if (auto* cb = QGuiApplication::clipboard()) cb->setText(m_editor->toPlainText());
            m_statusLabel->setText(tr("SQL copié dans le presse-papiers."));
        });
        connect(m_dialect, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
            if (m_livePreview->isChecked()) refreshFromSchema();
        });
        connect(m_livePreview, &QCheckBox::toggled, this, [this](bool on) {
            if (on) refreshFromSchema();
        });
        connect(m_diagTable, &QTableWidget::cellClicked, this, [this](int row, int) {
            auto* it = m_diagTable->item(row, 1);
            if (!it) return;
            const int lineNo = it->text().toInt();
            if (lineNo <= 0) return;
            QTextBlock block = m_editor->document()->findBlockByLineNumber(lineNo - 1);
            if (block.isValid()) {
                QTextCursor c(block);
                m_editor->setTextCursor(c);
                m_editor->centerCursor();
                m_editor->setFocus();
            }
        });
        connect(&SettingsManager::instance(), &SettingsManager::settingsChanged, this, [this] {
            if (m_highlighter) m_highlighter->rebuildFormats();
        });
    }

    void setScene(DiagramScene* scene)
    {
        if (m_scene == scene) return;
        if (m_scene) disconnect(m_scene, nullptr, this, nullptr);
        m_scene = scene;
        if (m_scene) {
            connect(m_scene, &DiagramScene::modelChanged, this, [this] {
                if (m_livePreview->isChecked()) refreshFromSchema();
            });
        }
        if (m_livePreview->isChecked() && m_scene) refreshFromSchema();
    }

    void setSqlText(const QString& sql)
    {
        m_updatingFromSchema = true;
        m_editor->setPlainText(sql);
        m_updatingFromSchema = false;
        analyzeSql();
    }

    QString sqlText() const { return m_editor->toPlainText(); }

public slots:
    void refreshFromSchema()
    {
        if (!m_scene) {
            m_statusLabel->setText(tr("Aucun document actif."));
            return;
        }
        const auto d = SqlDialect(m_dialect->currentData().toInt());
        const Result res = convert(m_scene, d);
        m_updatingFromSchema = true;
        m_editor->setPlainText(res.sql);
        m_updatingFromSchema = false;
        analyzeSql();
    }

    void analyzeSql()
    {
        const sqlp::ParseResult parsed = sqlp::parseSqlDdl(m_editor->toPlainText().toStdString());
        m_diagTable->setRowCount(int(parsed.diagnostics.size()));
        int nErr = 0, nWarn = 0;
        for (int i = 0; i < int(parsed.diagnostics.size()); ++i) {
            const auto& d = parsed.diagnostics[size_t(i)];
            QString lvl;
            if (d.severity == sqlp::DiagSeverity::Error) { lvl = tr("Erreur"); ++nErr; }
            else if (d.severity == sqlp::DiagSeverity::Warning) { lvl = tr("Conseil"); ++nWarn; }
            else lvl = tr("Info");
            m_diagTable->setItem(i, 0, new QTableWidgetItem(lvl));
            m_diagTable->setItem(i, 1, new QTableWidgetItem(QString::number(d.line)));
            m_diagTable->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(d.message)));
            m_diagTable->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(d.suggestion)));
        }
        m_diagTable->resizeRowsToContents();
        m_statusLabel->setText(
            tr("%1 table(s) détectée(s) · %2 erreur(s) · %3 avertissement(s)")
                .arg(int(parsed.tables.size())).arg(nErr).arg(nWarn));
    }

    void importSql(bool asMcd)
    {
        if (!m_scene) return;
        const QString text = m_editor->toPlainText();
        const sqlp::ParseResult parsed = sqlp::parseSqlDdl(text.toStdString());
        if (parsed.hasErrors()) {
            analyzeSql();
            QMessageBox::warning(this, tr("Import SQL impossible"),
                tr("Corrigez les erreurs signalées dans le tableau de diagnostic avant d'importer."));
            return;
        }
        if (parsed.tables.empty()) {
            QMessageBox::information(this, tr("Import SQL"),
                tr("Aucune instruction CREATE TABLE n'a été détectée."));
            return;
        }
        importSqlToScene(m_scene, text, asMcd);
        emit imported();
        m_statusLabel->setText(asMcd
            ? tr("Import MCD réussi (%1 tables converties).").arg(int(parsed.tables.size()))
            : tr("Import MPD réussi (%1 tables).").arg(int(parsed.tables.size())));
    }

    void openSqlFile()
    {
        const QString p = QFileDialog::getOpenFileName(this, tr("Ouvrir un script SQL"), QString(), tr("SQL (*.sql *.ddl);;Tous (*)"));
        if (p.isEmpty()) return;
        QFile f(p);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QMessageBox::warning(this, tr("Erreur"), tr("Impossible d'ouvrir le fichier."));
            return;
        }
        m_livePreview->setChecked(false);
        setSqlText(QString::fromUtf8(f.readAll()));
    }

    void saveSqlFile()
    {
        QString p = QFileDialog::getSaveFileName(this, tr("Enregistrer le script SQL"), QString(), tr("Script SQL (*.sql)"));
        if (p.isEmpty()) return;
        if (!p.endsWith(QStringLiteral(".sql"), Qt::CaseInsensitive)) p += QStringLiteral(".sql");
        QSaveFile f(p);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return;
        QTextStream ts(&f);
        ts << m_editor->toPlainText();
        f.commit();
        m_statusLabel->setText(tr("Script enregistré : %1").arg(p));
    }

signals:
    void imported();

private:
    bool m_compact = false;
    bool m_updatingFromSchema = false;
    QPointer<DiagramScene> m_scene;
    QComboBox* m_dialect = nullptr;
    QCheckBox* m_livePreview = nullptr;
    QPlainTextEdit* m_editor = nullptr;
    SqlHighlighter* m_highlighter = nullptr;
    QLabel* m_statusLabel = nullptr;
    QTableWidget* m_diagTable = nullptr;
    QTimer* m_parseTimer = nullptr;
};

} // namespace merise
