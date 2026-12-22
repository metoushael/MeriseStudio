#pragma once

#include "mobiletypes.h"

namespace merise_mobile {

bool exportDocumentToPng(const DocumentData& doc, PageFormat fmt, bool landscape, const QString& path);
bool exportDocumentToSvg(const DocumentData& doc, PageFormat fmt, bool landscape, const QString& path);
bool exportDocumentToPdf(const DocumentData& doc, PageFormat fmt, bool landscape, PdfExportMode mode, const QString& path);

} // namespace merise_mobile
