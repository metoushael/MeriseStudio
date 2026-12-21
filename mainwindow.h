#pragma once
#include <QMainWindow>
#include "diagram.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow();

protected:
    void closeEvent(QCloseEvent* e) override;

private:
    DiagramScene* scene;
    DiagramView* view;
    QString filePath;

    void buildPalette();
    void buildRibbon();
    bool maybeSave();
    bool save(bool saveAs);
    void open();
    void newDoc();
    void exportPng();
    void exportPdf();
    void updateTitle();
};
