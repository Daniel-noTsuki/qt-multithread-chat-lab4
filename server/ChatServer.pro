QT += core gui widgets network
CONFIG += c++11
TEMPLATE = app
TARGET = ChatServer

SOURCES += \
    main.cpp \
    chatserver.cpp \
    clientworker.cpp \
    serverwindow.cpp

HEADERS += \
    chatserver.h \
    clientworker.h \
    serverwindow.h

