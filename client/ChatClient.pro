QT += core gui widgets network
CONFIG += c++11
TEMPLATE = app
TARGET = ChatClient

SOURCES += \
    main.cpp \
    chatclient.cpp \
    clientwindow.cpp

HEADERS += \
    chatclient.h \
    clientwindow.h

