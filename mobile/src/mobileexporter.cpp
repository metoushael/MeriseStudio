#include "mobileexporter.h"
#include "mobileengine.h"

#include <QFont>
#include <QHash>
#include <QImage>
#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPainterPath>
#include <QPdfWriter>
#include <QPen>
#include <QPolygonF>
#include <QSvgGenerator>
#include <cmath>

namespace merise_mobile {

static QPageSize qtPageSize(PageFormat fmt)
{
    switch (fmt) {
    case PageFormat::A4:     return QPageSize(QPageSize::A4);
    case PageFormat::A3:     return QPageSize(QPageSize::A3);
    case PageFormat::Letter: return QPageSize(QPageSize::Letter);
    case PageFormat::Legal:  return QPageSize(QPageSize::Legal);
    }
    return QPageSize(QPageSize::A4);
}

static QPointF borderPoint(const ShapeData& s, const QPointF& towards)
{
    const QPointF c(s.x, s.y);
    const qreal dx = towards.x() - c.x();
    const qreal dy = towards.y() - c.y();
    if (std::abs(dx) < 0.001 && std::abs(dy) < 0.001) return c;
    const qreal hw = qMax<qreal>(1.0, s.w / 2.0);
    const qreal hh = qMax<qreal>(1.0, s.h / 2.0);
    if (s.kind == Kind::Association || s.kind == Kind::Ellipse || s.kind == Kind::CIF) {
        const qreal t = 1.0 / std::sqrt((dx * dx) / (hw * hw) + (dy * dy) / (hh * hh));
        return QPointF(c.x() + dx * t, c.y() + dy * t);
    }
    const qreal tx = std::abs(dx) > 0.001 ? hw / std::abs(dx) : 1e9;
    const qreal ty = std::abs(dy) > 0.001 ? hh / std::abs(dy) : 1e9;
    const qreal t = qMin(tx, ty);
    return QPointF(c.x() + dx * t, c.y() + dy * t);
}

static void drawLink(QPainter& p, const DocumentData& doc, const LinkData& l, int pairIdx, int pairTotal)
{
    const ShapeData* a = doc.findShape(l.aUid);
    const ShapeData* b = doc.findShape(l.bUid);
    if (!a || !b) return;

    const QPointF ca(a->x, a->y);
    const QPointF cb(b->x, b->y);
    QPointF dir = cb - ca;
    const qreal len = std::hypot(dir.x(), dir.y());
    QPointF norm(0, -1);
    if (len > 0.001) {
        dir /= len;
        norm = QPointF(-dir.y(), dir.x());
    }

    const qreal curveOffset = (pairTotal > 1)
        ? (pairIdx - (pairTotal - 1) / 2.0) * 46.0
        : 0.0;
    const QPointF ctrl = (ca + cb) * 0.5 + norm * curveOffset;

    const QPointF p1 = borderPoint(*a, pairTotal > 1 ? ctrl : cb);
    const QPointF p2 = borderPoint(*b, pairTotal > 1 ? ctrl : ca);

    QPen pen(QColor("#1E293B"), 1.6);
    if (l.style == LinkStyle::Dashed || l.style == LinkStyle::Cif) pen.setStyle(Qt::DashLine);
    if (l.style == LinkStyle::Inheritance) pen.setColor(QColor("#4338CA"));
    if (l.relative) pen.setWidthF(2.2);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    if (pairTotal > 1) {
        QPainterPath path;
        path.moveTo(p1);
        path.quadTo(ctrl, p2);
        p.drawPath(path);
    } else {
        p.drawLine(p1, p2);
    }

    if (l.arrow || l.style == LinkStyle::Arrow || l.style == LinkStyle::Inheritance) {
        QPointF tipDir = p2 - (pairTotal > 1 ? ctrl : p1);
        const qreal tlen = std::hypot(tipDir.x(), tipDir.y());
        if (tlen > 0.001) {
            tipDir /= tlen;
            const QPointF perp(-tipDir.y(), tipDir.x());
            QPolygonF head;
            head << p2 << (p2 - tipDir * 10.0 + perp * 5.0) << (p2 - tipDir * 10.0 - perp * 5.0);
            p.setBrush(l.style == LinkStyle::Inheritance ? QColor("#FFFFFF") : pen.color());
            p.drawPolygon(head);
        }
    }

    QFont f;
    f.setPixelSize(11);
    f.setBold(true);
    p.setFont(f);

    auto drawBadge = [&](const QPointF& anchor, const QPointF& other, const QString& txt) {
        if (txt.trimmed().isEmpty()) return;
        QPointF v = other - anchor;
        const qreal d = std::hypot(v.x(), v.y());
        if (d < 0.001) return;
        v /= d;
        const QPointF pos = anchor + v * 22.0 + norm * (pairTotal > 1 ? (curveOffset >= 0 ? 10.0 : -10.0) : -8.0);
        const QString display = l.relative ? QStringLiteral("(") + txt + QStringLiteral(")") : txt;
        p.setPen(QColor("#0F172A"));
        p.drawText(QRectF(pos.x() - 28, pos.y() - 9, 56, 18), Qt::AlignCenter, display);
    };

    drawBadge(p1, pairTotal > 1 ? ctrl : p2, l.la);
    drawBadge(p2, pairTotal > 1 ? ctrl : p1, l.lb);

    if (!l.role.trimmed().isEmpty()) {
        const QPointF mid = pairTotal > 1 ? (0.25 * p1 + 0.5 * ctrl + 0.25 * p2) : (p1 + p2) * 0.5;
        QFont rf;
        rf.setPixelSize(10);
        rf.setItalic(true);
        p.setFont(rf);
        p.setPen(QColor("#475569"));
        p.drawText(QRectF(mid.x() - 50, mid.y() + 4, 100, 16), Qt::AlignCenter, l.role);
    }
}

static void drawShape(QPainter& p, const ShapeData& s)
{
    const QRectF r = s.sceneBody();
    const QStringList lines = s.text.split('\n');
    const QString title = lines.isEmpty() ? QString() : lines.first();

    QFont titleFont;
    titleFont.setPixelSize(12);
    titleFont.setBold(true);
    QFont bodyFont;
    bodyFont.setPixelSize(11);

    p.setRenderHint(QPainter::Antialiasing, true);

    if (s.kind == Kind::Entity || s.kind == Kind::Table) {
        const QColor fill("#FFFFFF");
        const QColor hdr = (s.kind == Kind::Entity) ? QColor("#EFF6FF") : QColor("#ECFDF5");
        const QColor border = (s.kind == Kind::Entity) ? QColor("#2563EB") : QColor("#059669");

        p.setPen(QPen(border, 1.8));
        p.setBrush(fill);
        p.drawRoundedRect(r, 6, 6);

        const QRectF hdrRect(r.left(), r.top(), r.width(), 30);
        QPainterPath clipPath;
        clipPath.addRoundedRect(r, 6, 6);
        p.save();
        p.setClipPath(clipPath);
        p.fillRect(hdrRect, hdr);
        p.restore();
        p.drawLine(QPointF(r.left(), r.top() + 30), QPointF(r.right(), r.top() + 30));

        p.setPen(QColor("#0F172A"));
        p.setFont(titleFont);
        p.drawText(hdrRect.adjusted(6, 0, -6, 0), Qt::AlignCenter, title);

        p.setFont(bodyFont);
        qreal y = r.top() + 38;
        for (int i = 1; i < lines.size(); ++i) {
            const QString ln = lines[i].trimmed();
            if (ln.isEmpty()) continue;
            const bool isPk = ln.startsWith('#');
            QFont lf = bodyFont;
            if (isPk) lf.setUnderline(true);
            p.setFont(lf);
            p.setPen(isPk ? QColor("#1D4ED8") : QColor("#1E293B"));
            p.drawText(QRectF(r.left() + 10, y, r.width() - 20, 18), Qt::AlignLeft | Qt::AlignVCenter, ln);
            y += 19;
        }
    } else if (s.kind == Kind::Association) {
        p.setPen(QPen(QColor("#7C3AED"), 1.8));
        p.setBrush(QColor("#F5F3FF"));
        p.drawEllipse(r);
        p.setPen(QColor("#4C1D95"));
        p.setFont(titleFont);
        p.drawText(r.adjusted(8, 0, -8, 0), Qt::AlignCenter | Qt::TextWordWrap, s.text);
    } else if (s.kind == Kind::Inheritance) {
        QPolygonF tri;
        tri << QPointF(r.center().x(), r.top())
            << QPointF(r.right(), r.bottom())
            << QPointF(r.left(), r.bottom());
        p.setPen(QPen(QColor("#4338CA"), 1.8));
        p.setBrush(QColor("#EEF2FF"));
        p.drawPolygon(tri);
        p.setFont(titleFont);
        p.setPen(QColor("#312E81"));
        p.drawText(r.adjusted(0, 12, 0, 0), Qt::AlignCenter, s.title());
    } else if (s.kind == Kind::CIF) {
        p.setPen(QPen(QColor("#0F766E"), 1.6));
        p.setBrush(QColor("#F0FDFA"));
        p.drawEllipse(r);
        p.setFont(titleFont);
        p.setPen(QColor("#115E59"));
        p.drawText(r, Qt::AlignCenter, QStringLiteral("CIF"));
    } else if (s.kind == Kind::Constraint) {
        p.setPen(QPen(QColor("#B45309"), 1.6));
        p.setBrush(QColor("#FFFBEB"));
        p.drawEllipse(r);
        p.setFont(titleFont);
        p.setPen(QColor("#92400E"));
        p.drawText(r, Qt::AlignCenter, s.constraintCode.isEmpty() ? s.title() : s.constraintCode);
    } else if (s.kind == Kind::Text) {
        p.setPen(QColor("#334155"));
        p.setFont(bodyFont);
        p.drawText(r.adjusted(4, 2, -4, -2), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap, s.text);
    } else {
        p.setPen(QPen(QColor("#475569"), 1.5));
        p.setBrush(QColor("#F8FAFC"));
        if (s.kind == Kind::Ellipse) p.drawEllipse(r);
        else p.drawRoundedRect(r, 8, 8);
        p.setPen(QColor("#0F172A"));
        p.setFont(titleFont);
        p.drawText(r.adjusted(6, 4, -6, -4), Qt::AlignCenter | Qt::TextWordWrap, s.text);
    }
}

static void renderSceneRect(QPainter& p, const DocumentData& doc, const QRectF& sourceRect, const QRectF& targetRect)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);
    p.fillRect(targetRect, Qt::white);

    if (sourceRect.isEmpty() || targetRect.isEmpty()) {
        p.restore();
        return;
    }

    const qreal sx = targetRect.width() / sourceRect.width();
    const qreal sy = targetRect.height() / sourceRect.height();
    const qreal scale = qMin(sx, sy);
    const qreal ox = targetRect.left() + (targetRect.width() - sourceRect.width() * scale) * 0.5;
    const qreal oy = targetRect.top() + (targetRect.height() - sourceRect.height() * scale) * 0.5;

    p.translate(ox, oy);
    p.scale(scale, scale);
    p.translate(-sourceRect.left(), -sourceRect.top());

    // Pair multiplicity for parallel/reflexive links
    QHash<QString, int> pairTotals;
    QHash<QString, int> pairSeen;
    auto pairKey = [](int a, int b) {
        return QStringLiteral("%1_%2").arg(qMin(a, b)).arg(qMax(a, b));
    };
    for (const auto& l : doc.links) pairTotals[pairKey(l.aUid, l.bUid)] += 1;
    for (const auto& l : doc.links) {
        const QString k = pairKey(l.aUid, l.bUid);
        const int idx = pairSeen[k]++;
        drawLink(p, doc, l, idx, pairTotals[k]);
    }
    for (const auto& s : doc.shapes) {
        drawShape(p, s);
    }
    p.restore();
}

