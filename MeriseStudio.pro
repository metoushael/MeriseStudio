QT       += core gui widgets svg
TARGET    = MeriseStudio
TEMPLATE  = app

HEADERS  += shapes.h diagram.h mainwindow.h merise.h
SOURCES  += main.cpp mainwindow.cpp
RESOURCES += resources.qrc

msvc: QMAKE_CXXFLAGS += /utf-8
