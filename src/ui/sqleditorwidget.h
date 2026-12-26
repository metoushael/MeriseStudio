#pragma once
// Éditeur SQL intégré bidirectionnel (Schéma <-> SQL) avec :
//   - Auto-complétion façon VS Code (mots-clés, types, fonctions, tables/entités/colonnes du schéma actif)
//   - Auto-formatage SQL (Ctrl+Maj+F)
//   - Thèmes d'éditeur personnalisables (Auto, Clair, VS Code Dark, Monokai, Dracula, Solarized Light)
//   - Persistance fiable : le SQL saisi ne disparaît JAMAIS lors de SQL -> MCD / SQL -> MPD ni entre onglets
//   - Synchronisation bidirectionnelle SQL <-> MCD/MPD
//   - Diagnostic instantané avec erreurs expliquées, numéro de ligne et saut au clic
//   - Copier / Ouvrir .sql / Enregistrer .sql

#include "../canvas/diagram.h"
#include "../core/merise.h"
#include "../core/settings.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QCompleter>
#include <QFile>
#include <QFileDialog>
#include <QFont>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QScrollBar>
#include <QSet>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStringListModel>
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

// ---------------------------------------------------------------- SQL Editor Theme Palette
struct SqlThemeColors {
    QString id;
    QString label;
    QColor background;
    QColor foreground;
    QColor keyword;
    QColor type;
    QColor function;
    QColor stringLit;
    QColor number;
    QColor comment;
    QColor lineHighlight;
    QColor border;
};

inline QList<SqlThemeColors> sqlEditorThemes()
{
    const ThemePalette pal = SettingsManager::instance().activePalette();
    const bool d = pal.isDark;
    return {
        {QStringLiteral("auto"), QStringLiteral("Auto (thème actif)"),
         pal.uiPanelBg, pal.textPrimary,
         d ? QColor(QStringLiteral("#569CD6")) : QColor(QStringLiteral("#0B57A4")),
         d ? QColor(QStringLiteral("#4EC9B0")) : QColor(QStringLiteral("#1F6F50")),
         d ? QColor(QStringLiteral("#DCDCAA")) : QColor(QStringLiteral("#795E26")),
         d ? QColor(QStringLiteral("#CE9178")) : QColor(QStringLiteral("#9A5B13")),
         d ? QColor(QStringLiteral("#B5CEA8")) : QColor(QStringLiteral("#098658")),
         d ? QColor(QStringLiteral("#7C8492")) : QColor(QStringLiteral("#6E7781")),
         d ? QColor(QStringLiteral("#2A2D2E")) : QColor(QStringLiteral("#F3F2EE")),
         pal.uiBorder},
        {QStringLiteral("light"), QStringLiteral("Clair classique"),
         QColor(QStringLiteral("#FFFFFF")), QColor(QStringLiteral("#1F2328")),
         QColor(QStringLiteral("#0550AE")), QColor(QStringLiteral("#116329")),
         QColor(QStringLiteral("#6639BA")), QColor(QStringLiteral("#9A6700")),
         QColor(QStringLiteral("#0A3069")), QColor(QStringLiteral("#6E7781")),
         QColor(QStringLiteral("#F6F8FA")), QColor(QStringLiteral("#D0D7DE"))},
        {QStringLiteral("vscode_dark"), QStringLiteral("VS Code Dark"),
         QColor(QStringLiteral("#1E1E1E")), QColor(QStringLiteral("#D4D4D4")),
         QColor(QStringLiteral("#569CD6")), QColor(QStringLiteral("#4EC9B0")),
         QColor(QStringLiteral("#DCDCAA")), QColor(QStringLiteral("#CE9178")),
         QColor(QStringLiteral("#B5CEA8")), QColor(QStringLiteral("#6A9955")),
         QColor(QStringLiteral("#2A2D2E")), QColor(QStringLiteral("#3C3C3C"))},
        {QStringLiteral("monokai"), QStringLiteral("Monokai"),
         QColor(QStringLiteral("#272822")), QColor(QStringLiteral("#F8F8F2")),
         QColor(QStringLiteral("#F92672")), QColor(QStringLiteral("#66D9EF")),
         QColor(QStringLiteral("#A6E22E")), QColor(QStringLiteral("#E6DB74")),
         QColor(QStringLiteral("#AE81FF")), QColor(QStringLiteral("#75715E")),
         QColor(QStringLiteral("#3E3D32")), QColor(QStringLiteral("#49483E"))},
        {QStringLiteral("dracula"), QStringLiteral("Dracula"),
         QColor(QStringLiteral("#282A36")), QColor(QStringLiteral("#F8F8F2")),
         QColor(QStringLiteral("#FF79C6")), QColor(QStringLiteral("#8BE9FD")),
         QColor(QStringLiteral("#50FA7B")), QColor(QStringLiteral("#F1FA8C")),
         QColor(QStringLiteral("#BD93F9")), QColor(QStringLiteral("#6272A4")),
         QColor(QStringLiteral("#44475A")), QColor(QStringLiteral("#44475A"))},
        {QStringLiteral("solarized_light"), QStringLiteral("Solarized Light"),
         QColor(QStringLiteral("#FDF6E3")), QColor(QStringLiteral("#586E75")),
         QColor(QStringLiteral("#268BD2")), QColor(QStringLiteral("#2AA198")),
         QColor(QStringLiteral("#B58900")), QColor(QStringLiteral("#CB4B16")),
         QColor(QStringLiteral("#D33682")), QColor(QStringLiteral("#93A1A1")),
         QColor(QStringLiteral("#EEE8D5")), QColor(QStringLiteral("#DDD6C1"))}
    };
}

