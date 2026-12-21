QT       += core gui widgets svg
CONFIG   += c++17
TARGET    = MeriseStudio
TEMPLATE  = app

INCLUDEPATH += .

HEADERS  += src/core/geometry.h \
            src/core/layout.h \
            src/core/sql_parser.h \
            src/core/fd.h \
            src/core/learning.h \
            src/core/icons.h \
            src/core/settings.h \
            src/core/merise.h \
            src/canvas/shapes.h \
            src/canvas/diagram.h \
            src/ui/palettewidget.h \
            src/ui/inspectorwidgets.h \
            src/ui/sqleditorwidget.h \
            src/ui/fddialog.h \
            src/ui/exercisepackage.h \
            src/ui/learndialog.h \
            src/ui/teacherdialog.h \
            src/ui/settingsdialog.h \
            src/ui/aboutdialog.h \
            src/app/mainwindow.h

SOURCES  += main.cpp \
            src/core/settings.cpp \
            src/canvas/diagram.cpp \
            src/ui/settingsdialog.cpp \
            src/app/mainwindow.cpp

RESOURCES += resources.qrc

win32: RC_FILE = packaging/merise-studio.rc
msvc: QMAKE_CXXFLAGS += /utf-8
