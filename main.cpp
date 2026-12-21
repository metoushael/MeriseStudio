#include <QApplication>
#include <QIcon>
#include "mainwindow.h"

int main(int argc, char* argv[])
{
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Merise Studio"));
    app.setStyle(QStringLiteral("Fusion"));
    app.setWindowIcon(QIcon(QStringLiteral(":/logo/merise-studio-icone.svg")));
    MainWindow w;
    w.resize(1280, 800);
    w.show();
    return app.exec();
}