inline SqlThemeColors resolveSqlTheme(const QString& themeId)
{
    const auto all = sqlEditorThemes();
    for (const auto& t : all) if (t.id == themeId) return t;
    return all.first();
}

// ---------------------------------------------------------------- SQL Keyword / Type / Function lists
inline QStringList sqlKeywords()
{
    return {
        QStringLiteral("CREATE"), QStringLiteral("TABLE"), QStringLiteral("ALTER"),
        QStringLiteral("DROP"), QStringLiteral("IF"), QStringLiteral("NOT"),
        QStringLiteral("EXISTS"), QStringLiteral("PRIMARY"), QStringLiteral("FOREIGN"),
        QStringLiteral("KEY"), QStringLiteral("REFERENCES"), QStringLiteral("CONSTRAINT"),
        QStringLiteral("ADD"), QStringLiteral("UNIQUE"), QStringLiteral("NULL"),
        QStringLiteral("DEFAULT"), QStringLiteral("CHECK"), QStringLiteral("AUTO_INCREMENT"),
        QStringLiteral("AUTOINCREMENT"), QStringLiteral("ON"), QStringLiteral("DELETE"),
        QStringLiteral("UPDATE"), QStringLiteral("CASCADE"), QStringLiteral("RESTRICT"),
        QStringLiteral("SET"), QStringLiteral("PRAGMA"), QStringLiteral("INDEX"),
        QStringLiteral("VIEW"), QStringLiteral("ENGINE"), QStringLiteral("INSERT"),
        QStringLiteral("INTO"), QStringLiteral("VALUES"), QStringLiteral("SELECT"),
        QStringLiteral("FROM"), QStringLiteral("WHERE"), QStringLiteral("JOIN"),
        QStringLiteral("INNER"), QStringLiteral("LEFT"), QStringLiteral("RIGHT"),
        QStringLiteral("GROUP"), QStringLiteral("ORDER"), QStringLiteral("BY"),
        QStringLiteral("HAVING"), QStringLiteral("LIMIT"), QStringLiteral("OFFSET"),
        QStringLiteral("AND"), QStringLiteral("OR"), QStringLiteral("IN"),
        QStringLiteral("BETWEEN"), QStringLiteral("LIKE"), QStringLiteral("AS"),
        QStringLiteral("DISTINCT"), QStringLiteral("ASC"), QStringLiteral("DESC"),
        QStringLiteral("BEGIN"), QStringLiteral("COMMIT"), QStringLiteral("ROLLBACK")
    };
}

inline QStringList sqlTypes()
{
    return {
        QStringLiteral("INT"), QStringLiteral("INTEGER"), QStringLiteral("BIGINT"),
        QStringLiteral("SMALLINT"), QStringLiteral("TINYINT"), QStringLiteral("SERIAL"),
        QStringLiteral("BIGSERIAL"), QStringLiteral("VARCHAR"), QStringLiteral("CHAR"),
        QStringLiteral("TEXT"), QStringLiteral("DECIMAL"), QStringLiteral("NUMERIC"),
        QStringLiteral("FLOAT"), QStringLiteral("DOUBLE"), QStringLiteral("REAL"),
        QStringLiteral("DATE"), QStringLiteral("TIME"), QStringLiteral("DATETIME"),
        QStringLiteral("TIMESTAMP"), QStringLiteral("BOOL"), QStringLiteral("BOOLEAN"),
        QStringLiteral("BLOB"), QStringLiteral("JSON"), QStringLiteral("JSONB"),
        QStringLiteral("UUID"), QStringLiteral("MONEY"), QStringLiteral("NVARCHAR")
    };
}

