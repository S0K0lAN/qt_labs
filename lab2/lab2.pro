QT       += core gui widgets

CONFIG   += c++17

TARGET = lab2
TEMPLATE = app

SOURCES += \
    src/main.cpp \
    src/mainwindow.cpp \
    src/imageview.cpp \
    src/histogramwidget.cpp \
    src/curveeditor.cpp

HEADERS += \
    src/mainwindow.h \
    src/imageview.h \
    src/histogramwidget.h \
    src/curveeditor.h
