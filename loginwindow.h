#pragma once
#include <QWidget>
#include "ui_loginwindow.h"

class LoginWindow : public QWidget
{
    Q_OBJECT
public:
    explicit LoginWindow(QWidget *parent = nullptr);
    QString username() const;
signals:
    void loggedIn(const QString &user);
private:
    Ui::LoginWindow ui;
    void tryLogin();
    void registerAccount();
};