inline QStringList sqlFunctions()
{
    return {
        QStringLiteral("COUNT"), QStringLiteral("SUM"), QStringLiteral("AVG"),
        QStringLiteral("MIN"), QStringLiteral("MAX"), QStringLiteral("COALESCE"),
        QStringLiteral("NOW"), QStringLiteral("CURRENT_TIMESTAMP"),
        QStringLiteral("CURRENT_DATE"), QStringLiteral("UPPER"), QStringLiteral("LOWER"),
        QStringLiteral("LENGTH"), QStringLiteral("SUBSTRING"), QStringLiteral("CONCAT"),
        QStringLiteral("TRIM"), QStringLiteral("ROUND"), QStringLiteral("CAST")
    };
}

// ---------------------------------------------------------------- Pure SQL Formatter
inline QString formatSqlText(const QString& input)
{
    QString out;
    out.reserve(input.size() + 128);

    // Split into statements while preserving string literals and comments
    QString normalized = input;
    normalized.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));

    // Uppercase known keywords/types outside quotes/comments
    QSet<QString> upperSet;
    for (const QString& w : sqlKeywords()) upperSet.insert(w);
    for (const QString& w : sqlTypes()) upperSet.insert(w);

    auto upperKeywords = [&](const QString& seg) -> QString {
        QString res;
        res.reserve(seg.size());
        int i = 0;
        const int n = seg.size();
        while (i < n) {
            const QChar c = seg[i];
            if (c == QLatin1Char('\'') || c == QLatin1Char('"') || c == QLatin1Char('`')) {
                const QChar q = c;
                res += seg[i++];
                while (i < n) {
                    res += seg[i];
                    if (seg[i] == q) {
                        ++i;
                        if (q == QLatin1Char('\'') && i < n && seg[i] == q) { res += seg[i++]; continue; }
                        break;
                    }
                    ++i;
                }
            } else if (c == QLatin1Char('-') && i + 1 < n && seg[i + 1] == QLatin1Char('-')) {
                while (i < n && seg[i] != QLatin1Char('\n')) res += seg[i++];
            } else if (c == QLatin1Char('/') && i + 1 < n && seg[i + 1] == QLatin1Char('*')) {
                res += seg[i++];
                res += seg[i++];
                while (i < n && !(seg[i] == QLatin1Char('*') && i + 1 < n && seg[i + 1] == QLatin1Char('/')))
                    res += seg[i++];
                if (i + 1 < n) { res += seg[i++]; res += seg[i++]; }
            } else if (c.isLetter() || c == QLatin1Char('_')) {
                const int start = i;
                while (i < n && (seg[i].isLetterOrNumber() || seg[i] == QLatin1Char('_'))) ++i;
                const QString word = seg.mid(start, i - start);
                const QString up = word.toUpper();
                res += upperSet.contains(up) ? up : word;
            } else {
                res += seg[i++];
            }
        }
        return res;
    };

    const QString upped = upperKeywords(normalized);

    // Pretty-print indentation based on parenthesis depth and commas inside CREATE TABLE (...)
    int i = 0;
    const int n = upped.size();
    bool inStr = false;
    QChar quote;
    int depth = 0;
    bool atLineStart = true;

    auto emitNewline = [&]() {
        while (out.endsWith(QLatin1Char(' ')) || out.endsWith(QLatin1Char('\t'))) out.chop(1);
        if (!out.endsWith(QLatin1Char('\n'))) out += QLatin1Char('\n');
        atLineStart = true;
    };

    auto emitIndent = [&](int d) {
        for (int k = 0; k < d; ++k) out += QStringLiteral("    ");
        atLineStart = false;
    };

    while (i < n) {
        const QChar c = upped[i];

        if (inStr) {
            out += c;
            if (c == quote) {
                if (quote == QLatin1Char('\'') && i + 1 < n && upped[i + 1] == quote) {
                    out += upped[++i];
                } else {
                    inStr = false;
                }
            }
            ++i;
            continue;
        }

        // Preserve line comments on their own line
        if (c == QLatin1Char('-') && i + 1 < n && upped[i + 1] == QLatin1Char('-')) {
            if (atLineStart && depth > 0) emitIndent(depth);
            while (i < n && upped[i] != QLatin1Char('\n')) out += upped[i++];
            emitNewline();
            if (i < n && upped[i] == QLatin1Char('\n')) ++i;
            continue;
        }

        // Preserve block comments
        if (c == QLatin1Char('/') && i + 1 < n && upped[i + 1] == QLatin1Char('*')) {
            if (atLineStart && depth > 0) emitIndent(depth);
            while (i < n && !(upped[i] == QLatin1Char('*') && i + 1 < n && upped[i + 1] == QLatin1Char('/')))
                out += upped[i++];
            if (i + 1 < n) { out += upped[i++]; out += upped[i++]; }
            emitNewline();
            continue;
        }

        if (c == QLatin1Char('\'') || c == QLatin1Char('"') || c == QLatin1Char('`')) {
            if (atLineStart) emitIndent(depth);
            inStr = true;
            quote = c;
            out += c;
            ++i;
            continue;
        }

        if (c == QLatin1Char('(')) {
            if (atLineStart) emitIndent(depth);
            // Keep short type args like VARCHAR(120) or DECIMAL(10, 2) inline!
            int look = i + 1;
            int innerDepth = 1;
            bool hasCommaKeyword = false;
            while (look < n && innerDepth > 0 && look - i < 80) {
                const QChar lc = upped[look];
                if (lc == QLatin1Char('(')) ++innerDepth;
                else if (lc == QLatin1Char(')')) --innerDepth;
                else if (lc == QLatin1Char('\n') || lc == QLatin1Char(';') || (look - i > 20 && lc == QLatin1Char(',')))
                    hasCommaKeyword = true;
                ++look;
            }
            const bool inlineParen = (innerDepth == 0 && !hasCommaKeyword && (look - i <= 28));
            if (inlineParen) {
                out += upped.mid(i, look - i);
                i = look;
                continue;
            }
            out += QLatin1Char('(');
            ++depth;
            emitNewline();
            ++i;
            continue;
        }

        if (c == QLatin1Char(')')) {
            if (depth > 0) {
                --depth;
                emitNewline();
                emitIndent(depth);
            }
            out += QLatin1Char(')');
            ++i;
            continue;
        }

        if (c == QLatin1Char(',')) {
            out += QLatin1Char(',');
            if (depth == 1) {
                emitNewline();
            } else {
                out += QLatin1Char(' ');
            }
            ++i;
            continue;
        }

        if (c == QLatin1Char(';')) {
            while (out.endsWith(QLatin1Char(' '))) out.chop(1);
            out += QLatin1Char(';');
            emitNewline();
            out += QLatin1Char('\n');
            ++i;
            continue;
        }

        if (c == QLatin1Char('\n')) {
            if (!atLineStart) emitNewline();
            ++i;
            continue;
        }

        if (c == QLatin1Char(' ') || c == QLatin1Char('\t')) {
            if (!atLineStart && !out.endsWith(QLatin1Char(' '))) out += QLatin1Char(' ');
            ++i;
            continue;
        }

        if (atLineStart) emitIndent(depth);
        out += c;
        ++i;
    }

    // Collapse 3+ consecutive newlines down to 2
    while (out.contains(QStringLiteral("\n\n\n")))
        out.replace(QStringLiteral("\n\n\n"), QStringLiteral("\n\n"));

    return out.trimmed() + QLatin1Char('\n');
}

