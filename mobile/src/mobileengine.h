#pragma once

#include "mobiletypes.h"
#include "../../src/core/learning.h"

namespace merise_mobile {

QString safeIdent(QString s);
bool isSqlReservedWord(const QString& ident);
bool isValidCard(const QString& c);
QString minCard(const QString& c);
QString maxCard(const QString& c);

QJsonObject documentToJson(const DocumentData& doc);
void documentFromJson(DocumentData& doc, const QJsonObject& obj);

QRectF pageRect(PageFormat fmt, bool landscape);
QRectF contentBounds(const DocumentData& doc, PageFormat fmt, bool landscape, qreal margin = 24.0);
QPair<int, int> pageGridDimensions(const DocumentData& doc, PageFormat fmt, bool landscape, QRectF* outGridRect = nullptr);

MeriseReport checkDocument(const DocumentData& doc);
MldSqlResult generateMldAndSql(const DocumentData& doc, SqlDialect dialect = SqlDialect::MySQL);
SqlImportResult importSqlToDocument(DocumentData& doc, const QString& sqlText, bool asMcd);
void applyAutoLayout(DocumentData& doc);

merise::learn::ModelStats computeModelStats(const DocumentData& doc);

void loadSimpleExample(DocumentData& doc);
void loadCompleteExample(DocumentData& doc);

} // namespace merise_mobile
