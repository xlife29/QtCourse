#pragma once
#include <QSqlDatabase>
#include <QString>
class DatabaseManager {
public:
 static DatabaseManager& instance();
 bool connect(QString *error=nullptr);
 QSqlDatabase database() const { return db; }
 bool authenticate(const QString&,const QString&,QString *error=nullptr);
 bool registerUser(const QString&,const QString&,QString *error=nullptr);
 void log(const QString& user,const QString& action,const QString& detail);
private: DatabaseManager()=default; QSqlDatabase db;
};

