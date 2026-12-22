#pragma once

#include "mobileengine.h"
#include "mobiletypes.h"

#include <QObject>
#include <QRectF>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

class MobileController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QVariantList shapes READ shapes NOTIFY documentChanged)
    Q_PROPERTY(QVariantList links READ links NOTIFY documentChanged)
    Q_PROPERTY(int selectedShapeUid READ selectedShapeUid NOTIFY selectionChanged)
    Q_PROPERTY(int selectedLinkIndex READ selectedLinkIndex NOTIFY selectionChanged)
    Q_PROPERTY(QVariantMap selectedShape READ selectedShape NOTIFY selectionChanged)
    Q_PROPERTY(QVariantMap selectedLink READ selectedLink NOTIFY selectionChanged)

    Q_PROPERTY(bool canUndo READ canUndo NOTIFY historyChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY historyChanged)
    Q_PROPERTY(bool connectMode READ connectMode NOTIFY connectModeChanged)
    Q_PROPERTY(int connectSourceUid READ connectSourceUid NOTIFY connectModeChanged)

    Q_PROPERTY(bool darkTheme READ darkTheme WRITE setDarkTheme NOTIFY settingsChanged)
    Q_PROPERTY(bool showGrid READ showGrid WRITE setShowGrid NOTIFY settingsChanged)
    Q_PROPERTY(bool gridDots READ gridDots WRITE setGridDots NOTIFY settingsChanged)
    Q_PROPERTY(int gridSize READ gridSize WRITE setGridSize NOTIFY settingsChanged)
    Q_PROPERTY(bool snapToGrid READ snapToGrid WRITE setSnapToGrid NOTIFY settingsChanged)
    Q_PROPERTY(int pageFormat READ pageFormat WRITE setPageFormat NOTIFY settingsChanged)
    Q_PROPERTY(bool landscape READ landscape WRITE setLandscape NOTIFY settingsChanged)

    Q_PROPERTY(QRectF pageRect READ pageRect NOTIFY boundsChanged)
    Q_PROPERTY(QRectF pageGridRect READ pageGridRect NOTIFY boundsChanged)
    Q_PROPERTY(int pageCols READ pageCols NOTIFY boundsChanged)
    Q_PROPERTY(int pageRows READ pageRows NOTIFY boundsChanged)
    Q_PROPERTY(QRectF contentRect READ contentRect NOTIFY boundsChanged)

    Q_PROPERTY(int sqlDialect READ sqlDialect WRITE setSqlDialect NOTIFY toolsChanged)
    Q_PROPERTY(QString mldText READ mldText NOTIFY toolsChanged)
    Q_PROPERTY(QString sqlText READ sqlText NOTIFY toolsChanged)
    Q_PROPERTY(QVariantList dictionary READ dictionary NOTIFY toolsChanged)
    Q_PROPERTY(QVariantList issues READ issues NOTIFY toolsChanged)
    Q_PROPERTY(int errorCount READ errorCount NOTIFY toolsChanged)
    Q_PROPERTY(int warningCount READ warningCount NOTIFY toolsChanged)
    Q_PROPERTY(QString fdResult READ fdResult NOTIFY fdChanged)

    Q_PROPERTY(QVariantList lessons READ lessons CONSTANT)
    Q_PROPERTY(QVariantList exercises READ exercises NOTIFY documentChanged)
    Q_PROPERTY(QVariantList quizQuestions READ quizQuestions CONSTANT)
    Q_PROPERTY(QVariantList glossary READ glossary CONSTANT)

    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusChanged)
    Q_PROPERTY(QString currentFileName READ currentFileName NOTIFY fileChanged)

