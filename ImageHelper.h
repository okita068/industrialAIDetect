#ifndef IMAGEHELPER_H
#define IMAGEHELPER_H

#include <QObject>
#include <QDir>
#include <QFileInfoList>
#include <QStringList>
#include<QDebug>
#include<QUrl>
class ImageHelper : public QObject
{
    Q_OBJECT

public:
    explicit ImageHelper(QObject *parent = nullptr) : QObject(parent) {}

    Q_INVOKABLE QStringList getImagesFromFolder(const QString &folderPath) {
        qDebug() << "--- 接收到的原始路径字符串 ---:" << folderPath;

        // 1. 将字符串转换为 QUrl
        QUrl url(folderPath);

        // 2. 获取本地文件系统路径 (自动处理 file:/// 前缀和斜杠方向)
        QString localPath = url.toLocalFile();

        // 如果 toLocalFile() 返回空，说明可能不是标准 URL，尝试直接使用原字符串
        if (localPath.isEmpty()) {
            localPath = folderPath;
        }

        qDebug() << "--- 转换后的本地路径 ---:" << localPath;

        QDir dir(localPath);
        QStringList filters;
        filters << "*.jpg" << "*.jpeg" << "*.png" << "*.gif" << "*.bmp" << "*.webp";

        QFileInfoList fileList = dir.entryInfoList(filters, QDir::Files | QDir::NoDotAndDotDot);

        QStringList imagePaths;
        for (const QFileInfo &file : fileList) {
            qDebug()<<file.absoluteFilePath();
            imagePaths.append(file.absoluteFilePath());
        }

        return imagePaths;
    }

    Q_INVOKABLE QString transfromImagePath(const QString &imagePath){
        QUrl url(imagePath);
        return url.toLocalFile();
    }

};

#endif