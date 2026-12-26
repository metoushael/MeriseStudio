#pragma once

#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QPixmap>
#include <QTabWidget>
#include <QTextBrowser>
#include <QVBoxLayout>
#include <QtGlobal>

namespace merise {

class AboutDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AboutDialog(QWidget* parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle(tr("À propos de Merise Studio"));
        setMinimumSize(540, 420);

        auto* lay = new QVBoxLayout(this);
        lay->setSpacing(12);

        auto* logo = new QLabel;
        static QPixmap s_cachedLogo;
        if (s_cachedLogo.isNull()) {
            QPixmap raw(QStringLiteral(":/logo/merise-studio-icone.png"));
            if (!raw.isNull()) {
                s_cachedLogo = raw.scaled(72, 72, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            }
        }
        if (!s_cachedLogo.isNull()) {
            logo->setPixmap(s_cachedLogo);
        } else {
            logo->setText(QStringLiteral("<h2>Merise Studio</h2>"));
        }
        logo->setAlignment(Qt::AlignCenter);
        lay->addWidget(logo);

        auto* subtitle = new QLabel(
            tr("<div align='center'>"
               "<b>Merise Studio %1</b><br/>"
               "Logiciel libre de modélisation Merise pédagogique et professionnel<br/>"
               "<i>Créateurs : <b>Metoushela Walker</b> et <b>Digital Mind</b></i>"
               "</div>").arg(QStringLiteral("2.0.0")));
        subtitle->setTextFormat(Qt::RichText);
        subtitle->setWordWrap(true);
        lay->addWidget(subtitle);

        auto* tabs = new QTabWidget;

        auto* aboutTab = new QTextBrowser;
        aboutTab->setOpenExternalLinks(true);
        aboutTab->setHtml(tr(
            "<p><b>Merise Studio</b> est conçu pour permettre aux étudiants, enseignants et "
            "concepteurs de modéliser leurs systèmes d'information (MCD, MLD, MPD, MCT, MOT) "
            "sans dépendre d'une licence commerciale telle que Microsoft Visio.</p>"
            "<p><b>Équipe et auteurs :</b></p>"
            "<ul>"
            "<li><b>Metoushela Walker</b> — Conception & Développement</li>"
            "<li><b>Digital Mind</b> — Édition & Direction produit</li>"
            "</ul>"
            "<p><b>Environnement technique :</b> C++17 · Qt %1 · CMake</p>"
            "<p><b>Plateformes :</b> Windows (Inno Setup), macOS universel (Intel & Apple Silicon), Linux (AppImage).</p>")
            .arg(QString::fromLatin1(qVersion())));
        tabs->addTab(aboutTab, tr("Présentation"));

        auto* creditsTab = new QTextBrowser;
        creditsTab->setOpenExternalLinks(true);
        creditsTab->setHtml(tr(
            "<p><b>Études comparatives et sources d'inspiration (sans copie de code propriétaire ou incompatible) :</b></p>"
            "<ul>"
            "<li><b>Mocodo</b> (licence MIT) — approche texte ↔ MCD et réarrangement pédagogique.</li>"
            "<li><b>AnalyseSI</b> (licence GNU GPL) — flux MCD → MLD → SQL hors-ligne (inspiration conceptuelle uniquement).</li>"
            "<li><b>Katyusha! MCD</b> (licence GNU GPL) — support multi-SGBD et identifiants relatifs (inspiration conceptuelle uniquement).</li>"
            "<li><b>JMerise</b> (logiciel propriétaire) — référence Merise 2 : héritage, réflexives, identifiants relatifs (inspiration fonctionnelle uniquement).</li>"
            "<li><b>drawDB</b> (licence AGPL-3.0) — ergonomie moderne SQL ↔ schéma (inspiration UI/UX uniquement).</li>"
            "<li><b>draw.io / diagrams.net</b> (Apache-2.0, restriction sur les stencils) — ergonomie bureau : règles, mini-carte, guides d'alignement (toutes les icônes de Merise Studio sont dessinées de zéro).</li>"
            "<li><b>Qt Advanced Docking System</b> (LGPL-2.1+) — étudié ; panneaux natifs <code>QDockWidget</code> retenus pour limiter les dépendances externes.</li>"
            "<li><b>Qt 6 Widgets / SVG / Test</b> (LGPL-3.0) — socle graphique multiplateforme.</li>"
            "</ul>"));
        tabs->addTab(creditsTab, tr("Sources & Licences"));

        lay->addWidget(tabs, 1);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        lay->addWidget(buttons);
    }
};

} // namespace merise
