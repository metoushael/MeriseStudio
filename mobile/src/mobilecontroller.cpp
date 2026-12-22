#include "mobilecontroller.h"
#include "mobileexporter.h"
#include "../../src/core/fd.h"

#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QSettings>
#include <QStandardPaths>
#include <cmath>

using namespace merise_mobile;

MobileController::MobileController(QObject* parent)
    : QObject(parent)
{
    loadSettings();
    loadSimpleExample(m_doc);
    recomputeBounds();
    refreshTools();
    setStatus(QStringLiteral("Exemple E-commerce chargé."));
}

void MobileController::loadSettings()
{
    QSettings st(QStringLiteral("DigitalMind"), QStringLiteral("MeriseStudioMobile"));
    m_darkTheme = st.value(QStringLiteral("darkTheme"), false).toBool();
    m_showGrid = st.value(QStringLiteral("showGrid"), true).toBool();
    m_gridDots = st.value(QStringLiteral("gridDots"), false).toBool();
    m_gridSize = qBound(10, st.value(QStringLiteral("gridSize"), 20).toInt(), 60);
    m_snapToGrid = st.value(QStringLiteral("snapToGrid"), true).toBool();
    m_pageFormat = PageFormat(qBound(0, st.value(QStringLiteral("pageFormat"), 0).toInt(), 3));
    m_landscape = st.value(QStringLiteral("landscape"), true).toBool();
    m_sqlDialect = SqlDialect(qBound(0, st.value(QStringLiteral("sqlDialect"), 0).toInt(), 2));
}

void MobileController::saveSettings()
{
    QSettings st(QStringLiteral("DigitalMind"), QStringLiteral("MeriseStudioMobile"));
    st.setValue(QStringLiteral("darkTheme"), m_darkTheme);
    st.setValue(QStringLiteral("showGrid"), m_showGrid);
    st.setValue(QStringLiteral("gridDots"), m_gridDots);
    st.setValue(QStringLiteral("gridSize"), m_gridSize);
    st.setValue(QStringLiteral("snapToGrid"), m_snapToGrid);
    st.setValue(QStringLiteral("pageFormat"), int(m_pageFormat));
    st.setValue(QStringLiteral("landscape"), m_landscape);
    st.setValue(QStringLiteral("sqlDialect"), int(m_sqlDialect));
}

void MobileController::setStatus(const QString& msg)
{
    m_statusMessage = msg;
    emit statusChanged();
}

void MobileController::pushUndoSnapshot()
{
    m_undoStack.append(documentToJson(m_doc));
    if (m_undoStack.size() > 60) m_undoStack.removeFirst();
    m_redoStack.clear();
    emit historyChanged();
}

void MobileController::recomputeBounds()
{
    const auto dims = pageGridDimensions(m_doc, m_pageFormat, m_landscape, &m_pageGridRect);
    m_pageCols = dims.first;
    m_pageRows = dims.second;
    emit boundsChanged();
}

void MobileController::refreshTools()
{
    const auto rep = checkDocument(m_doc);
    m_errorCount = rep.errorCount;
    m_warningCount = rep.warningCount;
    m_issues.clear();
    for (const auto& is : rep.issues) {
        QVariantMap m;
        m[QStringLiteral("severity")] = int(is.severity);
        m[QStringLiteral("code")] = is.code;
        m[QStringLiteral("message")] = is.message;
        m[QStringLiteral("suggestion")] = is.suggestion;
        m[QStringLiteral("shapeUid")] = is.shapeUid;
        m_issues.append(m);
    }

    const auto res = generateMldAndSql(m_doc, m_sqlDialect);
    m_mldText = res.mld;
    m_sqlText = res.sql;
    m_dictionary.clear();
    for (const auto& d : res.dictionary) {
        QVariantMap m;
        m[QStringLiteral("owner")] = d.entityOrAssoc;
        m[QStringLiteral("code")] = d.code;
        m[QStringLiteral("type")] = d.type;
        m[QStringLiteral("constraints")] = d.constraints;
        m[QStringLiteral("isKey")] = d.isKey;
        m_dictionary.append(m);
    }
    emit toolsChanged();
}

