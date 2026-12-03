QT       += core gui sql

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

TARGET = SY3
TEMPLATE = app

SOURCES += \
    loginview.cpp \
    main.cpp \
    mainwindow.cpp \
    patientdialog.cpp \
    patientview.cpp \
    sexdelegate.cpp \
    simpletablepage.cpp \
    welcomview.cpp

HEADERS += \
    loginview.h \
    mainwindow.h \
    patientdialog.h \
    patientview.h \
    sexdelegate.h \
    simpletablepage.h \
    welcomview.h

FORMS += \
    loginview.ui \
    mainwindow.ui \
    patientdialog.ui \
    patientview.ui \
    welcomview.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
