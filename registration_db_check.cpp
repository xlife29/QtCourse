#include "databasemanager.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QSqlQuery>
#include <QSqlError>
#include <QTextStream>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QTextStream out(stdout);
    QString error;
    auto &dbm = DatabaseManager::instance();
    if (!dbm.connect(&error)) {
        out << "CONNECT_FAIL: " << error << Qt::endl;
        return 1;
    }

    const QString username = "codex_verify_" + QString::number(QDateTime::currentMSecsSinceEpoch());
    const QString password = "verify_pass_123";
    if (!dbm.registerUser(username, password, &error)) {
        out << "REGISTER_FAIL: " << error << Qt::endl;
        return 2;
    }

    bool authenticated = dbm.authenticate(username, password, &error);
    QSqlQuery check(dbm.database());
    check.prepare("SELECT COUNT(*) FROM users WHERE username=? AND password=?");
    check.addBindValue(username);
    check.addBindValue(password);
    const bool selected = check.exec() && check.next() && check.value(0).toInt() == 1;

    QSqlQuery cleanup(dbm.database());
    cleanup.prepare("DELETE FROM users WHERE username=?");
    cleanup.addBindValue(username);
    const bool removed = cleanup.exec();

    if (!authenticated || !selected || !removed) {
        out << "VERIFY_FAIL: authenticated=" << authenticated
            << ", row_found=" << selected << ", cleanup=" << removed
            << ", error=" << error << Qt::endl;
        return 3;
    }
    out << "PASS: registration inserted one MySQL row, login authentication passed, and the temporary account was removed." << Qt::endl;
    return 0;
}