// ---------------------------------------------------------------- Model getters
static QVariantMap attrToMap(const AttributeData& a)
{
    QVariantMap m;
    m[QStringLiteral("name")] = a.name;
    m[QStringLiteral("type")] = a.type;
    m[QStringLiteral("pk")] = a.primaryKey;
    m[QStringLiteral("nn")] = a.notNull;
    m[QStringLiteral("uq")] = a.unique;
    m[QStringLiteral("ai")] = a.autoIncrement;
    m[QStringLiteral("def")] = a.defaultValue;
    return m;
}

static QVariantMap shapeToMap(const ShapeData& s)
{
    QVariantMap m;
    m[QStringLiteral("uid")] = s.uid;
    m[QStringLiteral("kind")] = int(s.kind);
    m[QStringLiteral("kindLabel")] = kindLabel(s.kind);
    m[QStringLiteral("x")] = s.x;
    m[QStringLiteral("y")] = s.y;
    m[QStringLiteral("w")] = s.w;
    m[QStringLiteral("h")] = s.h;
    m[QStringLiteral("title")] = s.title();
    m[QStringLiteral("text")] = s.text;
    m[QStringLiteral("description")] = s.description;
    m[QStringLiteral("constraintCode")] = s.constraintCode;
    m[QStringLiteral("supportsAttrs")] = s.supportsStructuredAttrs();
    QVariantList attrList;
    for (const auto& a : s.attributes) attrList.append(attrToMap(a));
    m[QStringLiteral("attributes")] = attrList;
    return m;
}

QVariantList MobileController::shapes() const
{
    QVariantList out;
    for (const auto& s : m_doc.shapes) out.append(shapeToMap(s));
    return out;
}

QVariantList MobileController::links() const
{
    QVariantList out;
    for (int i = 0; i < m_doc.links.size(); ++i) {
        const auto& l = m_doc.links[i];
        QVariantMap m;
        m[QStringLiteral("index")] = i;
        m[QStringLiteral("aUid")] = l.aUid;
        m[QStringLiteral("bUid")] = l.bUid;
        m[QStringLiteral("la")] = l.la;
        m[QStringLiteral("lb")] = l.lb;
        m[QStringLiteral("role")] = l.role;
        m[QStringLiteral("style")] = int(l.style);
        m[QStringLiteral("relative")] = l.relative;
        m[QStringLiteral("arrow")] = l.arrow;
        const ShapeData* sa = m_doc.findShape(l.aUid);
        const ShapeData* sb = m_doc.findShape(l.bUid);
        m[QStringLiteral("aTitle")] = sa ? sa->title() : QStringLiteral("?");
        m[QStringLiteral("bTitle")] = sb ? sb->title() : QStringLiteral("?");
        out.append(m);
    }
    return out;
}

QVariantMap MobileController::selectedShape() const
{
    const ShapeData* s = m_doc.findShape(m_selectedShapeUid);
    return s ? shapeToMap(*s) : QVariantMap();
}

QVariantMap MobileController::selectedLink() const
{
    if (m_selectedLinkIndex < 0 || m_selectedLinkIndex >= m_doc.links.size()) return {};
    const auto all = links();
    return all[m_selectedLinkIndex].toMap();
}

// ---------------------------------------------------------------- Settings
void MobileController::setDarkTheme(bool v) { if (m_darkTheme == v) return; m_darkTheme = v; saveSettings(); emit settingsChanged(); }
void MobileController::setShowGrid(bool v) { if (m_showGrid == v) return; m_showGrid = v; saveSettings(); emit settingsChanged(); }
void MobileController::setGridDots(bool v) { if (m_gridDots == v) return; m_gridDots = v; saveSettings(); emit settingsChanged(); }
void MobileController::setGridSize(int v) { v = qBound(10, v, 60); if (m_gridSize == v) return; m_gridSize = v; saveSettings(); emit settingsChanged(); }
void MobileController::setSnapToGrid(bool v) { if (m_snapToGrid == v) return; m_snapToGrid = v; saveSettings(); emit settingsChanged(); }
void MobileController::setPageFormat(int v)
{
    const auto f = PageFormat(qBound(0, v, 3));
    if (m_pageFormat == f) return;
    m_pageFormat = f;
    saveSettings();
    recomputeBounds();
    emit settingsChanged();
}
void MobileController::setLandscape(bool v)
{
    if (m_landscape == v) return;
    m_landscape = v;
    saveSettings();
    recomputeBounds();
    emit settingsChanged();
}
void MobileController::setSqlDialect(int v)
{
    const auto d = SqlDialect(qBound(0, v, 2));
    if (m_sqlDialect == d) return;
    m_sqlDialect = d;
    saveSettings();
    refreshTools();
}