bool exportDocumentToPng(const DocumentData& doc, PageFormat fmt, bool landscape, const QString& path)
{
    if (doc.shapes.isEmpty()) return false;
    const QRectF r = contentBounds(doc, fmt, landscape, 24.0);
    const QSize imgSize(qMax(1, int(std::ceil(r.width() * 2.0))),
                        qMax(1, int(std::ceil(r.height() * 2.0))));
    QImage img(imgSize, QImage::Format_ARGB32);
    img.fill(Qt::white);
    {
        QPainter pt(&img);
        renderSceneRect(pt, doc, r, QRectF(0, 0, imgSize.width(), imgSize.height()));
    }
    return img.save(path, "PNG");
}

bool exportDocumentToSvg(const DocumentData& doc, PageFormat fmt, bool landscape, const QString& path)
{
    if (doc.shapes.isEmpty()) return false;
    const QRectF r = contentBounds(doc, fmt, landscape, 24.0);
    QSvgGenerator gen;
    gen.setFileName(path);
    const QSize sz(qMax(1, int(std::ceil(r.width()))),
                   qMax(1, int(std::ceil(r.height()))));
    gen.setSize(sz);
    gen.setViewBox(QRect(0, 0, sz.width(), sz.height()));
    gen.setTitle(QStringLiteral("Schéma Merise"));
    gen.setDescription(QStringLiteral("Exporté depuis Merise Studio Mobile"));
    {
        QPainter pt(&gen);
        renderSceneRect(pt, doc, r, QRectF(0, 0, sz.width(), sz.height()));
    }
    return true;
}

