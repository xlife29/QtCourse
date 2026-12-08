TEMPLATE = subdirs
CONFIG += ordered
SUBDIRS += server client thread_demo

server.file = server/server.pro
client.file = client/client.pro
thread_demo.file = thread_demo/thread_demo.pro

DISTFILES += README.md docs/实验报告草稿.md tools/smoke_test.py