QRectF MobileController::pageRect() const { return merise_mobile::pageRect(m_pageFormat, m_landscape); }
QRectF MobileController::contentRect() const { return contentBounds(m_doc, m_pageFormat, m_landscape, 40.0); }

// ---------------------------------------------------------------- Canvas interactions
int MobileController::addShape(int kindInt, qreal x, qreal y)
{
    pushUndoSnapshot();
    const Kind k = Kind(qBound(0, kindInt, int(Kind::Constraint)));
    ShapeData s;
    s.uid = m_doc.nextUid++;
    s.kind = k;
    s.text = defaultTextForKind(k);
    if (k == Kind::Constraint) s.constraintCode = QStringLiteral("X");
    s.syncAttributesFromText();
    s.autoSize();
    if (m_snapToGrid && m_gridSize > 0) {
        x = qRound(x / m_gridSize) * m_gridSize;
        y = qRound(y / m_gridSize) * m_gridSize;
    }
    s.x = x;
    s.y = y;
    s.layerId = m_doc.activeLayerId;
    m_doc.shapes.append(s);

    m_selectedShapeUid = s.uid;
    m_selectedLinkIndex = -1;
    recomputeBounds();
    refreshTools();
    emit documentChanged();
    emit selectionChanged();
    setStatus(QStringLiteral("%1 ajouté(e).").arg(kindLabel(k)));
    return s.uid;
}

void MobileController::beginMoveShape()
{
    m_moveBefore = documentToJson(m_doc);
    m_moving = true;
}

void MobileController::moveShape(int uid, qreal x, qreal y)
{
    ShapeData* s = m_doc.findShape(uid);
    if (!s || s->locked) return;
    if (m_snapToGrid && m_gridSize > 0) {
        x = qRound(x / m_gridSize) * m_gridSize;
        y = qRound(y / m_gridSize) * m_gridSize;
    }
    if (qFuzzyCompare(s->x, x) && qFuzzyCompare(s->y, y)) return;
    s->x = x;
    s->y = y;
    recomputeBounds();
    emit documentChanged();
}

void MobileController::endMoveShape()
{
    if (!m_moving) return;
    m_moving = false;
    const QJsonObject after = documentToJson(m_doc);
    if (after != m_moveBefore) {
        m_undoStack.append(m_moveBefore);
        if (m_undoStack.size() > 60) m_undoStack.removeFirst();
        m_redoStack.clear();
        emit historyChanged();
        refreshTools();
    }
}

void MobileController::selectShape(int uid)
{
    if (m_selectedShapeUid == uid && m_selectedLinkIndex == -1) return;
    m_selectedShapeUid = uid;
    m_selectedLinkIndex = -1;
    emit selectionChanged();
}

void MobileController::selectLink(int index)
{
    if (index < 0 || index >= m_doc.links.size()) return;
    m_selectedShapeUid = 0;
    m_selectedLinkIndex = index;
    emit selectionChanged();
}

void MobileController::clearSelection()
{
    if (m_selectedShapeUid == 0 && m_selectedLinkIndex == -1) return;
    m_selectedShapeUid = 0;
    m_selectedLinkIndex = -1;
    emit selectionChanged();
}

void MobileController::deleteSelected()
{
    if (m_selectedShapeUid > 0) {
        pushUndoSnapshot();
        const int uid = m_selectedShapeUid;
        for (int i = m_doc.links.size() - 1; i >= 0; --i) {
            if (m_doc.links[i].aUid == uid || m_doc.links[i].bUid == uid) m_doc.links.removeAt(i);
        }
        const int idx = m_doc.indexOfShape(uid);
        if (idx >= 0) m_doc.shapes.removeAt(idx);
        m_selectedShapeUid = 0;
        recomputeBounds();
        refreshTools();
        emit documentChanged();
        emit selectionChanged();
        setStatus(QStringLiteral("Élément supprimé."));
    } else if (m_selectedLinkIndex >= 0 && m_selectedLinkIndex < m_doc.links.size()) {
        pushUndoSnapshot();
        m_doc.links.removeAt(m_selectedLinkIndex);
        m_selectedLinkIndex = -1;
        refreshTools();
        emit documentChanged();
        emit selectionChanged();
        setStatus(QStringLiteral("Lien supprimé."));
    }
}