bool exportDocumentToPdf(const DocumentData& doc, PageFormat fmt, bool landscape, PdfExportMode mode, const QString& path)
{
    if (doc.shapes.isEmpty()) return false;
    const QRectF r = contentBounds(doc, fmt, landscape, 24.0);

    QPdfWriter writer(path);
    QPageLayout layout(qtPageSize(fmt),
                       landscape ? QPageLayout::Landscape : QPageLayout::Portrait,
                       QMarginsF(8, 8, 8, 8),
                       QPageLayout::Millimeter);
    writer.setPageLayout(layout);
    writer.setResolution(300);
    writer.setTitle(QStringLiteral("Schéma Merise"));
    writer.setCreator(QStringLiteral("Merise Studio Mobile"));

    QPainter pt(&writer);
    if (!pt.isActive()) return false;
    const QRectF target(0, 0, writer.width(), writer.height());

    if (mode == PdfExportMode::MultiPage) {
        QRectF gridRect;
        const auto dims = pageGridDimensions(doc, fmt, landscape, &gridRect);
        const QRectF base = pageRect(fmt, landscape);
        const qreal pw = base.width();
        const qreal ph = base.height();
        bool first = true;
        for (int row = 0; row < dims.second; ++row) {
            for (int col = 0; col < dims.first; ++col) {
                if (!first) writer.newPage();
                first = false;
                const QRectF tile(gridRect.left() + col * pw,
                                  gridRect.top() + row * ph,
                                  pw, ph);
                renderSceneRect(pt, doc, tile, target);
            }
        }
    } else {
        renderSceneRect(pt, doc, r, target);
    }
    return true;
}

} // namespace merise_mobile
