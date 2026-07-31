#include "datasql.h"
#include <QJsonDocument>
#include <QJsonObject>

DataSql::DataSql(QObject *parent)
    : QObject{parent}
{}

bool DataSql::linkDataBase(QString database, QString url, int post, QString username, QString password)
{
    db = QSqlDatabase::addDatabase("QMYSQL");

    // 2. 设置连接信息
    db.setHostName("127.0.0.1"); // 本地主机
    db.setPort(3306);            // 默认端口
    db.setDatabaseName(database); // 你的数据库名
    db.setUserName(username);      // 用户名
    db.setPassword(password); // 密码
    QStringList drivers = QSqlDatabase::drivers();
    foreach (const QString &driver, drivers) {
        qDebug() << "\t- " << driver;
    }

    if (!drivers.contains("QMYSQL")) {
        qWarning() << "⚠️ 警告: QMYSQL 驱动未找到！请检查插件或依赖库。";
    } else {
        qDebug() << "✅ QMYSQL 驱动已就绪。";
    }

    if (!db.open()) {
        qDebug() << "MySQL 连接失败:" << db.lastError().text();
        return false;
    }
    return true;
}

bool DataSql::loginExamine(QString username, QString password)
{
    QSqlQuery sqlQuery(db);
    sqlQuery.prepare("SELECT * FROM user WHERE username=:user AND password=:password");
    sqlQuery.bindValue(":user",username);
    sqlQuery.bindValue(":password",password);
    qDebug()<<username<<password;
    if(!sqlQuery.exec()){
        qDebug()<<"数据库查询失败";
    }
    bool s = sqlQuery.next();
    qDebug() << s;
    if(s)
        return true;
    return false;
}

bool DataSql::myRegister(QString username, QString password)
{
    QSqlQuery query(db);
    query.prepare("SELECT * FROM user WHERE username = :user ");
    query.bindValue(":user",username);
    query.exec();
    if(query.next())
        return false;

    query.prepare("INSERT INTO user (username,password) VALUES(:username,:password)");
    query.bindValue(":username",username);
    query.bindValue(":password",password);
    query.exec();
    return true;
}

void DataSql::createLogTable()
{
    QSqlQuery query(db);
    QString sql = "CREATE TABLE IF NOT EXISTS detect_log ("
                  "id INT AUTO_INCREMENT PRIMARY KEY,"
                  "timestamp DATETIME NOT NULL,"
                  "total_count INT NOT NULL,"
                  "good_rate DOUBLE NOT NULL,"
                  "defect_rate DOUBLE NOT NULL,"
                  "defect_detail TEXT NOT NULL)";
    if (!query.exec(sql)) {
        qDebug() << "创建log表失败:" << query.lastError().text();
    } else {
        qDebug() << "log表已就绪";
    }
}

void DataSql::insertLog(int totalCount, double goodRate, double defectRate,
                        const QString &defectJson)
{
    QSqlQuery query(db);
    query.prepare("INSERT INTO detect_log (timestamp, total_count, good_rate, defect_rate, defect_detail) "
                  "VALUES (:timestamp, :total_count, :good_rate, :defect_rate, :defect_detail)");
    query.bindValue(":timestamp", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    query.bindValue(":total_count", totalCount);
    query.bindValue(":good_rate", goodRate);
    query.bindValue(":defect_rate", defectRate);
    query.bindValue(":defect_detail", defectJson);
    if (!query.exec()) {
        qDebug() << "插入日志失败:" << query.lastError().text();
    } else {
        qDebug() << "日志写入成功";
    }
}

QVariantList DataSql::getAllLogs()
{
    QVariantList list;
    QSqlQuery query(db);
    query.prepare("SELECT id, timestamp, total_count, good_rate, defect_rate, defect_detail FROM detect_log ORDER BY id DESC");
    if (!query.exec()) {
        qDebug() << "查询日志失败:" << query.lastError().text();
        return list;
    }
    while (query.next()) {
        QVariantMap item;
        item["id"] = query.value(0).toInt();
        item["timestamp"] = query.value(1).toString();
        item["totalCount"] = query.value(2).toInt();
        item["goodRate"] = query.value(3).toDouble();
        item["defectRate"] = query.value(4).toDouble();
        item["defectDetail"] = query.value(5).toString();
        list.append(item);
    }
    return list;
}

void DataSql::onSimulationFinished(int totalCount, int defectCount,
                                   const QString &defectJson)
{
    double goodRate = (totalCount > 0) ? (double)(totalCount - defectCount) / totalCount * 100.0 : 0.0;
    double defectRate = (totalCount > 0) ? (double)defectCount / totalCount * 100.0 : 0.0;
    insertLog(totalCount, goodRate, defectRate, defectJson);
}