void MobileController::duplicateSelected()
{
    const ShapeData* src = m_doc.findShape(m_selectedShapeUid);
    if (!src) return;
    pushUndoSnapshot();
    ShapeData copy = *src;
    copy.uid = m_doc.nextUid++;
    copy.x += 40.0;
    copy.y += 40.0;
    m_doc.shapes.append(copy);
    m_selectedShapeUid = copy.uid;
    recomputeBounds();
    refreshTools();
    emit documentChanged();
    emit selectionChanged();
    setStatus(QStringLiteral("Élément dupliqué."));
}

// ---------------------------------------------------------------- Connections
void MobileController::startConnect(int sourceUid)
{
    if (!m_doc.findShape(sourceUid)) return;
    m_connectMode = true;
    m_connectSourceUid = sourceUid;
    emit connectModeChanged();
    setStatus(QStringLiteral("Touchez la forme cible pour créer le lien."));
}

void MobileController::cancelConnect()
{
    if (!m_connectMode) return;
    m_connectMode = false;
    m_connectSourceUid = 0;
    emit connectModeChanged();
}

bool MobileController::completeConnect(int targetUid)
{
    if (!m_connectMode) return false;
    const ShapeData* src = m_doc.findShape(m_connectSourceUid);
    const ShapeData* dst = m_doc.findShape(targetUid);
    m_connectMode = false;
    m_connectSourceUid = 0;
    emit connectModeChanged();
    if (!src || !dst) return false;

    pushUndoSnapshot();
    LinkData l;
    l.aUid = src->uid;
    l.bUid = dst->uid;
    if (src->kind == Kind::Inheritance || dst->kind == Kind::Inheritance) {
        l.style = LinkStyle::Inheritance;
        l.arrow = true;
        l.la = QString();
        l.lb = QString();
    } else if (src->kind == Kind::Entity && dst->kind == Kind::Association) {
        l.la = QStringLiteral("0,n");
        l.lb = QString();
    } else if (src->kind == Kind::Association && dst->kind == Kind::Entity) {
        l.la = QString();
        l.lb = QStringLiteral("0,n");
    } else if (src->kind == Kind::Table || dst->kind == Kind::Table) {
        l.style = LinkStyle::Arrow;
        l.arrow = true;
        l.la = QStringLiteral("FK");
        l.lb = QStringLiteral("PK");
    } else {
        l.la = QString();
        l.lb = QString();
    }
    l.layerId = m_doc.activeLayerId;
    m_doc.links.append(l);
    m_selectedShapeUid = 0;
    m_selectedLinkIndex = m_doc.links.size() - 1;
    refreshTools();
    emit documentChanged();
    emit selectionChanged();
    setStatus(QStringLiteral("Lien créé entre %1 et %2.").arg(src->title(), dst->title()));
    return true;
}

// ---------------------------------------------------------------- Inspector editing
void MobileController::updateShapeTitle(int uid, const QString& title)
{
    ShapeData* s = m_doc.findShape(uid);
    if (!s || title.trimmed().isEmpty()) return;
    pushUndoSnapshot();
    if (s->supportsStructuredAttrs()) {
        s->syncTextFromAttributes(title);
    } else {
        QStringList lines = s->text.split('\n');
        if (lines.isEmpty()) lines << title.trimmed();
        else lines[0] = title.trimmed();
        s->text = lines.join('\n');
    }
    if (!s->customSized) s->autoSize();
    recomputeBounds();
    refreshTools();
    emit documentChanged();
    emit selectionChanged();
}

void MobileController::updateShapeRawText(int uid, const QString& text)
{
    ShapeData* s = m_doc.findShape(uid);
    if (!s) return;
    pushUndoSnapshot();
    s->text = text;
    if (s->supportsStructuredAttrs()) s->syncAttributesFromText();
    if (!s->customSized) s->autoSize();
    recomputeBounds();
    refreshTools();
    emit documentChanged();
    emit selectionChanged();
}

void MobileController::updateShapeConstraint(int uid, const QString& code)
{
    ShapeData* s = m_doc.findShape(uid);
    if (!s) return;
    pushUndoSnapshot();
    s->constraintCode = code.trimmed().toUpper();
    s->text = s->constraintCode;
    refreshTools();
    emit documentChanged();
    emit selectionChanged();
}

void MobileController::updateShapeDescription(int uid, const QString& desc)
{
    ShapeData* s = m_doc.findShape(uid);
    if (!s) return;
    pushUndoSnapshot();
    s->description = desc;
    emit documentChanged();
    emit selectionChanged();
}

