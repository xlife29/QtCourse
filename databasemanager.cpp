#include "databasemanager.h"
#include <QSqlQuery>
#include <QSqlError>
DatabaseManager& DatabaseManager::instance(){static DatabaseManager x;return x;}
bool DatabaseManager::connect(QString *error)
{
    if(QSqlDatabase::contains("hospital"))
        db = QSqlDatabase::database("hospital");
    else
        db = QSqlDatabase::addDatabase("QMYSQL","hospital");

    db.setHostName("127.0.0.1");
    db.setPort(3306);
    db.setDatabaseName("hospital_db");
    db.setUserName("root");
    db.setPassword("123456");
    // ==========新增这一行，关闭SSL，核心修复==========
    db.setConnectOptions("MYSQL_OPT_SSL_MODE=SSL_MODE_DISABLED");

    if(!db.open())
    {
        if(error) *error = db.lastError().text();
        return false;
    }
    QSqlQuery q(db);
    const QStringList ddl={
        "CREATE TABLE IF NOT EXISTS users(id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,username VARCHAR(64) NOT NULL UNIQUE,password VARCHAR(255) NOT NULL) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4",
        "CREATE TABLE IF NOT EXISTS departments(id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,name VARCHAR(80) NOT NULL UNIQUE,description VARCHAR(255)) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4",
        "CREATE TABLE IF NOT EXISTS doctors(id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,name VARCHAR(80) NOT NULL,gender VARCHAR(8),phone VARCHAR(32),department_id BIGINT UNSIGNED NULL,title VARCHAR(80),FOREIGN KEY(department_id) REFERENCES departments(id) ON DELETE SET NULL) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4",
        "CREATE TABLE IF NOT EXISTS patients(id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,name VARCHAR(80) NOT NULL,gender VARCHAR(8) NOT NULL,age TINYINT UNSIGNED NOT NULL,phone VARCHAR(32),department_id BIGINT UNSIGNED NULL,doctor_id BIGINT UNSIGNED NULL,diagnosis VARCHAR(500),visit_date DATE NOT NULL,CHECK(age <= 150),FOREIGN KEY(department_id) REFERENCES departments(id) ON DELETE SET NULL,FOREIGN KEY(doctor_id) REFERENCES doctors(id) ON DELETE SET NULL) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4",
        "CREATE TABLE IF NOT EXISTS operation_logs(id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,username VARCHAR(64) NOT NULL,action VARCHAR(80) NOT NULL,detail VARCHAR(500),created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4",
        "INSERT IGNORE INTO users(username,password) VALUES('admin','admin123')",
        "INSERT IGNORE INTO departments(name,description) VALUES('内科','内科诊疗'),('外科','外科诊疗'),('儿科','儿科诊疗')"
    };
    for(const auto &sql:ddl)
    {
        if(!q.exec(sql))
        {
            if(error) *error = q.lastError().text();
            return false;
        }
    }
    return true;
}

bool DatabaseManager::authenticate(const QString&u,const QString&p,QString*error){QSqlQuery q(db);q.prepare("SELECT id FROM users WHERE username=? AND password=?");q.addBindValue(u);q.addBindValue(p);if(!q.exec()){if(error)*error=q.lastError().text();return false;}return q.next();}
bool DatabaseManager::registerUser(const QString &username,const QString &password,QString *error){QSqlQuery q(db);q.prepare("INSERT INTO users(username,password) VALUES(?,?)");q.addBindValue(username);q.addBindValue(password);if(!q.exec()){if(error)*error=q.lastError().text();return false;}return true;}
void DatabaseManager::log(const QString&u,const QString&a,const QString&d){QSqlQuery q(db);q.prepare("INSERT INTO operation_logs(username,action,detail) VALUES(?,?,?)");q.addBindValue(u);q.addBindValue(a);q.addBindValue(d);q.exec();}




