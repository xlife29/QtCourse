QT += core gui widgets network
CONFIG += c++11
TEMPLATE = app
TARGET = chat_server

INCLUDEPATH += ../common
SOURCES += main.cpp \
           MainWindow.cpp \
           ChatServer.cpp \
           ClientWorker.cpp \
           ../common/Protocol.cpp
HEADERS += MainWindow.h \
           ChatServer.h \
           ClientWorker.h \
           ../common/Protocol.h