void MobileController::addAttribute(int uid, const QString& name, const QString& type,
                                    bool pk, bool nn, bool uq, bool ai, const QString& defVal)
{
    ShapeData* s = m_doc.findShape(uid);
    if (!s || !s->supportsStructuredAttrs() || name.trimmed().isEmpty()) return;
    pushUndoSnapshot();
    AttributeData a;
    a.name = name.trimmed();
    a.type = type.trimmed().isEmpty() ? QStringLiteral("VARCHAR(100)") : type.trimmed().toUpper();
    a.primaryKey = pk;
    a.notNull = nn || pk;
    a.unique = uq;
    a.autoIncrement = ai;
    a.defaultValue = defVal.trimmed();
    s->attributes.append(a);
    s->syncTextFromAttributes(s->title());
    if (!s->customSized) s->autoSize();
    recomputeBounds();
    refreshTools();
    emit documentChanged();
    emit selectionChanged();
}

void MobileController::updateAttribute(int uid, int attrIdx, const QString& name, const QString& type,
                                       bool pk, bool nn, bool uq, bool ai, const QString& defVal)
{
    ShapeData* s = m_doc.findShape(uid);
    if (!s || attrIdx < 0 || attrIdx >= s->attributes.size() || name.trimmed().isEmpty()) return;
    pushUndoSnapshot();
    auto& a = s->attributes[attrIdx];
    a.name = name.trimmed();
    a.type = type.trimmed().isEmpty() ? QStringLiteral("VARCHAR(100)") : type.trimmed().toUpper();
    a.primaryKey = pk;
    a.notNull = nn || pk;
    a.unique = uq;
    a.autoIncrement = ai;
    a.defaultValue = defVal.trimmed();
    s->syncTextFromAttributes(s->title());
    if (!s->customSized) s->autoSize();
    recomputeBounds();
    refreshTools();
    emit documentChanged();
    emit selectionChanged();
}

void MobileController::removeAttribute(int uid, int attrIdx)
{
    ShapeData* s = m_doc.findShape(uid);
    if (!s || attrIdx < 0 || attrIdx >= s->attributes.size()) return;
    pushUndoSnapshot();
    s->attributes.removeAt(attrIdx);
    s->syncTextFromAttributes(s->title());
    if (!s->customSized) s->autoSize();
    recomputeBounds();
    refreshTools();
    emit documentChanged();
    emit selectionChanged();
}

void MobileController::updateLink(int index, const QString& la, const QString& lb,
                                  const QString& role, int style, bool relative, bool arrow)
{
    if (index < 0 || index >= m_doc.links.size()) return;
    pushUndoSnapshot();
    auto& l = m_doc.links[index];
    l.la = la.trimmed();
    l.lb = lb.trimmed();
    l.role = role.trimmed();
    l.style = LinkStyle(qBound(0, style, int(LinkStyle::Cif)));
    l.relative = relative;
    l.arrow = arrow;
    refreshTools();
    emit documentChanged();
    emit selectionChanged();
}

// ---------------------------------------------------------------- Undo / Redo
void MobileController::undo()
{
    if (m_undoStack.isEmpty()) return;
    m_redoStack.append(documentToJson(m_doc));
    documentFromJson(m_doc, m_undoStack.takeLast());
    clearSelection();
    recomputeBounds();
    refreshTools();
    emit documentChanged();
    emit historyChanged();
    setStatus(QStringLiteral("Action annulée."));
}

void MobileController::redo()
{
    if (m_redoStack.isEmpty()) return;
    m_undoStack.append(documentToJson(m_doc));
    documentFromJson(m_doc, m_redoStack.takeLast());
    clearSelection();
    recomputeBounds();
    refreshTools();
    emit documentChanged();
    emit historyChanged();
    setStatus(QStringLiteral("Action rétablie."));
}

// ---------------------------------------------------------------- Layout & Documents
void MobileController::autoLayout()
{
    if (m_doc.shapes.isEmpty()) return;
    pushUndoSnapshot();
    applyAutoLayout(m_doc);
    recomputeBounds();
    refreshTools();
    emit documentChanged();
    emit requestCenterCanvas();
    setStatus(QStringLiteral("Schéma réorganisé automatiquement."));
}