// ---------------------------------------------------------------- SqlHighlighter
class SqlHighlighter : public QSyntaxHighlighter
{
    Q_OBJECT
public:
    explicit SqlHighlighter(QTextDocument* parent = nullptr)
        : QSyntaxHighlighter(parent)
    {
        rebuildFormats(SettingsManager::instance().settings().sqlEditorTheme);
    }

    void rebuildFormats(const QString& themeId = QString())
    {
        const QString id = themeId.isEmpty()
            ? SettingsManager::instance().settings().sqlEditorTheme
            : themeId;
        const SqlThemeColors th = resolveSqlTheme(id);
        m_rules.clear();

        QTextCharFormat kwFmt;
        kwFmt.setForeground(th.keyword);
        kwFmt.setFontWeight(QFont::Bold);
        for (const QString& k : sqlKeywords()) {
            m_rules.append({QRegularExpression(QStringLiteral("\\b") + k + QStringLiteral("\\b"),
                                               QRegularExpression::CaseInsensitiveOption), kwFmt});
        }

        QTextCharFormat typeFmt;
        typeFmt.setForeground(th.type);
        for (const QString& t : sqlTypes()) {
            m_rules.append({QRegularExpression(QStringLiteral("\\b") + t + QStringLiteral("\\b"),
                                               QRegularExpression::CaseInsensitiveOption), typeFmt});
        }

        QTextCharFormat fnFmt;
        fnFmt.setForeground(th.function);
        for (const QString& fn : sqlFunctions()) {
            m_rules.append({QRegularExpression(QStringLiteral("\\b") + fn + QStringLiteral("\\s*(?=\\()"),
                                               QRegularExpression::CaseInsensitiveOption), fnFmt});
        }

        QTextCharFormat numFmt;
        numFmt.setForeground(th.number);
        m_rules.append({QRegularExpression(QStringLiteral("\\b[0-9]+(\\.[0-9]+)?\\b")), numFmt});

        QTextCharFormat strFmt;
        strFmt.setForeground(th.stringLit);
        m_rules.append({QRegularExpression(QStringLiteral("'([^']|'')*'")), strFmt});

        m_commentFmt.setForeground(th.comment);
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

// ---------------------------------------------------------------- SqlCodeEdit (with VS Code-style QCompleter)
class SqlCodeEdit : public QPlainTextEdit
{
    Q_OBJECT
public:
    explicit SqlCodeEdit(QWidget* parent = nullptr)
        : QPlainTextEdit(parent)
    {
        m_model = new QStringListModel(this);
        m_completer = new QCompleter(m_model, this);
        m_completer->setWidget(this);
        m_completer->setCompletionMode(QCompleter::PopupCompletion);
        m_completer->setCaseSensitivity(Qt::CaseInsensitive);
        m_completer->setWrapAround(false);
        connect(m_completer, QOverload<const QString&>::of(&QCompleter::activated),
                this, &SqlCodeEdit::insertCompletion);
        connect(this, &QPlainTextEdit::cursorPositionChanged,
                this, &SqlCodeEdit::highlightCurrentLine);
    }

    void setCompletionWords(const QStringList& words)
    {
        m_model->setStringList(words);
    }

    void setTheme(const SqlThemeColors& th)
    {
        m_currentLineBg = th.lineHighlight;
        setStyleSheet(QStringLiteral(
            "QPlainTextEdit { background:%1; color:%2; border:1px solid %3; "
            "border-radius:4px; selection-background-color:%4; padding:4px; }")
            .arg(th.background.name(), th.foreground.name(), th.border.name(),
                 th.keyword.name()));
        highlightCurrentLine();
    }

protected:
    void keyPressEvent(QKeyEvent* e) override
    {
        if (m_completer && m_completer->popup()->isVisible()) {
            switch (e->key()) {
            case Qt::Key_Enter:
            case Qt::Key_Return:
            case Qt::Key_Escape:
            case Qt::Key_Tab:
            case Qt::Key_Backtab:
                e->ignore();
                return;
            default:
                break;
            }
        }

        // Ctrl+Space opens completion immediately
        const bool isCtrlSpace = (e->modifiers() & Qt::ControlModifier) && e->key() == Qt::Key_Space;
        // Tab inserts 4 spaces
        if (e->key() == Qt::Key_Tab && !(e->modifiers() & (Qt::ControlModifier | Qt::AltModifier))) {
            insertPlainText(QStringLiteral("    "));
            return;
        }
        // Smart Enter keeps previous line indentation
        if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) {
            const QString line = textCursor().block().text();
            QString indent;
            for (QChar ch : line) {
                if (ch == QLatin1Char(' ') || ch == QLatin1Char('\t')) indent += ch;
                else break;
            }
            if (line.trimmed().endsWith(QLatin1Char('('))) indent += QStringLiteral("    ");
            QPlainTextEdit::keyPressEvent(e);
            insertPlainText(indent);
            return;
        }

        if (!isCtrlSpace) QPlainTextEdit::keyPressEvent(e);

        if (!m_completer) return;
        const bool ctrlOrShift = e->modifiers() & (Qt::ControlModifier | Qt::ShiftModifier);
        if (!isCtrlSpace && (ctrlOrShift && e->text().isEmpty())) return;

        const QString prefix = wordUnderCursor();
        if (!isCtrlSpace && prefix.length() < 2) {
            m_completer->popup()->hide();
            return;
        }

        if (prefix != m_completer->completionPrefix()) {
            m_completer->setCompletionPrefix(prefix);
            m_completer->popup()->setCurrentIndex(m_completer->completionModel()->index(0, 0));
        }

        QRect cr = cursorRect();
        cr.setWidth(m_completer->popup()->sizeHintForColumn(0)
                    + m_completer->popup()->verticalScrollBar()->sizeHint().width() + 24);
        m_completer->complete(cr);
    }

private slots:
    void insertCompletion(const QString& completion)
    {
        QTextCursor tc = textCursor();
        const int extra = completion.length() - m_completer->completionPrefix().length();
        tc.movePosition(QTextCursor::Left);
        tc.movePosition(QTextCursor::EndOfWord);
        if (extra > 0) tc.insertText(completion.right(extra));
        else {
            tc.select(QTextCursor::WordUnderCursor);
            tc.insertText(completion);
        }
        setTextCursor(tc);
    }

    void highlightCurrentLine()
    {
        QList<QTextEdit::ExtraSelection> extra;
        if (!isReadOnly()) {
            QTextEdit::ExtraSelection sel;
            sel.format.setBackground(m_currentLineBg);
            sel.format.setProperty(QTextFormat::FullWidthSelection, true);
            sel.cursor = textCursor();
            sel.cursor.clearSelection();
            extra.append(sel);
        }
        setExtraSelections(extra);
    }

private:
    QString wordUnderCursor() const
    {
        QTextCursor tc = textCursor();
        const QString block = tc.block().text();
        int pos = tc.positionInBlock();
        int start = pos;
        while (start > 0 && (block[start - 1].isLetterOrNumber() || block[start - 1] == QLatin1Char('_')))
            --start;
        return block.mid(start, pos - start);
    }

    QCompleter* m_completer = nullptr;
    QStringListModel* m_model = nullptr;
    QColor m_currentLineBg = QColor(QStringLiteral("#F3F2EE"));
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
        m_dialect->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        m_dialect->setMinimumContentsLength(10);
        m_dialect->addItem(QStringLiteral("PostgreSQL"), int(SqlDialect::PostgreSQL));
        m_dialect->addItem(QStringLiteral("MySQL"), int(SqlDialect::MySQL));
        m_dialect->addItem(QStringLiteral("SQLite"), int(SqlDialect::SQLite));
        bar->addWidget(m_dialect);

        m_themeCombo = new QComboBox;
        m_themeCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        m_themeCombo->setMinimumWidth(115);
        m_themeCombo->setToolTip(tr("Thème visuel de l'éditeur SQL."));
        for (const auto& th : sqlEditorThemes()) {
            m_themeCombo->addItem(th.label, th.id);
        }
        const int curThemeIdx = m_themeCombo->findData(SettingsManager::instance().settings().sqlEditorTheme);
        if (curThemeIdx >= 0) m_themeCombo->setCurrentIndex(curThemeIdx);
        bar->addWidget(m_themeCombo);

        auto* btnFormat = new QPushButton(tr("Formater"));
        btnFormat->setToolTip(tr("Indenter et mettre en forme le SQL (Ctrl+Maj+F)."));
        bar->addWidget(btnFormat);

        if (!compactDock) {
            auto* btnFromSchema = new QPushButton(tr("Schéma → SQL"));
            btnFromSchema->setToolTip(tr("Générer le script SQL depuis le schéma actif."));
            bar->addWidget(btnFromSchema);
            connect(btnFromSchema, &QPushButton::clicked, this, &SqlStudioWidget::refreshFromSchema);

            auto* btnAnalyze = new QPushButton(tr("Analyser"));
            bar->addWidget(btnAnalyze);
            connect(btnAnalyze, &QPushButton::clicked, this, &SqlStudioWidget::analyzeSql);

            auto* btnToMpd = new QPushButton(tr("SQL → MPD"));
            btnToMpd->setToolTip(tr("Importer ce script SQL sous forme de tables et clés étrangères."));
            bar->addWidget(btnToMpd);
            connect(btnToMpd, &QPushButton::clicked, this, [this] { importSql(false); });

            auto* btnToMcd = new QPushButton(tr("SQL → MCD"));
            btnToMcd->setToolTip(tr("Rétro-ingénierie : détecte les tables associatives et génère un MCD."));
            bar->addWidget(btnToMcd);
            connect(btnToMcd, &QPushButton::clicked, this, [this] { importSql(true); });

            auto* btnOpen = new QPushButton(tr("Ouvrir…"));
            bar->addWidget(btnOpen);
            connect(btnOpen, &QPushButton::clicked, this, &SqlStudioWidget::openSqlFile);

            auto* btnSave = new QPushButton(tr("Enregistrer…"));
            bar->addWidget(btnSave);
            connect(btnSave, &QPushButton::clicked, this, &SqlStudioWidget::saveSqlFile);
        }

        bar->addStretch();
        auto* btnCopy = new QPushButton(tr("Copier"));
        bar->addWidget(btnCopy);
        root->addLayout(bar);

        // Secondary action bar for compact dock + sync toggles
        auto* row2 = new QHBoxLayout;
        row2->setSpacing(6);
        m_livePreview = new QCheckBox(tr("Sync. auto SQL ↔ Schéma"));
        m_livePreview->setChecked(false); // Never overwrite typed SQL by surprise!
        m_livePreview->setToolTip(
            tr("Synchronisation bidirectionnelle : le SQL valide met à jour le schéma, "
               "et les modifications du schéma mettent à jour le SQL uniquement si vous n'avez pas saisi de script personnalisé."));
        row2->addWidget(m_livePreview);

        if (compactDock) {
            auto* btnFromSchema = new QPushButton(tr("Schéma → SQL"));
            auto* btnToMpd = new QPushButton(tr("SQL → MPD"));
            auto* btnToMcd = new QPushButton(tr("SQL → MCD"));
            auto* btnAnalyze = new QPushButton(tr("Analyser"));
            row2->addWidget(btnFromSchema);
            row2->addWidget(btnToMpd);
            row2->addWidget(btnToMcd);
            row2->addWidget(btnAnalyze);
            connect(btnFromSchema, &QPushButton::clicked, this, &SqlStudioWidget::refreshFromSchema);
            connect(btnToMpd, &QPushButton::clicked, this, [this] { importSql(false); });
            connect(btnToMcd, &QPushButton::clicked, this, [this] { importSql(true); });
            connect(btnAnalyze, &QPushButton::clicked, this, &SqlStudioWidget::analyzeSql);
        }
        row2->addStretch();
        root->addLayout(row2);

        // Splitter: SQL editor + diagnostics table
        auto* split = new QSplitter(Qt::Vertical);
        m_editor = new SqlCodeEdit;
        m_editor->setLineWrapMode(QPlainTextEdit::NoWrap);
        m_editor->setPlaceholderText(tr("-- Saisissez votre script SQL (Ctrl+Espace : auto-complétion, Ctrl+Maj+F : formater)\n"
                                        "-- Ou cliquez sur « Schéma → SQL » pour générer depuis le diagramme."));
        QFont mono(QStringLiteral("Consolas"));
        mono.setStyleHint(QFont::Monospace);
        mono.setPixelSize(SettingsManager::instance().settings().fontPixelSize);
        m_editor->setFont(mono);
        m_highlighter = new SqlHighlighter(m_editor->document());
        applyEditorTheme(SettingsManager::instance().settings().sqlEditorTheme);
        split->addWidget(m_editor);

        auto* diagWrap = new QWidget;
        auto* diagLay = new QVBoxLayout(diagWrap);
        diagLay->setContentsMargins(0, 2, 0, 0);
        diagLay->setSpacing(2);
        m_statusLabel = new QLabel(tr("Prêt. (Ctrl+Espace : suggestions)"));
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

        // Ctrl+Shift+F formats SQL
        auto* fmtSc = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+F")), this);
        fmtSc->setContext(Qt::WidgetWithChildrenShortcut);
        connect(fmtSc, &QShortcut::activated, this, &SqlStudioWidget::formatSql);

        // Debounced live SQL check + optional bidirectional sync + persistence
        m_parseTimer = new QTimer(this);
        m_parseTimer->setSingleShot(true);
        m_parseTimer->setInterval(450);
        connect(m_parseTimer, &QTimer::timeout, this, [this] {
            analyzeSql();
            if (m_scene && m_userEdited) {
                m_scene->sqlScript = m_editor->toPlainText();
            }
            if (m_livePreview->isChecked() && m_userEdited && m_scene) {
                const QString text = m_editor->toPlainText();
                const sqlp::ParseResult parsed = sqlp::parseSqlDdl(text.toStdString());
                if (!parsed.hasErrors() && !parsed.tables.empty()) {
                    m_suppressSchemaRefresh = true;
                    importSqlToScene(m_scene, text, false);
                    m_suppressSchemaRefresh = false;
                    rebuildCompleterWords();
                    m_statusLabel->setText(tr("Synchronisé SQL → MPD (%1 table(s)).").arg(int(parsed.tables.size())));
                }
            }
        });

        connect(m_editor, &QPlainTextEdit::textChanged, this, [this] {
            if (m_updatingFromSchema) return;
            m_userEdited = true;
            if (m_scene) m_scene->sqlScript = m_editor->toPlainText();
            m_parseTimer->start();
        });

        connect(btnFormat, &QPushButton::clicked, this, &SqlStudioWidget::formatSql);
        connect(btnCopy, &QPushButton::clicked, this, [this] {
            if (auto* cb = QGuiApplication::clipboard()) cb->setText(m_editor->toPlainText());
            m_statusLabel->setText(tr("SQL copié dans le presse-papiers."));
        });
        connect(m_dialect, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
            if (!m_userEdited && m_scene) refreshFromSchema();
        });
        connect(m_themeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
            const QString id = m_themeCombo->currentData().toString();
            AppSettings next = SettingsManager::instance().settings();
            next.sqlEditorTheme = id;
            SettingsManager::instance().apply(next, true);
            applyEditorTheme(id);
        });
        connect(m_livePreview, &QCheckBox::toggled, this, [this](bool on) {
            if (on && !m_userEdited && m_scene) refreshFromSchema();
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
            const QString id = SettingsManager::instance().settings().sqlEditorTheme;
            const int idx = m_themeCombo->findData(id);
            if (idx >= 0 && m_themeCombo->currentIndex() != idx) {
                QSignalBlocker bl(m_themeCombo);
                m_themeCombo->setCurrentIndex(idx);
            }
            applyEditorTheme(id);
        });

        rebuildCompleterWords();
    }

    void setScene(DiagramScene* scene)
    {
        if (m_scene == scene) {
            rebuildCompleterWords();
            return;
        }
        // Save current buffer back to previous scene so nothing is EVER lost on tab switch
        if (m_scene && m_userEdited) {
            m_scene->sqlScript = m_editor->toPlainText();
        }
        if (m_scene) disconnect(m_scene, nullptr, this, nullptr);
        m_scene = scene;
        if (m_scene) {
            connect(m_scene, &DiagramScene::modelChanged, this, [this] {
                rebuildCompleterWords();
                if (m_suppressSchemaRefresh) return;
                // Only regenerate when user hasn't written custom SQL (never wipe user text!)
                if (!m_userEdited && m_livePreview->isChecked()) {
                    refreshFromSchema();
                }
            });
            // Restore persisted SQL for this document if present
            if (!m_scene->sqlScript.isEmpty()) {
                m_updatingFromSchema = true;
                m_editor->setPlainText(m_scene->sqlScript);
                m_updatingFromSchema = false;
                m_userEdited = true;
                analyzeSql();
            } else if (!m_scene->allShapes().isEmpty()) {
                refreshFromSchema();
            } else {
                m_updatingFromSchema = true;
                m_editor->clear();
                m_updatingFromSchema = false;
                m_userEdited = false;
            }
        }
        rebuildCompleterWords();
    }

    void setSqlText(const QString& sql)
    {
        m_updatingFromSchema = true;
        m_editor->setPlainText(sql);
        m_updatingFromSchema = false;
        m_userEdited = !sql.trimmed().isEmpty();
        if (m_scene) m_scene->sqlScript = sql;
        analyzeSql();
    }

    QString sqlText() const { return m_editor->toPlainText(); }

