#pragma once
#include <QSqlTableModel>
#include "databasemanager.h"

class PatientModel : public QSqlTableModel
{
public:
    explicit PatientModel(QObject *parent = nullptr)
        : QSqlTableModel(parent, DatabaseManager::instance().database())
    {
        setTable("patients");
        setEditStrategy(OnManualSubmit);
        setSort(0, Qt::AscendingOrder);
        select();
    }
    void search(const QString &text)
    {
        if (text.trimmed().isEmpty()) {
            setFilter({});
        } else {
            QString value = text.trimmed();
            value.replace("'", "''");
            setFilter("name LIKE '%" + value + "%' OR phone LIKE '%" + value +
                      "%' OR diagnosis LIKE '%" + value + "%'");
        }
        select();
    }
};