void MobileController::fitPageToContent()
{
    if (m_doc.shapes.isEmpty()) return;
    pushUndoSnapshot();
    const QRectF cb = contentBounds(m_doc, m_pageFormat, m_landscape, 0.0);
    const QPointF delta = pageRect().center() - cb.center();
    const qreal sx = qRound(delta.x() / m_gridSize) * m_gridSize;
    const qreal sy = qRound(delta.y() / m_gridSize) * m_gridSize;
    for (auto& s : m_doc.shapes) {
        s.x += sx;
        s.y += sy;
    }
    recomputeBounds();
    emit documentChanged();
    emit requestCenterCanvas();
    setStatus(QStringLiteral("Schéma recentré sur la page."));
}

void MobileController::newDocument()
{
    pushUndoSnapshot();
    m_doc = DocumentData();
    m_doc.ensureDefaultLayer();
    m_currentFileName = QStringLiteral("sans-titre.merise");
    clearSelection();
    recomputeBounds();
    refreshTools();
    emit documentChanged();
    emit fileChanged();
    emit requestCenterCanvas();
    setStatus(QStringLiteral("Nouveau schéma créé."));
}

void MobileController::loadExampleSimple()
{
    pushUndoSnapshot();
    merise_mobile::loadSimpleExample(m_doc);
    m_currentFileName = QStringLiteral("exemple-ecommerce.merise");
    clearSelection();
    recomputeBounds();
    refreshTools();
    emit documentChanged();
    emit fileChanged();
    emit requestCenterCanvas();
    setStatus(QStringLiteral("Exemple E-commerce chargé."));
}

void MobileController::loadExampleComplete()
{
    pushUndoSnapshot();
    merise_mobile::loadCompleteExample(m_doc);
    m_currentFileName = QStringLiteral("exemple-merise2.merise");
    clearSelection();
    recomputeBounds();
    refreshTools();
    emit documentChanged();
    emit fileChanged();
    emit requestCenterCanvas();
    setStatus(QStringLiteral("Exemple Merise 2 complet chargé."));
}

// ---------------------------------------------------------------- Tools
void MobileController::runCheck()
{
    refreshTools();
    setStatus(QStringLiteral("Audit terminé : %1 erreur(s), %2 avertissement(s).")
                  .arg(m_errorCount).arg(m_warningCount));
}

void MobileController::regenerateMldSql()
{
    refreshTools();
    setStatus(QStringLiteral("MLD et SQL (%1) actualisés.").arg(sqlDialectName(m_sqlDialect)));
}

void MobileController::copyToClipboard(const QString& text)
{
    if (auto* cb = QGuiApplication::clipboard()) cb->setText(text);
    setStatus(QStringLiteral("Copié dans le presse-papiers."));
}

QVariantMap MobileController::importSqlText(const QString& sql, bool asMcd)
{
    DocumentData temp;
    const auto res = importSqlToDocument(temp, sql, asMcd);
    QVariantMap out;
    out[QStringLiteral("ok")] = res.ok;
    out[QStringLiteral("errors")] = res.errors;
    out[QStringLiteral("warnings")] = res.warnings;
    out[QStringLiteral("tables")] = res.tablesImported;
    out[QStringLiteral("links")] = res.linksImported;
    if (res.ok) {
        pushUndoSnapshot();
        m_doc = temp;
        clearSelection();
        recomputeBounds();
        refreshTools();
        emit documentChanged();
        emit requestCenterCanvas();
        setStatus(QStringLiteral("Import SQL réussi : %1 table(s), %2 lien(s).")
                      .arg(res.tablesImported).arg(res.linksImported));
    }
    return out;
}