public slots:
    void formatSql()
    {
        const QString formatted = formatSqlText(m_editor->toPlainText());
        if (formatted.trimmed().isEmpty()) return;
        const int pos = m_editor->textCursor().position();
        m_updatingFromSchema = true;
        m_editor->setPlainText(formatted);
        QTextCursor c = m_editor->textCursor();
        c.setPosition(qMin(pos, formatted.size()));
        m_editor->setTextCursor(c);
        m_updatingFromSchema = false;
        if (m_scene) m_scene->sqlScript = formatted;
        m_statusLabel->setText(tr("SQL formaté."));
    }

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
        m_userEdited = false;
        m_scene->sqlScript = res.sql;
        rebuildCompleterWords();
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
        // Persist user SQL and suppress modelChanged overwrite!
        m_scene->sqlScript = text;
        m_userEdited = true;
        m_suppressSchemaRefresh = true;
        importSqlToScene(m_scene, text, asMcd);
        m_suppressSchemaRefresh = false;
        rebuildCompleterWords();
        emit imported();
        m_statusLabel->setText(asMcd
            ? tr("Import MCD réussi (%1 tables converties). Script SQL conservé.").arg(int(parsed.tables.size()))
            : tr("Import MPD réussi (%1 tables). Script SQL conservé.").arg(int(parsed.tables.size())));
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
    void applyEditorTheme(const QString& themeId)
    {
        const SqlThemeColors th = resolveSqlTheme(themeId);
        if (m_editor) m_editor->setTheme(th);
        if (m_highlighter) m_highlighter->rebuildFormats(themeId);
    }

    void rebuildCompleterWords()
    {
        QSet<QString> words;
        for (const QString& w : sqlKeywords()) words.insert(w);
        for (const QString& w : sqlTypes()) words.insert(w);
        for (const QString& w : sqlFunctions()) words.insert(w);
        if (m_scene) {
            for (ShapeItem* s : m_scene->allShapes()) {
                const QString title = s->title().trimmed();
                if (!title.isEmpty()) {
                    QString clean = title;
                    clean.replace(QLatin1Char(' '), QLatin1Char('_'));
                    words.insert(clean);
                }
                for (const AttributeDef& a : s->attributes) {
                    if (!a.name.trimmed().isEmpty()) {
                        QString col = a.name.trimmed();
                        col.replace(QLatin1Char(' '), QLatin1Char('_'));
                        words.insert(col);
                    }
                }
            }
        }
        QStringList sorted = words.values();
        sorted.sort(Qt::CaseInsensitive);
        if (m_editor) m_editor->setCompletionWords(sorted);
    }

    bool m_compact = false;
    bool m_updatingFromSchema = false;
    bool m_userEdited = false;
    bool m_suppressSchemaRefresh = false;
    QPointer<DiagramScene> m_scene;
    QComboBox* m_dialect = nullptr;
    QComboBox* m_themeCombo = nullptr;
    QCheckBox* m_livePreview = nullptr;
    SqlCodeEdit* m_editor = nullptr;
    SqlHighlighter* m_highlighter = nullptr;
    QLabel* m_statusLabel = nullptr;
    QTableWidget* m_diagTable = nullptr;
    QTimer* m_parseTimer = nullptr;
};

} // namespace merise
