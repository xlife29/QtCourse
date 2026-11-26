#include "loginwindow.h"
#include "databasemanager.h"
#include <QMessageBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>

LoginWindow::LoginWindow(QWidget *parent) : QWidget(parent)
{
    ui.setupUi(this);
    connect(ui.loginButton, &QPushButton::clicked, this, &LoginWindow::tryLogin);
    connect(ui.passwordEdit, &QLineEdit::returnPressed, this, &LoginWindow::tryLogin);
    connect(ui.registerButton, &QPushButton::clicked, this, &LoginWindow::registerAccount);
}

QString LoginWindow::username() const
{
    return ui.userEdit->text().trimmed();
}

void LoginWindow::tryLogin()
{
    QString error;
    if (DatabaseManager::instance().authenticate(username(), ui.passwordEdit->text(), &error)) {
        DatabaseManager::instance().log(username(), "登录", "登录成功");
        emit loggedIn(username());
        return;
    }
    DatabaseManager::instance().log(username(), "登录失败", error.isEmpty() ? "用户名或密码错误" : error);
    QMessageBox::warning(this, "登录失败", error.isEmpty() ? "用户名或密码错误。" : error);
}

void LoginWindow::registerAccount()
{
    QDialog dialog(this);
    dialog.setWindowTitle("注册新用户");
    auto *form = new QFormLayout(&dialog);
    auto *name = new QLineEdit(&dialog);
    auto *password = new QLineEdit(&dialog);
    auto *confirm = new QLineEdit(&dialog);
    password->setEchoMode(QLineEdit::Password);
    confirm->setEchoMode(QLineEdit::Password);
    name->setPlaceholderText("3-64 个字符");
    password->setPlaceholderText("至少 6 个字符");
    form->addRow("用户名", name);
    form->addRow("密码", password);
    form->addRow("确认密码", confirm);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText("注册");
    buttons->button(QDialogButtonBox::Cancel)->setText("取消");
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const QString user = name->text().trimmed();
    if (user.size() < 3 || user.size() > 64) {
        QMessageBox::warning(this, "注册失败", "用户名长度须为 3 到 64 个字符。");
        return;
    }
    if (password->text().size() < 6) {
        QMessageBox::warning(this, "注册失败", "密码至少需要 6 个字符。");
        return;
    }
    if (password->text() != confirm->text()) {
        QMessageBox::warning(this, "注册失败", "两次输入的密码不一致。");
        return;
    }

    QString error;
    if (!DatabaseManager::instance().registerUser(user, password->text(), &error)) {
        const bool duplicate = error.contains("Duplicate", Qt::CaseInsensitive) || error.contains("1062");
        QMessageBox::warning(this, "注册失败", duplicate ? "该用户名已被使用，请换一个用户名。" : error);
        return;
    }
    DatabaseManager::instance().log(user, "注册", "新用户注册成功");
    ui.userEdit->setText(user);
    ui.passwordEdit->clear();
    QMessageBox::information(this, "注册成功", "账号已创建，请使用新账号登录。");
}