void MobileController::analyzeFunctionalDeps(const QString& attrsCsv, const QString& fdsText)
{
    std::vector<std::string> errors;
    const auto attrs = merise::fd::parseAttrList(attrsCsv.toStdString());
    const auto fds = merise::fd::parseFDText(fdsText.toStdString(), &errors);
    if (!errors.empty()) {
        QStringList errList;
        for (const auto& e : errors) errList << QString::fromStdString(e);
        m_fdResult = QStringLiteral("Erreurs de syntaxe :\n") + errList.join('\n');
        emit fdChanged();
        return;
    }
    if (attrs.empty() || fds.empty()) {
        m_fdResult = QStringLiteral("Saisissez la liste des attributs (ex: id, nom, ville, cp) et les DF (ex: id -> nom, cp ; cp -> ville).");
        emit fdChanged();
        return;
    }
    const auto an = merise::fd::analyze(attrs, fds);
    QStringList lines;
    lines << QStringLiteral("Forme normale atteinte : %1").arg(QString::fromStdString(an.highestForm));
    lines << QStringLiteral("Clés candidates :");
    for (const auto& k : an.candidateKeys) {
        lines << QStringLiteral("  - { %1 }").arg(QString::fromStdString(merise::fd::formatSet(k)));
    }
    lines << QStringLiteral("\nCouverture minimale :");
    for (const auto& f : an.minimalCover) {
        lines << QStringLiteral("  - %1").arg(QString::fromStdString(merise::fd::formatFD(f)));
    }
    if (!an.violations.empty()) {
        lines << QStringLiteral("\nViolations détectées :");
        for (const auto& v : an.violations) {
            lines << QStringLiteral("  [%1] %2 : %3")
                         .arg(QString::fromStdString(v.normalForm),
                              QString::fromStdString(merise::fd::formatFD(v.fd)),
                              QString::fromStdString(v.explanation));
        }
    } else {
        lines << QStringLiteral("\nAucune violation : relation normalisée en BCNF.");
    }
    m_fdResult = lines.join('\n');
    emit fdChanged();
}

// ---------------------------------------------------------------- Learning data
QVariantList MobileController::lessons() const
{
    QVariantList out;
    for (const auto& l : merise::learn::builtinLessons()) {
        QVariantMap m;
        m[QStringLiteral("title")] = QString::fromStdString(l.title);
        m[QStringLiteral("summary")] = QString::fromStdString(l.summary);
        m[QStringLiteral("body")] = QString::fromStdString(l.body);
        m[QStringLiteral("level")] = QString::fromStdString(l.level);
        out.append(m);
    }
    return out;
}

QVariantList MobileController::exercises() const
{
    QVariantList out;
    const auto stats = computeModelStats(m_doc);
    for (const auto& ex : merise::learn::builtinExercises()) {
        const auto ev = merise::learn::evaluateExercise(ex, stats);
        QVariantMap m;
        m[QStringLiteral("id")] = QString::fromStdString(ex.id);
        m[QStringLiteral("title")] = QString::fromStdString(ex.title);
        m[QStringLiteral("difficulty")] = QString::fromStdString(ex.difficulty);
        m[QStringLiteral("statement")] = QString::fromStdString(ex.statement);
        m[QStringLiteral("solutionExampleId")] = QString::fromStdString(ex.solutionExampleId);
        m[QStringLiteral("percent")] = ev.percent();
        m[QStringLiteral("passed")] = ev.passed;
        m[QStringLiteral("total")] = ev.total;
        QStringList okL, missL, hintsL;
        for (const auto& s : ev.okItems) okL << QString::fromStdString(s);
        for (const auto& s : ev.missingItems) missL << QString::fromStdString(s);
        for (const auto& s : ex.hints) hintsL << QString::fromStdString(s);
        m[QStringLiteral("okItems")] = okL;
        m[QStringLiteral("missingItems")] = missL;
        m[QStringLiteral("hints")] = hintsL;
        out.append(m);
    }
    return out;
}

QVariantList MobileController::quizQuestions() const
{
    QVariantList out;
    for (const auto& q : merise::learn::builtinQuiz()) {
        QVariantMap m;
        m[QStringLiteral("prompt")] = QString::fromStdString(q.prompt);
        QStringList ch;
        for (const auto& c : q.choices) ch << QString::fromStdString(c);
        m[QStringLiteral("choices")] = ch;
        m[QStringLiteral("correctIndex")] = q.correctIndex;
        m[QStringLiteral("explanation")] = QString::fromStdString(q.explanation);
        out.append(m);
    }
    return out;
}

QVariantList MobileController::glossary() const
{
    QVariantList out;
    for (const auto& g : merise::learn::builtinGlossary()) {
        QVariantMap m;
        m[QStringLiteral("term")] = QString::fromStdString(g.term);
        m[QStringLiteral("category")] = QString::fromStdString(g.category);
        m[QStringLiteral("definition")] = QString::fromStdString(g.definition);
        out.append(m);
    }
    return out;
}

// ---------------------------------------------------------------- File I/O & Exports
QString MobileController::urlToPath(const QUrl& url) const
{
    if (url.isLocalFile()) return url.toLocalFile();
    return url.toString();
}

