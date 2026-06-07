QT       += core gui multimedia multimediawidgets network opengl

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS PLAT_S5P6818

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0
QMAKE_CXXFLAGS += -O0
QMAKE_CFLAGS += -O0

SOURCES += \
    hal_cpp_v4l2api.cpp \
    main.cpp \
    mainwindow.cpp \
    nxp-v4l2-dev.cpp \
    nxp-v4l2.cpp \
    videoopenglwidget.cpp

contains(DEFINES, PLAT_S5P6818) {
  SOURCES += lis3dh.c
  SOURCES += lis3dhdevice.cpp
} else {
  message("None of the macros is defined.")
}

HEADERS += \
    hal_cpp_v4l2api.h \
    hal_v4l2api.h \
    mainwindow.h \
    nxp-v4l2-dev.h \
    nxp-v4l2.h \
    videoopenglwidget.h

contains(DEFINES, PLAT_S5P6818) {
  HEADERS += lis3dh.h
  HEADERS += lis3dhdevice.h
} else {
  message("None of the macros is defined.")
}

INCLUDEPATH += $$PWD/include

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    pic.qrc
LIBS += -L$$PWD/libion/ -lion