public:
    explicit MobileController(QObject* parent = nullptr);

    QVariantList shapes() const;
    QVariantList links() const;
    int selectedShapeUid() const { return m_selectedShapeUid; }
    int selectedLinkIndex() const { return m_selectedLinkIndex; }
    QVariantMap selectedShape() const;
    QVariantMap selectedLink() const;

    bool canUndo() const { return !m_undoStack.isEmpty(); }
    bool canRedo() const { return !m_redoStack.isEmpty(); }
    bool connectMode() const { return m_connectMode; }
    int connectSourceUid() const { return m_connectSourceUid; }

    bool darkTheme() const { return m_darkTheme; }
    bool showGrid() const { return m_showGrid; }
    bool gridDots() const { return m_gridDots; }
    int gridSize() const { return m_gridSize; }
    bool snapToGrid() const { return m_snapToGrid; }
    int pageFormat() const { return int(m_pageFormat); }
    bool landscape() const { return m_landscape; }

    void setDarkTheme(bool v);
    void setShowGrid(bool v);
    void setGridDots(bool v);
    void setGridSize(int v);
    void setSnapToGrid(bool v);
    void setPageFormat(int v);
    void setLandscape(bool v);

    QRectF pageRect() const;
    QRectF pageGridRect() const { return m_pageGridRect; }
    int pageCols() const { return m_pageCols; }
    int pageRows() const { return m_pageRows; }
    QRectF contentRect() const;

    int sqlDialect() const { return int(m_sqlDialect); }
    void setSqlDialect(int v);
    QString mldText() const { return m_mldText; }
    QString sqlText() const { return m_sqlText; }
    QVariantList dictionary() const { return m_dictionary; }
    QVariantList issues() const { return m_issues; }
    int errorCount() const { return m_errorCount; }
    int warningCount() const { return m_warningCount; }
    QString fdResult() const { return m_fdResult; }

    QVariantList lessons() const;
    QVariantList exercises() const;
    QVariantList quizQuestions() const;
    QVariantList glossary() const;

    QString statusMessage() const { return m_statusMessage; }
    QString currentFileName() const { return m_currentFileName; }

    // Canvas interaction
    Q_INVOKABLE int addShape(int kind, qreal x, qreal y);
    Q_INVOKABLE void beginMoveShape();
    Q_INVOKABLE void moveShape(int uid, qreal x, qreal y);
    Q_INVOKABLE void endMoveShape();
    Q_INVOKABLE void selectShape(int uid);
    Q_INVOKABLE void selectLink(int index);
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE void deleteSelected();
    Q_INVOKABLE void duplicateSelected();

    // Connection mode
    Q_INVOKABLE void startConnect(int sourceUid);
    Q_INVOKABLE void cancelConnect();
    Q_INVOKABLE bool completeConnect(int targetUid);

    // Inspector editing
    Q_INVOKABLE void updateShapeTitle(int uid, const QString& title);
    Q_INVOKABLE void updateShapeRawText(int uid, const QString& text);
    Q_INVOKABLE void updateShapeConstraint(int uid, const QString& code);
    Q_INVOKABLE void updateShapeDescription(int uid, const QString& desc);
    Q_INVOKABLE void addAttribute(int uid, const QString& name, const QString& type,
                                  bool pk, bool nn, bool uq, bool ai, const QString& defVal);
    Q_INVOKABLE void updateAttribute(int uid, int attrIdx, const QString& name, const QString& type,
                                     bool pk, bool nn, bool uq, bool ai, const QString& defVal);
    Q_INVOKABLE void removeAttribute(int uid, int attrIdx);
    Q_INVOKABLE void updateLink(int index, const QString& la, const QString& lb,
                                const QString& role, int style, bool relative, bool arrow);

    // History
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();

    // Layout & documents
    Q_INVOKABLE void autoLayout();
    Q_INVOKABLE void fitPageToContent();
    Q_INVOKABLE void newDocument();
    Q_INVOKABLE void loadExampleSimple();
    Q_INVOKABLE void loadExampleComplete();

    // Tools
    Q_INVOKABLE void runCheck();
    Q_INVOKABLE void regenerateMldSql();
    Q_INVOKABLE void copyToClipboard(const QString& text);
    Q_INVOKABLE QVariantMap importSqlText(const QString& sql, bool asMcd);
    Q_INVOKABLE void analyzeFunctionalDeps(const QString& attrsCsv, const QString& fdsText);

    // File I/O & Exports (handles both file:// and Android content:// URIs)
    Q_INVOKABLE bool openMeriseFile(const QUrl& url);
    Q_INVOKABLE bool saveMeriseFile(const QUrl& url);
    Q_INVOKABLE bool exportPng(const QUrl& url);
    Q_INVOKABLE bool exportSvg(const QUrl& url);
    Q_INVOKABLE bool exportPdf(const QUrl& url, bool multiPage);
    Q_INVOKABLE bool exportSql(const QUrl& url);
    Q_INVOKABLE QString quickExportPath(const QString& baseName, const QString& ext) const;
    Q_INVOKABLE bool quickExportPng();
    Q_INVOKABLE bool quickExportSvg();
    Q_INVOKABLE bool quickExportPdf(bool multiPage);
    Q_INVOKABLE bool quickExportMerise();
    Q_INVOKABLE bool quickExportSql();

signals:
    void documentChanged();
    void selectionChanged();
    void historyChanged();
    void connectModeChanged();
    void settingsChanged();
    void boundsChanged();
    void toolsChanged();
    void fdChanged();
    void statusChanged();
    void fileChanged();
    void requestCenterCanvas();

private:
    void pushUndoSnapshot();
    void recomputeBounds();
    void refreshTools();
    void setStatus(const QString& msg);
    void saveSettings();
    void loadSettings();
    QString urlToPath(const QUrl& url) const;

    merise_mobile::DocumentData m_doc;
    QList<QJsonObject> m_undoStack;
    QList<QJsonObject> m_redoStack;
    QJsonObject m_moveBefore;
    bool m_moving = false;

    int m_selectedShapeUid = 0;
    int m_selectedLinkIndex = -1;
    bool m_connectMode = false;
    int m_connectSourceUid = 0;

    bool m_darkTheme = false;
    bool m_showGrid = true;
    bool m_gridDots = false;
    int m_gridSize = 20;
    bool m_snapToGrid = true;
    merise_mobile::PageFormat m_pageFormat = merise_mobile::PageFormat::A4;
    bool m_landscape = true;

    QRectF m_pageGridRect;
    int m_pageCols = 1;
    int m_pageRows = 1;

    merise_mobile::SqlDialect m_sqlDialect = merise_mobile::SqlDialect::MySQL;
    QString m_mldText;
    QString m_sqlText;
    QVariantList m_dictionary;
    QVariantList m_issues;
    int m_errorCount = 0;
    int m_warningCount = 0;
    QString m_fdResult;

    QString m_statusMessage;
    QString m_currentFileName = QStringLiteral("sans-titre.merise");
};
