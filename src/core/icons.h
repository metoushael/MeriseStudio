#pragma once

#include <QColor>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QPolygonF>
#include <QString>

namespace merise::icons {

enum class Id {
    New, Open, Save, SaveAs, Export, ExportPng, ExportPdf, ExportSvg,
    Undo, Redo, Cut, Copy, Paste, Duplicate, Delete, SelectAll,
    Group, Ungroup, Lock, Unlock,
    Pointer, Connect, ConnectArrow,
    AlignLeft, AlignRight, AlignTop, AlignBottom, AlignCenterH, AlignCenterV,
    DistributeH, DistributeV, MatchWidth, MatchHeight,
    BringFront, SendBack,
    ZoomIn, ZoomOut, ZoomReset, ZoomFit,
    Grid, Snap, Rulers, Minimap, Guides,
    Check, Generate, Example,
    Settings, Layers, Properties, History, Help, About,
    Add, Remove, Search, Theme, Eye, EyeOff
};

inline QIcon make(Id id, const QColor& color = QColor("#27272A"), int size = 20)
{
    const int dpr = 2;
    QPixmap pm(size * dpr, size * dpr);
    pm.fill(Qt::transparent);
    pm.setDevicePixelRatio(dpr);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.scale(size / 24.0, size / 24.0);

    QPen pen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    auto arrowHead = [&](QPointF tip, QPointF dir) {
        QPointF n(-dir.y(), dir.x());
        QPolygonF h;
        h << tip << tip - dir * 5.0 + n * 3.2 << tip - dir * 5.0 - n * 3.2;
        p.save();
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawPolygon(h);
        p.restore();
    };

    switch (id) {
    case Id::New:
        p.drawRoundedRect(QRectF(5, 3, 14, 18), 2, 2);
        p.drawLine(QPointF(12, 8), QPointF(12, 16));
        p.drawLine(QPointF(8, 12), QPointF(16, 12));
        break;
    case Id::Open: {
        QPainterPath path;
        path.moveTo(3, 8); path.lineTo(9, 8); path.lineTo(11, 10);
        path.lineTo(20, 10); path.lineTo(20, 19); path.lineTo(3, 19); path.closeSubpath();
        p.drawPath(path);
        break;
    }
    case Id::Save:
        p.drawRoundedRect(QRectF(4, 4, 16, 16), 2, 2);
        p.drawRect(QRectF(7, 4, 10, 6));
        p.drawRect(QRectF(7, 13, 10, 7));
        break;
    case Id::SaveAs:
        p.drawRoundedRect(QRectF(3, 4, 14, 16), 2, 2);
        p.drawRect(QRectF(6, 4, 8, 5));
        p.drawLine(QPointF(15, 19), QPointF(21, 13));
        break;
    case Id::Export:
    case Id::ExportPng:
    case Id::ExportPdf:
    case Id::ExportSvg:
        p.drawRoundedRect(QRectF(4, 13, 16, 7), 2, 2);
        p.drawLine(QPointF(12, 4), QPointF(12, 14));
        p.drawLine(QPointF(8.5, 10.5), QPointF(12, 14));
        p.drawLine(QPointF(15.5, 10.5), QPointF(12, 14));
        break;
    case Id::Undo:
        p.drawArc(QRectF(6, 8, 13, 11), 0, 180 * 16);
        p.drawLine(QPointF(6, 13), QPointF(6, 9));
        p.drawLine(QPointF(6, 13), QPointF(10, 13));
        break;
    case Id::Redo:
        p.drawArc(QRectF(5, 8, 13, 11), 0, 180 * 16);
        p.drawLine(QPointF(18, 13), QPointF(18, 9));
        p.drawLine(QPointF(18, 13), QPointF(14, 13));
        break;
    case Id::Cut:
        p.drawEllipse(QPointF(7, 17), 2.5, 2.5);
        p.drawEllipse(QPointF(17, 17), 2.5, 2.5);
        p.drawLine(QPointF(8.8, 15.2), QPointF(16.5, 5.5));
        p.drawLine(QPointF(15.2, 15.2), QPointF(7.5, 5.5));
        break;
    case Id::Copy:
        p.drawRoundedRect(QRectF(8, 8, 11, 12), 2, 2);
        p.drawRoundedRect(QRectF(5, 4, 11, 12), 2, 2);
        break;
    case Id::Paste:
        p.drawRoundedRect(QRectF(5, 5, 14, 16), 2, 2);
        p.drawRect(QRectF(9, 3, 6, 4));
        p.drawLine(QPointF(8, 12), QPointF(16, 12));
        p.drawLine(QPointF(8, 16), QPointF(14, 16));
        break;
    case Id::Duplicate:
        p.drawRoundedRect(QRectF(4, 4, 11, 11), 2, 2);
        p.drawRoundedRect(QRectF(9, 9, 11, 11), 2, 2);
        break;
    case Id::Delete:
        p.drawLine(QPointF(5, 7), QPointF(19, 7));
        p.drawLine(QPointF(9, 4), QPointF(15, 4));
        p.drawRoundedRect(QRectF(6.5, 7, 11, 13), 1.5, 1.5);
        p.drawLine(QPointF(10, 11), QPointF(10, 16));
        p.drawLine(QPointF(14, 11), QPointF(14, 16));
        break;
    case Id::SelectAll:
        p.setPen(QPen(color, 1.6, Qt::DashLine));
        p.drawRect(QRectF(4, 4, 16, 16));
        p.setPen(pen);
        p.drawRect(QRectF(8, 8, 8, 8));
        break;
    case Id::Group:
        p.setPen(QPen(color, 1.4, Qt::DashLine));
        p.drawRect(QRectF(3, 3, 18, 18));
        p.setPen(pen);
        p.drawRect(QRectF(6, 6, 7, 7));
        p.drawRect(QRectF(11, 11, 7, 7));
        break;
    case Id::Ungroup:
        p.drawRect(QRectF(4, 4, 7, 7));
        p.drawRect(QRectF(13, 13, 7, 7));
        p.drawLine(QPointF(13, 6), QPointF(18, 6));
        p.drawLine(QPointF(6, 18), QPointF(11, 18));
        break;
    case Id::Lock:
        p.drawRoundedRect(QRectF(5, 11, 14, 10), 2, 2);
        p.drawArc(QRectF(8, 4, 8, 11), 0, 180 * 16);
        break;
    case Id::Unlock:
        p.drawRoundedRect(QRectF(5, 11, 14, 10), 2, 2);
        p.drawArc(QRectF(8, 4, 8, 10), 0, 150 * 16);
        break;
    case Id::Pointer: {
        QPainterPath path;
        path.moveTo(6, 3); path.lineTo(6, 19); path.lineTo(10.5, 14.5);
        path.lineTo(15, 20); path.lineTo(17, 18.5); path.lineTo(12.5, 13);
        path.lineTo(18, 12); path.closeSubpath();
        p.setBrush(color);
        p.drawPath(path);
        break;
    }
    case Id::Connect:
        p.drawEllipse(QPointF(6, 18), 2.3, 2.3);
        p.drawEllipse(QPointF(18, 6), 2.3, 2.3);
        p.drawLine(QPointF(8, 16), QPointF(16, 8));
        break;
    case Id::ConnectArrow:
        p.drawLine(QPointF(4, 18), QPointF(19, 6));
        arrowHead(QPointF(20, 5.2), QPointF(0.78, -0.62));
        break;
    case Id::AlignLeft:
        p.drawLine(QPointF(4, 3), QPointF(4, 21));
        p.drawRect(QRectF(7, 6, 12, 4));
        p.drawRect(QRectF(7, 14, 8, 4));
        break;
    case Id::AlignRight:
        p.drawLine(QPointF(20, 3), QPointF(20, 21));
        p.drawRect(QRectF(5, 6, 12, 4));
        p.drawRect(QRectF(9, 14, 8, 4));
        break;
    case Id::AlignTop:
        p.drawLine(QPointF(3, 4), QPointF(21, 4));
        p.drawRect(QRectF(6, 7, 4, 12));
        p.drawRect(QRectF(14, 7, 4, 8));
        break;
    case Id::AlignBottom:
        p.drawLine(QPointF(3, 20), QPointF(21, 20));
        p.drawRect(QRectF(6, 5, 4, 12));
        p.drawRect(QRectF(14, 9, 4, 8));
        break;
    case Id::AlignCenterH:
        p.drawLine(QPointF(12, 3), QPointF(12, 21));
        p.drawRect(QRectF(5, 6, 14, 4));
        p.drawRect(QRectF(8, 14, 8, 4));
        break;
    case Id::AlignCenterV:
        p.drawLine(QPointF(3, 12), QPointF(21, 12));
        p.drawRect(QRectF(6, 5, 4, 14));
        p.drawRect(QRectF(14, 8, 4, 8));
        break;
    case Id::DistributeH:
        p.drawLine(QPointF(4, 4), QPointF(4, 20));
        p.drawLine(QPointF(20, 4), QPointF(20, 20));
        p.drawRect(QRectF(9.5, 7, 5, 10));
        break;
    case Id::DistributeV:
        p.drawLine(QPointF(4, 4), QPointF(20, 4));
        p.drawLine(QPointF(4, 20), QPointF(20, 20));
        p.drawRect(QRectF(7, 9.5, 10, 5));
        break;
    case Id::MatchWidth:
        p.drawRect(QRectF(5, 5, 14, 5));
        p.drawRect(QRectF(5, 14, 14, 5));
        break;
    case Id::MatchHeight:
        p.drawRect(QRectF(5, 5, 5, 14));
        p.drawRect(QRectF(14, 5, 5, 14));
        break;
    case Id::BringFront:
        p.drawRect(QRectF(4, 9, 10, 10));
        p.setBrush(color);
        p.drawRect(QRectF(10, 4, 10, 10));
        break;
    case Id::SendBack:
        p.setBrush(color);
        p.drawRect(QRectF(4, 9, 10, 10));
        p.setBrush(Qt::NoBrush);
        p.drawRect(QRectF(10, 4, 10, 10));
        break;
    case Id::ZoomIn:
        p.drawEllipse(QPointF(10.5, 10.5), 6.5, 6.5);
        p.drawLine(QPointF(15.5, 15.5), QPointF(20, 20));
        p.drawLine(QPointF(10.5, 7.5), QPointF(10.5, 13.5));
        p.drawLine(QPointF(7.5, 10.5), QPointF(13.5, 10.5));
        break;
    case Id::ZoomOut:
        p.drawEllipse(QPointF(10.5, 10.5), 6.5, 6.5);
        p.drawLine(QPointF(15.5, 15.5), QPointF(20, 20));
        p.drawLine(QPointF(7.5, 10.5), QPointF(13.5, 10.5));
        break;
    case Id::ZoomReset:
        p.drawRect(QRectF(4, 5, 16, 14));
        p.drawLine(QPointF(12, 8), QPointF(12, 16));
        p.drawLine(QPointF(8, 12), QPointF(16, 12));
        break;
    case Id::ZoomFit:
        p.drawLine(QPointF(4, 9), QPointF(4, 4)); p.drawLine(QPointF(4, 4), QPointF(9, 4));
        p.drawLine(QPointF(15, 4), QPointF(20, 4)); p.drawLine(QPointF(20, 4), QPointF(20, 9));
        p.drawLine(QPointF(20, 15), QPointF(20, 20)); p.drawLine(QPointF(20, 20), QPointF(15, 20));
        p.drawLine(QPointF(9, 20), QPointF(4, 20)); p.drawLine(QPointF(4, 20), QPointF(4, 15));
        break;
    case Id::Grid:
        p.drawRect(QRectF(4, 4, 16, 16));
        p.drawLine(QPointF(9.3, 4), QPointF(9.3, 20));
        p.drawLine(QPointF(14.7, 4), QPointF(14.7, 20));
        p.drawLine(QPointF(4, 9.3), QPointF(20, 9.3));
        p.drawLine(QPointF(4, 14.7), QPointF(20, 14.7));
        break;
    case Id::Snap:
        p.drawArc(QRectF(5, 5, 14, 16), 0, 180 * 16);
        p.drawLine(QPointF(5, 13), QPointF(5, 19));
        p.drawLine(QPointF(19, 13), QPointF(19, 19));
        break;
    case Id::Rulers:
        p.drawRect(QRectF(3, 8, 18, 8));
        p.drawLine(QPointF(7, 8), QPointF(7, 12));
        p.drawLine(QPointF(11, 8), QPointF(11, 13));
        p.drawLine(QPointF(15, 8), QPointF(15, 12));
        break;
    case Id::Minimap:
        p.drawRect(QRectF(3, 5, 18, 14));
        p.drawRect(QRectF(12, 12, 7, 5));
        break;
    case Id::Guides:
        p.setPen(QPen(color, 1.5, Qt::DashLine));
        p.drawLine(QPointF(12, 3), QPointF(12, 21));
        p.drawLine(QPointF(3, 12), QPointF(21, 12));
        break;
    case Id::Check:
        p.drawLine(QPointF(5, 13), QPointF(10, 18));
        p.drawLine(QPointF(10, 18), QPointF(19, 7));
        break;
    case Id::Generate:
        p.drawPolygon(QPolygonF() << QPointF(13, 3) << QPointF(6, 13) << QPointF(12, 13)
                                  << QPointF(11, 21) << QPointF(18, 11) << QPointF(12, 11));
        break;
    case Id::Example:
        p.drawRoundedRect(QRectF(4, 4, 16, 16), 2, 2);
        p.drawLine(QPointF(8, 9), QPointF(16, 9));
        p.drawLine(QPointF(8, 13), QPointF(16, 13));
        p.drawLine(QPointF(8, 17), QPointF(13, 17));
        break;
    case Id::Settings:
        p.drawEllipse(QPointF(12, 12), 3.5, 3.5);
        p.drawEllipse(QPointF(12, 12), 7.5, 7.5);
        for (int i = 0; i < 4; ++i) {
            p.save();
            p.translate(12, 12);
            p.rotate(i * 45);
            p.drawLine(QPointF(0, -10), QPointF(0, -7.5));
            p.drawLine(QPointF(0, 7.5), QPointF(0, 10));
            p.restore();
        }
        break;
    case Id::Layers:
        p.drawPolygon(QPolygonF() << QPointF(12, 4) << QPointF(20, 8.5) << QPointF(12, 13) << QPointF(4, 8.5));
        p.drawLine(QPointF(4, 12.5), QPointF(12, 17)); p.drawLine(QPointF(12, 17), QPointF(20, 12.5));
        p.drawLine(QPointF(4, 16), QPointF(12, 20.5)); p.drawLine(QPointF(12, 20.5), QPointF(20, 16));
        break;
    case Id::Properties:
        p.drawLine(QPointF(4, 7), QPointF(20, 7));
        p.drawLine(QPointF(4, 12), QPointF(20, 12));
        p.drawLine(QPointF(4, 17), QPointF(20, 17));
        p.setBrush(color);
        p.drawEllipse(QPointF(9, 7), 2, 2);
        p.drawEllipse(QPointF(15, 12), 2, 2);
        p.drawEllipse(QPointF(11, 17), 2, 2);
        break;
    case Id::History:
        p.drawArc(QRectF(4, 4, 16, 16), 30 * 16, 300 * 16);
        p.drawLine(QPointF(12, 8), QPointF(12, 12.5));
        p.drawLine(QPointF(12, 12.5), QPointF(15.5, 14.5));
        break;
    case Id::Help:
        p.drawEllipse(QPointF(12, 12), 8.5, 8.5);
        p.drawArc(QRectF(9.5, 7, 5, 4.5), 0, 220 * 16);
        p.drawLine(QPointF(12, 11.5), QPointF(12, 13.5));
        p.drawPoint(QPointF(12, 17));
        break;
    case Id::About:
        p.drawEllipse(QPointF(12, 12), 8.5, 8.5);
        p.drawLine(QPointF(12, 11), QPointF(12, 16.5));
        p.drawPoint(QPointF(12, 7.5));
        break;
    case Id::Add:
        p.drawLine(QPointF(12, 5), QPointF(12, 19));
        p.drawLine(QPointF(5, 12), QPointF(19, 12));
        break;
    case Id::Remove:
        p.drawLine(QPointF(5, 12), QPointF(19, 12));
        break;
    case Id::Search:
        p.drawEllipse(QPointF(10.5, 10.5), 6, 6);
        p.drawLine(QPointF(15, 15), QPointF(20, 20));
        break;
    case Id::Theme:
        p.drawEllipse(QPointF(12, 12), 8, 8);
        p.setBrush(color);
        p.drawPie(QRectF(4, 4, 16, 16), 90 * 16, 180 * 16);
        break;
    case Id::Eye:
        p.drawArc(QRectF(3, 7, 18, 10), 0, 180 * 16);
        p.drawArc(QRectF(3, 7, 18, 10), 180 * 16, 180 * 16);
        p.drawEllipse(QPointF(12, 12), 2.5, 2.5);
        break;
    case Id::EyeOff:
        p.drawArc(QRectF(3, 7, 18, 10), 0, 180 * 16);
        p.drawArc(QRectF(3, 7, 18, 10), 180 * 16, 180 * 16);
        p.drawLine(QPointF(4, 19), QPointF(20, 5));
        break;
    }

    return QIcon(pm);
}

} // namespace merise::icons
