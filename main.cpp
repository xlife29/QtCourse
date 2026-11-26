#include <QApplication>
#include <QMessageBox>
#include "databasemanager.h"
#include "loginwindow.h"
#include "mainwindow.h"
int main(int argc,char**argv){QApplication app(argc,argv);QString error;if(!DatabaseManager::instance().connect(&error)){QMessageBox::critical(nullptr,"MySQL连接失败",error);return 1;}LoginWindow login;MainWindow*main=nullptr;QObject::connect(&login,&LoginWindow::loggedIn,&login,[&](const QString&u){login.hide();main=new MainWindow(u);main->show();});login.show();int result=app.exec();delete main;return result;}