bool MobileController::openMeriseFile(const QUrl& url)
{
    const QString path = urlToPath(url);
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        setStatus(QStringLiteral("Impossible d'ouvrir le fichier."));
        return false;
    }
    QJsonParseError err;
    const auto jdoc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !jdoc.isObject()) {
        setStatus(QStringLiteral("Fichier .merise invalide."));
        return false;
    }
    pushUndoSnapshot();
    documentFromJson(m_doc, jdoc.object());
    m_currentFileName = QFileInfo(path).fileName();
    clearSelection();
    recomputeBounds();
    refreshTools();
    emit documentChanged();
    emit fileChanged();
    emit requestCenterCanvas();
    setStatus(QStringLiteral("Ouvert : %1").arg(m_currentFileName));
    return true;
}

bool MobileController::saveMeriseFile(const QUrl& url)
{
    const QString path = urlToPath(url);
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        setStatus(QStringLiteral("Échec de la sauvegarde."));
        return false;
    }
    f.write(QJsonDocument(documentToJson(m_doc)).toJson(QJsonDocument::Indented));
    m_currentFileName = QFileInfo(path).fileName();
    emit fileChanged();
    setStatus(QStringLiteral("Enregistré : %1").arg(m_currentFileName));
    return true;
}

bool MobileController::exportPng(const QUrl& url)
{
    const QString path = urlToPath(url);
    const bool ok = exportDocumentToPng(m_doc, m_pageFormat, m_landscape, path);
    setStatus(ok ? QStringLiteral("PNG exporté : %1").arg(path) : QStringLiteral("Échec export PNG."));
    return ok;
}

bool MobileController::exportSvg(const QUrl& url)
{
    const QString path = urlToPath(url);
    const bool ok = exportDocumentToSvg(m_doc, m_pageFormat, m_landscape, path);
    setStatus(ok ? QStringLiteral("SVG exporté : %1").arg(path) : QStringLiteral("Échec export SVG."));
    return ok;
}

bool MobileController::exportPdf(const QUrl& url, bool multiPage)
{
    const QString path = urlToPath(url);
    const bool ok = exportDocumentToPdf(m_doc, m_pageFormat, m_landscape,
                                        multiPage ? PdfExportMode::MultiPage : PdfExportMode::FitOnePage,
                                        path);
    setStatus(ok ? QStringLiteral("PDF exporté (%1) : %2")
                       .arg(multiPage ? QStringLiteral("multi-pages") : QStringLiteral("1 page"), path)
                 : QStringLiteral("Échec export PDF."));
    return ok;
}

bool MobileController::exportSql(const QUrl& url)
{
    const QString path = urlToPath(url);
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        setStatus(QStringLiteral("Échec export SQL."));
        return false;
    }
    f.write(m_sqlText.toUtf8());
    setStatus(QStringLiteral("SQL exporté : %1").arg(path));
    return true;
}

QString MobileController::quickExportPath(const QString& baseName, const QString& ext) const
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (dir.isEmpty()) dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (dir.isEmpty()) dir = QDir::tempPath();
    QDir().mkpath(dir);
    return dir + QLatin1Char('/') + safeIdent(baseName) + QLatin1Char('.') + ext;
}

bool MobileController::quickExportPng()
{
    const QString p = quickExportPath(QFileInfo(m_currentFileName).completeBaseName(), QStringLiteral("png"));
    return exportPng(QUrl::fromLocalFile(p));
}

bool MobileController::quickExportSvg()
{
    const QString p = quickExportPath(QFileInfo(m_currentFileName).completeBaseName(), QStringLiteral("svg"));
    return exportSvg(QUrl::fromLocalFile(p));
}

bool MobileController::quickExportPdf(bool multiPage)
{
    const QString base = QFileInfo(m_currentFileName).completeBaseName()
        + (multiPage ? QStringLiteral("_multipage") : QStringLiteral("_1page"));
    return exportPdf(QUrl::fromLocalFile(quickExportPath(base, QStringLiteral("pdf"))), multiPage);
}

bool MobileController::quickExportMerise()
{
    const QString p = quickExportPath(QFileInfo(m_currentFileName).completeBaseName(), QStringLiteral("merise"));
    return saveMeriseFile(QUrl::fromLocalFile(p));
}

bool MobileController::quickExportSql()
{
    const QString p = quickExportPath(QFileInfo(m_currentFileName).completeBaseName(), QStringLiteral("sql"));
    return exportSql(QUrl::fromLocalFile(p));
}
