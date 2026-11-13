QT += core gui widgets testlib

TARGET = tst_texteditor
TEMPLATE = app
CONFIG += c++11 testcase console

INCLUDEPATH += ..

SOURCES += \
    tst_texteditor.cpp \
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
