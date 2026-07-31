#ifndef DATASQL_H
#define DATASQL_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QVariantMap>
#include <QVariantList>
#include <QDateTime>
class DataSql : public QObject
{
    Q_OBJECT
public:
    explicit DataSql(QObject *parent = nullptr);
    bool linkDataBase(QString database,QString url,int post,QString username,QString password);
     Q_INVOKABLE bool loginExamine(QString username,QString password);
     Q_INVOKABLE bool myRegister(QString username,QString password);

     // 日志相关
     void createLogTable();
     Q_INVOKABLE void insertLog(int totalCount, double goodRate, double defectRate,
                                const QString &defectJson);
     Q_INVOKABLE QVariantList getAllLogs();

public slots:
     void onSimulationFinished(int totalCount, int defectCount,
                               const QString &defectJson);

signals:

private:
    QSqlDatabase db;
};

#endif // DATASQL_H
