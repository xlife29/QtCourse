QT += core gui widgets network
CONFIG += c++11
TEMPLATE = app
TARGET = chat_client

INCLUDEPATH += ../common
SOURCES += main.cpp \
           ClientWindow.cpp \
           ../common/Protocol.cpp
HEADERS += ClientWindow.h \
           ../common/Protocol.h
