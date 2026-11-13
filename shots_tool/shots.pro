QT += core gui widgets

TARGET = shots
TEMPLATE = app
CONFIG += c++11 console

INCLUDEPATH += ..

SOURCES += \
    shots.cpp \
    ../mainwindow.cpp \
    ../codeeditor.cpp \
    ../finddialog.cpp \
    ../replacedialog.cpp

HEADERS += \
    ../mainwindow.h \
    ../codeeditor.h \
    ../finddialog.h \
    ../replacedialog.h

FORMS += ../mainwindow.ui
