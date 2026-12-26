#include "settings.h"

#include <QJsonDocument>
#include <QPageSize>
#include <QRectF>
#include <QSettings>
#include <QStandardPaths>

namespace merise {

static QColor readColor(const QJsonObject& obj, const QString& key, const QColor& fallback)
{
    if (!obj.contains(key)) return fallback;
    const QColor c(obj.value(key).toString());
    return c.isValid() ? c : fallback;
}

QJsonObject ThemePalette::toJson() const
{
    QJsonObject o;
    o[QStringLiteral("id")] = id;
    o[QStringLiteral("name")] = name;
    o[QStringLiteral("isDark")] = isDark;
    o[QStringLiteral("uiBg")] = uiBg.name(QColor::HexArgb);
    o[QStringLiteral("uiPanelBg")] = uiPanelBg.name(QColor::HexArgb);
    o[QStringLiteral("uiHeaderBg")] = uiHeaderBg.name(QColor::HexArgb);
    o[QStringLiteral("uiBorder")] = uiBorder.name(QColor::HexArgb);
    o[QStringLiteral("textPrimary")] = textPrimary.name(QColor::HexArgb);
    o[QStringLiteral("textSecondary")] = textSecondary.name(QColor::HexArgb);
    o[QStringLiteral("accent")] = accent.name(QColor::HexArgb);
    o[QStringLiteral("accentText")] = accentText.name(QColor::HexArgb);
    o[QStringLiteral("selection")] = selection.name(QColor::HexArgb);
    o[QStringLiteral("hoverBg")] = hoverBg.name(QColor::HexArgb);
    o[QStringLiteral("workspaceBg")] = workspaceBg.name(QColor::HexArgb);
    o[QStringLiteral("pageBg")] = pageBg.name(QColor::HexArgb);
    o[QStringLiteral("pageBorder")] = pageBorder.name(QColor::HexArgb);
    o[QStringLiteral("gridMinor")] = gridMinor.name(QColor::HexArgb);
    o[QStringLiteral("gridMajor")] = gridMajor.name(QColor::HexArgb);
    o[QStringLiteral("rulerBg")] = rulerBg.name(QColor::HexArgb);
    o[QStringLiteral("rulerText")] = rulerText.name(QColor::HexArgb);
    o[QStringLiteral("rulerTick")] = rulerTick.name(QColor::HexArgb);
    o[QStringLiteral("guideColor")] = guideColor.name(QColor::HexArgb);
    o[QStringLiteral("handleColor")] = handleColor.name(QColor::HexArgb);
    o[QStringLiteral("shapeBorder")] = shapeBorder.name(QColor::HexArgb);
    o[QStringLiteral("shapeText")] = shapeText.name(QColor::HexArgb);
    o[QStringLiteral("entityHeader")] = entityHeader.name(QColor::HexArgb);
    o[QStringLiteral("entityFill")] = entityFill.name(QColor::HexArgb);
    o[QStringLiteral("assocHeader")] = assocHeader.name(QColor::HexArgb);
    o[QStringLiteral("assocFill")] = assocFill.name(QColor::HexArgb);
    o[QStringLiteral("tableHeader")] = tableHeader.name(QColor::HexArgb);
    o[QStringLiteral("tableFill")] = tableFill.name(QColor::HexArgb);
    o[QStringLiteral("eventFill")] = eventFill.name(QColor::HexArgb);
    o[QStringLiteral("operationHeader")] = operationHeader.name(QColor::HexArgb);
    o[QStringLiteral("operationFill")] = operationFill.name(QColor::HexArgb);
    o[QStringLiteral("actorFill")] = actorFill.name(QColor::HexArgb);
    o[QStringLiteral("decisionFill")] = decisionFill.name(QColor::HexArgb);
    o[QStringLiteral("generalFill")] = generalFill.name(QColor::HexArgb);
    o[QStringLiteral("linkColor")] = linkColor.name(QColor::HexArgb);
    o[QStringLiteral("cardColor")] = cardColor.name(QColor::HexArgb);
    o[QStringLiteral("cardBg")] = cardBg.name(QColor::HexArgb);
    return o;
}

ThemePalette ThemePalette::fromJson(const QJsonObject& obj, const ThemePalette& fallback)
{
    ThemePalette p = fallback;
    if (obj.isEmpty()) return p;
    p.id = obj.value(QStringLiteral("id")).toString(fallback.id);
    p.name = obj.value(QStringLiteral("name")).toString(fallback.name);
    p.isDark = obj.value(QStringLiteral("isDark")).toBool(fallback.isDark);
    p.uiBg = readColor(obj, QStringLiteral("uiBg"), fallback.uiBg);
    p.uiPanelBg = readColor(obj, QStringLiteral("uiPanelBg"), fallback.uiPanelBg);
    p.uiHeaderBg = readColor(obj, QStringLiteral("uiHeaderBg"), fallback.uiHeaderBg);
    p.uiBorder = readColor(obj, QStringLiteral("uiBorder"), fallback.uiBorder);
    p.textPrimary = readColor(obj, QStringLiteral("textPrimary"), fallback.textPrimary);
    p.textSecondary = readColor(obj, QStringLiteral("textSecondary"), fallback.textSecondary);
    p.accent = readColor(obj, QStringLiteral("accent"), fallback.accent);
    p.accentText = readColor(obj, QStringLiteral("accentText"), fallback.accentText);
    p.selection = readColor(obj, QStringLiteral("selection"), fallback.selection);
    p.hoverBg = readColor(obj, QStringLiteral("hoverBg"), fallback.hoverBg);
    p.workspaceBg = readColor(obj, QStringLiteral("workspaceBg"), fallback.workspaceBg);
    p.pageBg = readColor(obj, QStringLiteral("pageBg"), fallback.pageBg);
    p.pageBorder = readColor(obj, QStringLiteral("pageBorder"), fallback.pageBorder);
    p.gridMinor = readColor(obj, QStringLiteral("gridMinor"), fallback.gridMinor);
    p.gridMajor = readColor(obj, QStringLiteral("gridMajor"), fallback.gridMajor);
    p.rulerBg = readColor(obj, QStringLiteral("rulerBg"), fallback.rulerBg);
    p.rulerText = readColor(obj, QStringLiteral("rulerText"), fallback.rulerText);
    p.rulerTick = readColor(obj, QStringLiteral("rulerTick"), fallback.rulerTick);
    p.guideColor = readColor(obj, QStringLiteral("guideColor"), fallback.guideColor);
    p.handleColor = readColor(obj, QStringLiteral("handleColor"), fallback.handleColor);
    p.shapeBorder = readColor(obj, QStringLiteral("shapeBorder"), fallback.shapeBorder);
    p.shapeText = readColor(obj, QStringLiteral("shapeText"), fallback.shapeText);
    p.entityHeader = readColor(obj, QStringLiteral("entityHeader"), fallback.entityHeader);
    p.entityFill = readColor(obj, QStringLiteral("entityFill"), fallback.entityFill);
    p.assocHeader = readColor(obj, QStringLiteral("assocHeader"), fallback.assocHeader);
    p.assocFill = readColor(obj, QStringLiteral("assocFill"), fallback.assocFill);
    p.tableHeader = readColor(obj, QStringLiteral("tableHeader"), fallback.tableHeader);
    p.tableFill = readColor(obj, QStringLiteral("tableFill"), fallback.tableFill);
    p.eventFill = readColor(obj, QStringLiteral("eventFill"), fallback.eventFill);
    p.operationHeader = readColor(obj, QStringLiteral("operationHeader"), fallback.operationHeader);
    p.operationFill = readColor(obj, QStringLiteral("operationFill"), fallback.operationFill);
    p.actorFill = readColor(obj, QStringLiteral("actorFill"), fallback.actorFill);
    p.decisionFill = readColor(obj, QStringLiteral("decisionFill"), fallback.decisionFill);
    p.generalFill = readColor(obj, QStringLiteral("generalFill"), fallback.generalFill);
    p.linkColor = readColor(obj, QStringLiteral("linkColor"), fallback.linkColor);
    p.cardColor = readColor(obj, QStringLiteral("cardColor"), fallback.cardColor);
    p.cardBg = readColor(obj, QStringLiteral("cardBg"), fallback.cardBg);
    return p;
}

QList<ThemePalette> builtInThemes()
{
    ThemePalette lightNeutral;
    lightNeutral.id = QStringLiteral("light_neutral");
    lightNeutral.name = QStringLiteral("Clair neutre (Blanc)");
    lightNeutral.isDark = false;
    lightNeutral.uiBg = QColor("#FFFFFF");
    lightNeutral.uiPanelBg = QColor("#FFFFFF");
    lightNeutral.uiHeaderBg = QColor("#F3F4F6");
    lightNeutral.uiBorder = QColor("#D4D8DF");
    lightNeutral.textPrimary = QColor("#18181B");
    lightNeutral.textSecondary = QColor("#52525B");
    lightNeutral.accent = QColor("#AFAA9C");
    lightNeutral.accentText = QColor("#18181B");
    lightNeutral.selection = QColor("#18181B");
    lightNeutral.hoverBg = QColor("#E5E7EB");
    lightNeutral.workspaceBg = QColor("#ECEFF3");
    lightNeutral.pageBg = QColor("#FFFFFF");
    lightNeutral.pageBorder = QColor("#B4B8C0");
    lightNeutral.gridMinor = QColor("#ECEFF3");
    lightNeutral.gridMajor = QColor("#D4D8DF");
    lightNeutral.rulerBg = QColor("#F8F9FA");
    lightNeutral.rulerText = QColor("#52525B");
    lightNeutral.rulerTick = QColor("#A1A1AA");
    lightNeutral.guideColor = QColor("#D946EF");
    lightNeutral.handleColor = QColor("#6E6A5E");
    lightNeutral.shapeBorder = QColor("#333338");
    lightNeutral.shapeText = QColor("#18181B");
    lightNeutral.entityHeader = QColor("#E6E8EC");
    lightNeutral.entityFill = QColor("#FFFFFF");
    lightNeutral.assocHeader = QColor("#F7E4D8");
    lightNeutral.assocFill = QColor("#FFFFFF");
    lightNeutral.tableHeader = QColor("#DFECE4");
    lightNeutral.tableFill = QColor("#FFFFFF");
    lightNeutral.eventFill = QColor("#FDF1CC");
    lightNeutral.operationHeader = QColor("#EFE9D6");
    lightNeutral.operationFill = QColor("#FFFFFF");
    lightNeutral.actorFill = QColor("#EDEDEF");
    lightNeutral.decisionFill = QColor("#F4F4F6");
    lightNeutral.generalFill = QColor("#FFFFFF");
    lightNeutral.linkColor = QColor("#333338");
    lightNeutral.cardColor = QColor("#27272A");
    lightNeutral.cardBg = QColor("#FFFFFF");

    ThemePalette lightPaper;
    lightPaper.id = QStringLiteral("light_paper");
    lightPaper.name = QStringLiteral("Clair papier (Sable)");
    lightPaper.isDark = false;
    lightPaper.uiBg = QColor("#F6F3EC");
    lightPaper.uiPanelBg = QColor("#FFFDF8");
    lightPaper.uiHeaderBg = QColor("#EAE3D5");
    lightPaper.uiBorder = QColor("#D5CBB8");
    lightPaper.textPrimary = QColor("#2C241B");
    lightPaper.textSecondary = QColor("#6B5E4C");
    lightPaper.accent = QColor("#8C5A2B");
    lightPaper.accentText = QColor("#FFFFFF");
    lightPaper.selection = QColor("#A15B1F");
    lightPaper.hoverBg = QColor("#EDE6D9");
    lightPaper.workspaceBg = QColor("#DED6C8");
    lightPaper.pageBg = QColor("#FFFDF9");
    lightPaper.pageBorder = QColor("#C1B6A2");
    lightPaper.gridMinor = QColor("#F0EBE0");
    lightPaper.gridMajor = QColor("#DCD3C1");
    lightPaper.rulerBg = QColor("#EFEAE0");
    lightPaper.rulerText = QColor("#6B5E4C");
    lightPaper.rulerTick = QColor("#B0A38D");
    lightPaper.guideColor = QColor("#C2410C");
    lightPaper.handleColor = QColor("#8C5A2B");
    lightPaper.shapeBorder = QColor("#3E3224");
    lightPaper.shapeText = QColor("#2C241B");
    lightPaper.entityHeader = QColor("#EDE3D1");
    lightPaper.entityFill = QColor("#FFFDF9");
    lightPaper.assocHeader = QColor("#F5DFD1");
    lightPaper.assocFill = QColor("#FFFDF9");
    lightPaper.tableHeader = QColor("#E2EAD8");
    lightPaper.tableFill = QColor("#FFFDF9");
    lightPaper.eventFill = QColor("#FBF0C9");
    lightPaper.operationHeader = QColor("#ECE4CE");
    lightPaper.operationFill = QColor("#FFFDF9");
    lightPaper.actorFill = QColor("#EFEBE3");
    lightPaper.decisionFill = QColor("#F5F1E9");
    lightPaper.generalFill = QColor("#FFFDF9");
    lightPaper.linkColor = QColor("#4A3C2C");
    lightPaper.cardColor = QColor("#7C4A1E");
    lightPaper.cardBg = QColor("#FFFDF9");

    ThemePalette lightEmerald;
    lightEmerald.id = QStringLiteral("light_emerald");
    lightEmerald.name = QStringLiteral("Clair émeraude");
    lightEmerald.isDark = false;
    lightEmerald.uiBg = QColor("#F2F6F4");
    lightEmerald.uiPanelBg = QColor("#FFFFFF");
    lightEmerald.uiHeaderBg = QColor("#E2ECE7");
    lightEmerald.uiBorder = QColor("#C4D5CC");
    lightEmerald.textPrimary = QColor("#172821");
    lightEmerald.textSecondary = QColor("#4A6358");
    lightEmerald.accent = QColor("#1E6B52");
    lightEmerald.accentText = QColor("#FFFFFF");
    lightEmerald.selection = QColor("#155E47");
    lightEmerald.hoverBg = QColor("#DCEAE3");
    lightEmerald.workspaceBg = QColor("#D5E0DA");
    lightEmerald.pageBg = QColor("#FFFFFF");
    lightEmerald.pageBorder = QColor("#AABCB2");
    lightEmerald.gridMinor = QColor("#EBF1EE");
    lightEmerald.gridMajor = QColor("#CFDAD4");
    lightEmerald.rulerBg = QColor("#EBF1EE");
    lightEmerald.rulerText = QColor("#4A6358");
    lightEmerald.rulerTick = QColor("#8CA699");
    lightEmerald.guideColor = QColor("#B45309");
    lightEmerald.handleColor = QColor("#1E6B52");
    lightEmerald.shapeBorder = QColor("#253D34");
    lightEmerald.shapeText = QColor("#172821");
    lightEmerald.entityHeader = QColor("#DCECE5");
    lightEmerald.entityFill = QColor("#FFFFFF");
    lightEmerald.assocHeader = QColor("#FBE5D6");
    lightEmerald.assocFill = QColor("#FFFFFF");
    lightEmerald.tableHeader = QColor("#E2F0DA");
    lightEmerald.tableFill = QColor("#FFFFFF");
    lightEmerald.eventFill = QColor("#FDF3CE");
    lightEmerald.operationHeader = QColor("#EFEAD0");
    lightEmerald.operationFill = QColor("#FFFFFF");
    lightEmerald.actorFill = QColor("#EAEFED");
    lightEmerald.decisionFill = QColor("#F0F5F2");
    lightEmerald.generalFill = QColor("#FFFFFF");
    lightEmerald.linkColor = QColor("#2B443B");
    lightEmerald.cardColor = QColor("#16523E");
    lightEmerald.cardBg = QColor("#FFFFFF");

    ThemePalette darkStudio;
    darkStudio.id = QStringLiteral("dark_studio");
    darkStudio.name = QStringLiteral("Sombre studio (Charbon)");
    darkStudio.isDark = true;
    darkStudio.uiBg = QColor("#232325");
    darkStudio.uiPanelBg = QColor("#2B2B2E");
    darkStudio.uiHeaderBg = QColor("#323236");
    darkStudio.uiBorder = QColor("#414147");
    darkStudio.textPrimary = QColor("#F2F2F3");
    darkStudio.textSecondary = QColor("#A6A6AD");
    darkStudio.accent = QColor("#D97736");
    darkStudio.accentText = QColor("#1A1A1C");
    darkStudio.selection = QColor("#F59E0B");
    darkStudio.hoverBg = QColor("#3B3B40");
    darkStudio.workspaceBg = QColor("#1A1A1C");
    darkStudio.pageBg = QColor("#262629");
    darkStudio.pageBorder = QColor("#46464D");
    darkStudio.gridMinor = QColor("#2F2F34");
    darkStudio.gridMajor = QColor("#3D3D44");
    darkStudio.rulerBg = QColor("#2A2A2D");
    darkStudio.rulerText = QColor("#A6A6AD");
    darkStudio.rulerTick = QColor("#5E5E66");
    darkStudio.guideColor = QColor("#22D3EE");
    darkStudio.handleColor = QColor("#F59E0B");
    darkStudio.shapeBorder = QColor("#C8C8D0");
    darkStudio.shapeText = QColor("#F2F2F3");
    darkStudio.entityHeader = QColor("#3C3D45");
    darkStudio.entityFill = QColor("#2C2C31");
    darkStudio.assocHeader = QColor("#543A2C");
    darkStudio.assocFill = QColor("#2C2C31");
    darkStudio.tableHeader = QColor("#2E4438");
    darkStudio.tableFill = QColor("#2C2C31");
    darkStudio.eventFill = QColor("#4A4024");
    darkStudio.operationHeader = QColor("#4B432B");
    darkStudio.operationFill = QColor("#2C2C31");
    darkStudio.actorFill = QColor("#38383D");
    darkStudio.decisionFill = QColor("#34343A");
    darkStudio.generalFill = QColor("#2C2C31");
    darkStudio.linkColor = QColor("#B8B8C2");
    darkStudio.cardColor = QColor("#FBBF24");
    darkStudio.cardBg = QColor("#262629");

    ThemePalette darkMidnight;
    darkMidnight.id = QStringLiteral("dark_slate");
    darkMidnight.name = QStringLiteral("Sombre nuit (Ardoise)");
    darkMidnight.isDark = true;
    darkMidnight.uiBg = QColor("#181A1F");
    darkMidnight.uiPanelBg = QColor("#1F2329");
    darkMidnight.uiHeaderBg = QColor("#262B33");
    darkMidnight.uiBorder = QColor("#343B46");
    darkMidnight.textPrimary = QColor("#E6EAF0");
    darkMidnight.textSecondary = QColor("#94A0B2");
    darkMidnight.accent = QColor("#10B981");
    darkMidnight.accentText = QColor("#0E1412");
    darkMidnight.selection = QColor("#34D399");
    darkMidnight.hoverBg = QColor("#2E343E");
    darkMidnight.workspaceBg = QColor("#121418");
    darkMidnight.pageBg = QColor("#1C2026");
    darkMidnight.pageBorder = QColor("#3A424E");
    darkMidnight.gridMinor = QColor("#242931");
    darkMidnight.gridMajor = QColor("#313844");
    darkMidnight.rulerBg = QColor("#1E2228");
    darkMidnight.rulerText = QColor("#8D99AA");
    darkMidnight.rulerTick = QColor("#4C5666");
    darkMidnight.guideColor = QColor("#F472B6");
    darkMidnight.handleColor = QColor("#34D399");
    darkMidnight.shapeBorder = QColor("#B8C2D1");
    darkMidnight.shapeText = QColor("#E6EAF0");
    darkMidnight.entityHeader = QColor("#2A3442");
    darkMidnight.entityFill = QColor("#20252D");
    darkMidnight.assocHeader = QColor("#4A332B");
    darkMidnight.assocFill = QColor("#20252D");
    darkMidnight.tableHeader = QColor("#223F38");
    darkMidnight.tableFill = QColor("#20252D");
    darkMidnight.eventFill = QColor("#433C23");
    darkMidnight.operationHeader = QColor("#423B26");
    darkMidnight.operationFill = QColor("#20252D");
    darkMidnight.actorFill = QColor("#2D333D");
    darkMidnight.decisionFill = QColor("#282E37");
    darkMidnight.generalFill = QColor("#20252D");
    darkMidnight.linkColor = QColor("#AEB8C7");
    darkMidnight.cardColor = QColor("#6EE7B7");
    darkMidnight.cardBg = QColor("#1C2026");

    ThemePalette highContrast;
    highContrast.id = QStringLiteral("high_contrast");
    highContrast.name = QStringLiteral("Contraste élevé");
    highContrast.isDark = false;
    highContrast.uiBg = QColor("#FFFFFF");
    highContrast.uiPanelBg = QColor("#FFFFFF");
    highContrast.uiHeaderBg = QColor("#F0F0F0");
    highContrast.uiBorder = QColor("#000000");
    highContrast.textPrimary = QColor("#000000");
    highContrast.textSecondary = QColor("#222222");
    highContrast.accent = QColor("#000000");
    highContrast.accentText = QColor("#FFFFFF");
    highContrast.selection = QColor("#B91C1C");
    highContrast.hoverBg = QColor("#E5E5E5");
    highContrast.workspaceBg = QColor("#D4D4D4");
    highContrast.pageBg = QColor("#FFFFFF");
    highContrast.pageBorder = QColor("#000000");
    highContrast.gridMinor = QColor("#D8D8D8");
    highContrast.gridMajor = QColor("#9A9A9A");
    highContrast.rulerBg = QColor("#F5F5F5");
    highContrast.rulerText = QColor("#000000");
    highContrast.rulerTick = QColor("#000000");
    highContrast.guideColor = QColor("#B91C1C");
    highContrast.handleColor = QColor("#B91C1C");
    highContrast.shapeBorder = QColor("#000000");
    highContrast.shapeText = QColor("#000000");
    highContrast.entityHeader = QColor("#E5E5E5");
    highContrast.entityFill = QColor("#FFFFFF");
    highContrast.assocHeader = QColor("#FDE68A");
    highContrast.assocFill = QColor("#FFFFFF");
    highContrast.tableHeader = QColor("#D1FAE5");
    highContrast.tableFill = QColor("#FFFFFF");
    highContrast.eventFill = QColor("#FEF08A");
    highContrast.operationHeader = QColor("#E5E5E5");
    highContrast.operationFill = QColor("#FFFFFF");
    highContrast.actorFill = QColor("#E5E5E5");
    highContrast.decisionFill = QColor("#F5F5F5");
    highContrast.generalFill = QColor("#FFFFFF");
    highContrast.linkColor = QColor("#000000");
    highContrast.cardColor = QColor("#000000");
    highContrast.cardBg = QColor("#FFFFFF");

    return {lightNeutral, lightPaper, lightEmerald, darkStudio, darkMidnight, highContrast};
}

ThemePalette themeById(const QString& id)
{
    const auto list = builtInThemes();
    for (const auto& t : list) {
        if (t.id == id) return t;
    }
    return list.first();
}

QList<ShortcutDefinition> defaultShortcutDefinitions()
{
    return {
        {QStringLiteral("file.new"),         QStringLiteral("Fichier"),     QStringLiteral("Nouveau document"),       QStringLiteral("Ctrl+N")},
        {QStringLiteral("file.open"),        QStringLiteral("Fichier"),     QStringLiteral("Ouvrir…"),                QStringLiteral("Ctrl+O")},
        {QStringLiteral("file.save"),        QStringLiteral("Fichier"),     QStringLiteral("Enregistrer"),            QStringLiteral("Ctrl+S")},
        {QStringLiteral("file.save_as"),     QStringLiteral("Fichier"),     QStringLiteral("Enregistrer sous…"),      QStringLiteral("Ctrl+Shift+S")},
        {QStringLiteral("file.close_tab"),   QStringLiteral("Fichier"),     QStringLiteral("Fermer l'onglet"),        QStringLiteral("Ctrl+W")},
        {QStringLiteral("file.export_png"),  QStringLiteral("Fichier"),     QStringLiteral("Exporter en PNG…"),       QStringLiteral("Ctrl+Shift+E")},
        {QStringLiteral("file.export_pdf"),  QStringLiteral("Fichier"),     QStringLiteral("Exporter en PDF…"),       QStringLiteral("Ctrl+P")},
        {QStringLiteral("file.export_svg"),  QStringLiteral("Fichier"),     QStringLiteral("Exporter en SVG…"),       QStringLiteral("")},
        {QStringLiteral("file.settings"),    QStringLiteral("Fichier"),     QStringLiteral("Paramètres…"),            QStringLiteral("Ctrl+,")},
        {QStringLiteral("file.quit"),        QStringLiteral("Fichier"),     QStringLiteral("Quitter"),                QStringLiteral("Ctrl+Q")},

        {QStringLiteral("edit.undo"),        QStringLiteral("Édition"),     QStringLiteral("Annuler"),                QStringLiteral("Ctrl+Z")},
        {QStringLiteral("edit.redo"),        QStringLiteral("Édition"),     QStringLiteral("Rétablir"),               QStringLiteral("Ctrl+Y")},
        {QStringLiteral("edit.cut"),         QStringLiteral("Édition"),     QStringLiteral("Couper"),                 QStringLiteral("Ctrl+X")},
        {QStringLiteral("edit.copy"),        QStringLiteral("Édition"),     QStringLiteral("Copier"),                 QStringLiteral("Ctrl+C")},
        {QStringLiteral("edit.paste"),       QStringLiteral("Édition"),     QStringLiteral("Coller"),                 QStringLiteral("Ctrl+V")},
        {QStringLiteral("edit.duplicate"),   QStringLiteral("Édition"),     QStringLiteral("Dupliquer"),              QStringLiteral("Ctrl+D")},
        {QStringLiteral("edit.delete"),      QStringLiteral("Édition"),     QStringLiteral("Supprimer"),              QStringLiteral("Delete")},
        {QStringLiteral("edit.select_all"),  QStringLiteral("Édition"),     QStringLiteral("Tout sélectionner"),      QStringLiteral("Ctrl+A")},
        {QStringLiteral("edit.group"),       QStringLiteral("Édition"),     QStringLiteral("Grouper"),                QStringLiteral("Ctrl+G")},
        {QStringLiteral("edit.ungroup"),     QStringLiteral("Édition"),     QStringLiteral("Dégrouper"),              QStringLiteral("Ctrl+Shift+G")},

        {QStringLiteral("tool.pointer"),     QStringLiteral("Outils"),      QStringLiteral("Pointeur"),               QStringLiteral("V")},
        {QStringLiteral("tool.connect"),     QStringLiteral("Outils"),      QStringLiteral("Liaison"),                QStringLiteral("L")},
        {QStringLiteral("tool.connect_arr"), QStringLiteral("Outils"),      QStringLiteral("Liaison fléchée"),        QStringLiteral("Shift+L")},
        {QStringLiteral("insert.entity"),    QStringLiteral("Insertion"),   QStringLiteral("Entité"),                 QStringLiteral("E")},
        {QStringLiteral("insert.assoc"),     QStringLiteral("Insertion"),   QStringLiteral("Association"),            QStringLiteral("A")},
        {QStringLiteral("insert.table"),     QStringLiteral("Insertion"),   QStringLiteral("Table"),                  QStringLiteral("T")},
        {QStringLiteral("insert.text"),      QStringLiteral("Insertion"),   QStringLiteral("Texte"),                  QStringLiteral("X")},

        {QStringLiteral("view.zoom_in"),     QStringLiteral("Affichage"),   QStringLiteral("Zoom +"),                 QStringLiteral("Ctrl++")},
        {QStringLiteral("view.zoom_out"),    QStringLiteral("Affichage"),   QStringLiteral("Zoom -"),                 QStringLiteral("Ctrl+-")},
        {QStringLiteral("view.zoom_reset"),  QStringLiteral("Affichage"),   QStringLiteral("Zoom 100 %"),             QStringLiteral("Ctrl+0")},
        {QStringLiteral("view.zoom_fit"),    QStringLiteral("Affichage"),   QStringLiteral("Ajuster au contenu"),     QStringLiteral("Ctrl+1")},
        {QStringLiteral("view.grid"),        QStringLiteral("Affichage"),   QStringLiteral("Afficher la grille"),     QStringLiteral("Ctrl+'")},
        {QStringLiteral("view.rulers"),      QStringLiteral("Affichage"),   QStringLiteral("Afficher les règles"),    QStringLiteral("Ctrl+R")},
        {QStringLiteral("view.minimap"),     QStringLiteral("Affichage"),   QStringLiteral("Afficher la mini-carte"), QStringLiteral("Ctrl+M")},

        {QStringLiteral("layout.snap"),      QStringLiteral("Disposition"), QStringLiteral("Magnétisme de la grille"),QStringLiteral("Ctrl+Shift+;")},
        {QStringLiteral("model.check"),      QStringLiteral("Modèle"),      QStringLiteral("Vérifier le MCD"),        QStringLiteral("F5")},
        {QStringLiteral("model.generate"),   QStringLiteral("Modèle"),      QStringLiteral("Générer MLD et SQL"),     QStringLiteral("F6")},
    };
}

QMap<QString, QString> defaultShortcutsMap()
{
    QMap<QString, QString> map;
    for (const auto& def : defaultShortcutDefinitions()) {
        map.insert(def.id, def.defaultSequence);
    }
    return map;
}

QJsonObject AppSettings::toJson() const
{
    QJsonObject o;
    o[QStringLiteral("themeId")] = themeId;
    o[QStringLiteral("customPalette")] = customPalette.toJson();
    o[QStringLiteral("fontFamily")] = fontFamily;
    o[QStringLiteral("fontPixelSize")] = fontPixelSize;
    o[QStringLiteral("showGrid")] = showGrid;
    o[QStringLiteral("gridSize")] = gridSize;
    o[QStringLiteral("gridStyle")] = int(gridStyle);
    o[QStringLiteral("showPageShadow")] = showPageShadow;
    o[QStringLiteral("snapToGrid")] = snapToGrid;
    o[QStringLiteral("snapTarget")] = int(snapTarget);
    o[QStringLiteral("showSmartGuides")] = showSmartGuides;
    o[QStringLiteral("guideTolerance")] = guideTolerance;
    o[QStringLiteral("showRulers")] = showRulers;
    o[QStringLiteral("showMinimap")] = showMinimap;
    o[QStringLiteral("pageFormat")] = int(pageFormat);
    o[QStringLiteral("pageOrientation")] = int(pageOrientation);
    o[QStringLiteral("pageMarginMm")] = pageMarginMm;
    o[QStringLiteral("customPageWidthMm")] = customPageWidthMm;
    o[QStringLiteral("customPageHeightMm")] = customPageHeightMm;
    o[QStringLiteral("autoSaveEnabled")] = autoSaveEnabled;
    o[QStringLiteral("autoSaveIntervalMinutes")] = autoSaveIntervalMinutes;
    o[QStringLiteral("crashRecoveryEnabled")] = crashRecoveryEnabled;
    o[QStringLiteral("language")] = language;
    o[QStringLiteral("sqlEditorTheme")] = sqlEditorTheme;
    o[QStringLiteral("toolbarShowText")] = toolbarShowText;

    QJsonObject sc;
    for (auto it = shortcuts.constBegin(); it != shortcuts.constEnd(); ++it) {
        sc.insert(it.key(), it.value());
    }
    o[QStringLiteral("shortcuts")] = sc;
    return o;
}

AppSettings AppSettings::fromJson(const QJsonObject& obj)
{
    AppSettings s;
    s.customPalette = themeById(QStringLiteral("light_neutral"));
    s.customPalette.id = QStringLiteral("custom");
    s.customPalette.name = QStringLiteral("Personnalisé");
    s.shortcuts = defaultShortcutsMap();

    if (obj.isEmpty()) return s;

    s.themeId = obj.value(QStringLiteral("themeId")).toString(s.themeId);
    if (obj.contains(QStringLiteral("customPalette"))) {
        s.customPalette = ThemePalette::fromJson(obj.value(QStringLiteral("customPalette")).toObject(), s.customPalette);
        s.customPalette.id = QStringLiteral("custom");
        s.customPalette.name = QStringLiteral("Personnalisé");
    }
    s.fontFamily = obj.value(QStringLiteral("fontFamily")).toString(s.fontFamily);
    s.fontPixelSize = qBound(9, obj.value(QStringLiteral("fontPixelSize")).toInt(s.fontPixelSize), 28);
    s.showGrid = obj.value(QStringLiteral("showGrid")).toBool(s.showGrid);
    s.gridSize = qBound(5, obj.value(QStringLiteral("gridSize")).toInt(s.gridSize), 100);
    s.gridStyle = GridStyle(qBound(0, obj.value(QStringLiteral("gridStyle")).toInt(int(s.gridStyle)), 1));
    s.showPageShadow = obj.value(QStringLiteral("showPageShadow")).toBool(s.showPageShadow);
    s.snapToGrid = obj.value(QStringLiteral("snapToGrid")).toBool(s.snapToGrid);
    s.snapTarget = SnapTarget(qBound(0, obj.value(QStringLiteral("snapTarget")).toInt(int(s.snapTarget)), 1));
    s.showSmartGuides = obj.value(QStringLiteral("showSmartGuides")).toBool(s.showSmartGuides);
    s.guideTolerance = qBound(2, obj.value(QStringLiteral("guideTolerance")).toInt(s.guideTolerance), 24);
    s.showRulers = obj.value(QStringLiteral("showRulers")).toBool(s.showRulers);
    s.showMinimap = obj.value(QStringLiteral("showMinimap")).toBool(s.showMinimap);
    s.pageFormat = PageFormat(qBound(0, obj.value(QStringLiteral("pageFormat")).toInt(int(s.pageFormat)), 4));
    s.pageOrientation = obj.value(QStringLiteral("pageOrientation")).toInt(int(s.pageOrientation)) == int(QPageLayout::Portrait)
                        ? QPageLayout::Portrait : QPageLayout::Landscape;
    s.pageMarginMm = qBound(0.0, obj.value(QStringLiteral("pageMarginMm")).toDouble(s.pageMarginMm), 60.0);
    s.customPageWidthMm = qBound(50.0, obj.value(QStringLiteral("customPageWidthMm")).toDouble(s.customPageWidthMm), 2000.0);
    s.customPageHeightMm = qBound(50.0, obj.value(QStringLiteral("customPageHeightMm")).toDouble(s.customPageHeightMm), 2000.0);
    s.autoSaveEnabled = obj.value(QStringLiteral("autoSaveEnabled")).toBool(s.autoSaveEnabled);
    s.autoSaveIntervalMinutes = qBound(1, obj.value(QStringLiteral("autoSaveIntervalMinutes")).toInt(s.autoSaveIntervalMinutes), 60);
    s.crashRecoveryEnabled = obj.value(QStringLiteral("crashRecoveryEnabled")).toBool(s.crashRecoveryEnabled);
    s.language = obj.value(QStringLiteral("language")).toString(s.language);
    s.sqlEditorTheme = obj.value(QStringLiteral("sqlEditorTheme")).toString(s.sqlEditorTheme);
    s.toolbarShowText = obj.value(QStringLiteral("toolbarShowText")).toBool(s.toolbarShowText);

    if (obj.contains(QStringLiteral("shortcuts"))) {
        const QJsonObject sc = obj.value(QStringLiteral("shortcuts")).toObject();
        for (auto it = sc.constBegin(); it != sc.constEnd(); ++it) {
            s.shortcuts.insert(it.key(), it.value().toString());
        }
    }
    return s;
}

QPageLayout AppSettings::pageLayout() const
{
    QPageSize ps(QPageSize::A4);
    switch (pageFormat) {
    case PageFormat::A4:     ps = QPageSize(QPageSize::A4); break;
    case PageFormat::A3:     ps = QPageSize(QPageSize::A3); break;
    case PageFormat::Letter: ps = QPageSize(QPageSize::Letter); break;
    case PageFormat::Legal:  ps = QPageSize(QPageSize::Legal); break;
    case PageFormat::Custom:
        ps = QPageSize(QSizeF(customPageWidthMm, customPageHeightMm), QPageSize::Millimeter, QStringLiteral("Custom"));
        break;
    }
    return QPageLayout(ps, pageOrientation,
                       QMarginsF(pageMarginMm, pageMarginMm, pageMarginMm, pageMarginMm),
                       QPageLayout::Millimeter);
}

QSizeF AppSettings::pageSizePixels(double dpi) const
{
    const QPageLayout layout = pageLayout();
    const QSizeF mm = layout.fullRect(QPageLayout::Millimeter).size();
    return QSizeF(mm.width() * dpi / 25.4, mm.height() * dpi / 25.4);
}

QFont AppSettings::shapeFont(bool bold) const
{
    QFont f(fontFamily);
    // CRITICAL FIX (Bug 1): ALWAYS specify pixelSize so screen, PNG, SVG, and
    // high-DPI QPdfWriter produce strictly identical text-to-box proportions.
    f.setPixelSize(qMax(9, fontPixelSize));
    f.setBold(bold);
    return f;
}

QFont AppSettings::cardFont() const
{
    QFont f(fontFamily);
    f.setPixelSize(qMax(8, fontPixelSize - 2));
    f.setBold(true);
    return f;
}

SettingsManager& SettingsManager::instance()
{
    static SettingsManager mgr;
    return mgr;
}

SettingsManager::SettingsManager(QObject* parent)
    : QObject(parent)
{
    m_settings = AppSettings::fromJson(QJsonObject());
    load();
}

ThemePalette SettingsManager::activePalette() const
{
    if (m_settings.themeId == QStringLiteral("custom")) {
        return m_settings.customPalette;
    }
    return themeById(m_settings.themeId);
}

QString SettingsManager::shortcut(const QString& actionId) const
{
    return m_settings.shortcuts.value(actionId, QString());
}

void SettingsManager::apply(const AppSettings& next, bool persist)
{
    m_settings = next;
    if (persist) save();
    emit settingsChanged();
}

void SettingsManager::setTheme(const QString& themeId)
{
    m_settings.themeId = themeId;
    save();
    emit settingsChanged();
}

void SettingsManager::setShowGrid(bool on)
{
    if (m_settings.showGrid == on) return;
    m_settings.showGrid = on;
    save();
    emit settingsChanged();
}

void SettingsManager::setSnapToGrid(bool on)
{
    if (m_settings.snapToGrid == on) return;
    m_settings.snapToGrid = on;
    save();
    emit settingsChanged();
}

void SettingsManager::setShowRulers(bool on)
{
    if (m_settings.showRulers == on) return;
    m_settings.showRulers = on;
    save();
    emit settingsChanged();
}

void SettingsManager::setShowMinimap(bool on)
{
    if (m_settings.showMinimap == on) return;
    m_settings.showMinimap = on;
    save();
    emit settingsChanged();
}

void SettingsManager::setShowSmartGuides(bool on)
{
    if (m_settings.showSmartGuides == on) return;
    m_settings.showSmartGuides = on;
    save();
    emit settingsChanged();
}

void SettingsManager::load()
{
    QSettings qs(QStringLiteral("DigitalMind"), QStringLiteral("MeriseStudio"));
    const QByteArray raw = qs.value(QStringLiteral("settings/json")).toByteArray();
    if (!raw.isEmpty()) {
        QJsonParseError err;
        const QJsonDocument doc = QJsonDocument::fromJson(raw, &err);
        if (err.error == QJsonParseError::NoError && doc.isObject()) {
            m_settings = AppSettings::fromJson(doc.object());
        }
    }
}

void SettingsManager::save() const
{
    QSettings qs(QStringLiteral("DigitalMind"), QStringLiteral("MeriseStudio"));
    const QByteArray raw = QJsonDocument(m_settings.toJson()).toJson(QJsonDocument::Compact);
    qs.setValue(QStringLiteral("settings/json"), raw);
    qs.sync();
}

void SettingsManager::resetDefaults()
{
    m_settings = AppSettings::fromJson(QJsonObject());
    save();
    emit settingsChanged();
}

QStringList SettingsManager::recentFiles() const
{
    QSettings qs(QStringLiteral("DigitalMind"), QStringLiteral("MeriseStudio"));
    return qs.value(QStringLiteral("files/recent")).toStringList();
}

void SettingsManager::addRecentFile(const QString& path)
{
    if (path.isEmpty()) return;
    QStringList list = recentFiles();
    list.removeAll(path);
    list.prepend(path);
    while (list.size() > 12) list.removeLast();
    QSettings qs(QStringLiteral("DigitalMind"), QStringLiteral("MeriseStudio"));
    qs.setValue(QStringLiteral("files/recent"), list);
}

void SettingsManager::clearRecentFiles()
{
    QSettings qs(QStringLiteral("DigitalMind"), QStringLiteral("MeriseStudio"));
    qs.remove(QStringLiteral("files/recent"));
}

void SettingsManager::saveWindowState(const QByteArray& geometry, const QByteArray& state) const
{
    QSettings qs(QStringLiteral("DigitalMind"), QStringLiteral("MeriseStudio"));
    qs.setValue(QStringLiteral("window/geometry"), geometry);
    qs.setValue(QStringLiteral("window/state"), state);
}

QByteArray SettingsManager::loadWindowGeometry() const
{
    QSettings qs(QStringLiteral("DigitalMind"), QStringLiteral("MeriseStudio"));
    return qs.value(QStringLiteral("window/geometry")).toByteArray();
}

QByteArray SettingsManager::loadWindowState() const
{
    QSettings qs(QStringLiteral("DigitalMind"), QStringLiteral("MeriseStudio"));
    return qs.value(QStringLiteral("window/state")).toByteArray();
}

QPalette SettingsManager::buildPalette() const
{
    const ThemePalette p = activePalette();
    QPalette pal;

    const QColor disabledText = p.textSecondary.darker(p.isDark ? 115 : 80);
    const QColor altBase = p.isDark ? p.uiPanelBg.lighter(112) : QColor("#F8F9FA");
    const QColor midLight = p.isDark ? p.uiHeaderBg.lighter(120) : p.uiBg.darker(104);
    const QColor midColor = p.uiBorder;
    const QColor darkColor = p.isDark ? p.uiBg.darker(130) : p.uiBorder.darker(135);

    auto applyGroup = [&](QPalette::ColorGroup g, bool isDisabled) {
        const QColor txt = isDisabled ? disabledText : p.textPrimary;
        const QColor btnBg = isDisabled ? p.uiBg : p.uiHeaderBg;
        pal.setColor(g, QPalette::Window, p.uiBg);
        pal.setColor(g, QPalette::WindowText, txt);
        pal.setColor(g, QPalette::Base, p.uiPanelBg);
        pal.setColor(g, QPalette::AlternateBase, altBase);
        pal.setColor(g, QPalette::ToolTipBase, p.uiPanelBg);
        pal.setColor(g, QPalette::ToolTipText, p.textPrimary);
        pal.setColor(g, QPalette::Text, txt);
        pal.setColor(g, QPalette::PlaceholderText, p.textSecondary);
        pal.setColor(g, QPalette::Button, btnBg);
        pal.setColor(g, QPalette::ButtonText, txt);
        pal.setColor(g, QPalette::BrightText, p.accentText);
        pal.setColor(g, QPalette::Light, p.uiPanelBg);
        pal.setColor(g, QPalette::Midlight, midLight);
        pal.setColor(g, QPalette::Mid, midColor);
        pal.setColor(g, QPalette::Dark, darkColor);
        pal.setColor(g, QPalette::Shadow, QColor(0, 0, 0, p.isDark ? 160 : 60));
        pal.setColor(g, QPalette::Highlight, isDisabled ? midColor : p.accent);
        pal.setColor(g, QPalette::HighlightedText, isDisabled ? txt : p.accentText);
        pal.setColor(g, QPalette::Link, p.accent);
        pal.setColor(g, QPalette::LinkVisited, p.accent.darker(120));
    };

    applyGroup(QPalette::Active, false);
    applyGroup(QPalette::Inactive, false);
    applyGroup(QPalette::Disabled, true);
    return pal;
}

QString SettingsManager::buildStyleSheet() const
{
    const ThemePalette p = activePalette();
    QString qss = QStringLiteral(
        "QMainWindow, QDialog, QScrollArea, QStackedWidget, QSplitter, QDockWidget { background-color:%1; color:%5; }"
        "QWidget { color:%5; }"
        "QToolTip { background-color:%2; color:%5; border:1px solid %4; padding:4px 6px; }"
        "QLabel, QCheckBox, QRadioButton { background-color:transparent; color:%5; }"
        "QLabel:disabled, QCheckBox:disabled, QRadioButton:disabled { color:%6; }"
        "QScrollArea > QWidget > QWidget { background-color:%1; }"
        "QToolBox > QWidget { background-color:%2; }"
        "QFrame[frameShape=\"4\"], QFrame[frameShape=\"5\"] { color:%4; }"
        "QMenuBar { background-color:%3; border-bottom:1px solid %4; padding:2px 4px; color:%5; }"
        "QMenuBar::item { background:transparent; padding:5px 10px; border-radius:4px; color:%5; }"
        "QMenuBar::item:selected { background-color:%9; color:%5; }"
        "QMenu { background-color:%2; border:1px solid %4; padding:4px; color:%5; }"
        "QMenu::item { padding:6px 24px 6px 12px; border-radius:4px; color:%5; background:transparent; }"
        "QMenu::item:selected { background-color:%7; color:%8; }"
        "QMenu::item:disabled { color:%6; }"
        "QMenu::separator { height:1px; background-color:%4; margin:4px 8px; }"
        "QToolBar { background-color:%2; border:0; border-bottom:1px solid %4; spacing:3px; padding:4px 6px; }"
        "QToolBar::separator { background-color:%4; width:1px; margin:4px 6px; }"
        "QToolButton { padding:5px 8px; border:1px solid transparent; border-radius:4px; color:%5; background:transparent; }"
        "QToolButton:hover { background-color:%9; border-color:%4; color:%5; }"
        "QToolButton:checked, QToolButton:pressed { background-color:%7; color:%8; border-color:%7; }"
        "QToolButton:disabled { color:%6; }"
        "QDockWidget::title { background-color:%3; color:%5; padding:6px 8px; font-weight:600; border-bottom:1px solid %4; border-top:1px solid %4; }"
        "QTabWidget::pane { border:1px solid %4; background-color:%1; }"
        "QTabBar::tab { background-color:%3; color:%6; padding:6px 14px; border:1px solid %4; border-bottom:0; margin-right:2px; border-top-left-radius:4px; border-top-right-radius:4px; }"
        "QTabBar::tab:selected { background-color:%2; color:%5; font-weight:600; }"
        "QTabBar::tab:hover:!selected { background-color:%9; color:%5; }"
        "QToolBox::tab { background-color:%3; color:%5; font-weight:600; padding:6px 8px; border-radius:3px; border:1px solid %4; }"
        "QToolBox::tab:selected { background-color:%7; color:%8; border-color:%7; }"
        "QListWidget, QTreeWidget, QTableWidget, QPlainTextEdit, QTextEdit, QTextBrowser, QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QKeySequenceEdit {"
        "  background-color:%2; color:%5; border:1px solid %4; border-radius:4px; selection-background-color:%7; selection-color:%8; }"
        "QAbstractScrollArea::viewport { background-color:%2; }"
        "QComboBox QAbstractItemView { background-color:%2; color:%5; border:1px solid %4; selection-background-color:%7; selection-color:%8; }"
        "QListWidget { padding:4px; outline:0; }"
        "QListWidget::item { padding:6px 10px; margin:2px 2px; border-radius:4px; border:1px solid transparent; color:%5; }"
        "QListWidget::item:selected { background-color:%7; color:%8; border:1px solid %7; }"
        "QListWidget::item:hover:!selected { background-color:%9; color:%5; }"
        "QListWidget::item:focus { outline:0; }"
        "QTabBar::close-button { subcontrol-position:right; padding:2px; border-radius:3px; }"
        "QTabBar::close-button:hover { background-color:%9; }"
        "QHeaderView::section, QTableCornerButton::section { background-color:%3; color:%5; border:0; border-bottom:1px solid %4; border-right:1px solid %4; padding:4px 8px; font-weight:600; }"
        "QPushButton { background-color:%3; color:%5; border:1px solid %4; border-radius:4px; padding:5px 12px; }"
        "QPushButton:hover { background-color:%9; color:%5; }"
        "QPushButton:pressed { background-color:%7; color:%8; }"
        "QPushButton:disabled { background-color:%1; color:%6; border-color:%4; }"
        "QPushButton:default { background-color:%7; color:%8; border-color:%7; font-weight:600; }"
        "QGroupBox { background-color:%2; color:%5; border:1px solid %4; border-radius:6px; margin-top:12px; padding:12px 8px 8px 8px; font-weight:600; }"
        "QGroupBox::title { subcontrol-origin:margin; subcontrol-position:top left; left:10px; padding:0 4px; color:%5; background-color:%2; }"
        "QProgressBar { background-color:%3; color:%5; border:1px solid %4; border-radius:4px; text-align:center; }"
        "QProgressBar::chunk { background-color:%7; border-radius:3px; }"
        "QStatusBar { background-color:%3; color:%5; border-top:1px solid %4; }"
        "QStatusBar::item { border:0; }"
        "QScrollBar:vertical, QScrollBar:horizontal { background-color:%1; border:0; width:10px; height:10px; }"
        "QScrollBar::handle:vertical, QScrollBar::handle:horizontal { background-color:%4; border-radius:4px; min-height:24px; min-width:24px; }"
        "QScrollBar::add-line, QScrollBar::sub-line { width:0; height:0; }"
        "QSplitter::handle { background-color:%4; }"
    ).arg(p.uiBg.name(), p.uiPanelBg.name(), p.uiHeaderBg.name(), p.uiBorder.name(),
          p.textPrimary.name(), p.textSecondary.name(), p.accent.name(), p.accentText.name(),
          p.hoverBg.name());
    return qss;
}

} // namespace merise
