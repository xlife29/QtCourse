#pragma once
#include <QMainWindow>
#include <QSqlTableModel>

class QTableView;
class QLineEdit;
class QTabWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(const QString &user);
private:
    QString user;
    QTabWidget *tabs;
    QTableView *patients, *doctors, *departments, *logs;
    QSqlTableModel *pm, *dm, *depM, *logM;
    QLineEdit *search;
    void setupTable(QTableView *, QSqlTableModel *, const QStringList &);
    void addRecord();
    void editRecord();
    void deleteRecord();
    void refreshLogs();
    void recordAction(const QString &, const QString &);
};
