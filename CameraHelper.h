#ifndef CAMERAHELPER_H
#define CAMERAHELPER_H

#include<QObject>
#include <opencv2/opencv.hpp>
#include <QMediaDevices>
#include <QCameraDevice>
#include <QDebug>
#include <QMap>
#include <vector>
#include <string>
#include<QList>
struct CameraItem {
    int openCVIndex;      // OpenCV 使用的索引
    QString qtDeviceId;   // Qt 使用的唯一 ID
    QString name;         // 摄像头显示名称
};

class CameraHelper : public QObject{
    Q_OBJECT
public:
#if 0
    Q_INVOKABLE QList<int> getOpencvCameras(){
        opencvCameras.clear();
        for (int i = 0; i < 10; ++i) {
            cv::VideoCapture cap; // 必须加 CAP_DSHOW
            if (cap.open(i, cv::CAP_DSHOW)) {
                cv::Mat frame;
                if (cap.read(frame)) {
                    opencvCameras.append(i);
                    qDebug() << "Working OpenCV Index:" << i;
                }
                cap.release();
            }else if(cap.open(i, cv::CAP_MSMF)){
                cv::Mat frame;
                if (cap.read(frame)) {
                    opencvCameras.append(i);
                    qDebug() << "Working OpenCV Index:" << i;
                }
                cap.release();

            }
        }
        return opencvCameras;
    }
#else
    Q_INVOKABLE QList<QString> getAvailableCameras() {
        cameraList.clear();
       QList<QString> cameraNameList;
        const auto qtCameras = QMediaDevices::videoInputs();
        for(int i=0;i<qtCameras.size();i++){
            cv::VideoCapture cap(i);
            if (!cap.isOpened()) {
                continue;
            }
            CameraItem item;
            item.openCVIndex=i;
            item.qtDeviceId= qtCameras[i].id();
            item.name=qtCameras[i].description();

            cameraList.append(item);
            cameraNameList.append(qtCameras[i].description());
        }
        return cameraNameList;


    }

#endif
    Q_INVOKABLE int getOpencvID(const QString &description){
        for(int i=0;i<cameraList.size();i++){
            if(cameraList[i].name==description)
                return cameraList[i].openCVIndex;
        }
    }
    /*
    // 获取所有可用摄像头及其映射关系
    static QList<CameraItem> getAvailableCameras() {
        QList<CameraItem> cameraList;

        // 1. 获取 Qt 识别到的所有摄像头名称和 ID
        const auto qtCameras = QMediaDevices::videoInputs();

        // 2. 遍历 OpenCV 可能的索引 (通常 0-9 足够)
        for (int i = 0; i < 10; ++i) {
            cv::VideoCapture cap(i);
            if (!cap.isOpened()) {
                continue;
            }

            // 尝试读取一帧以确保持久性（可选，但推荐）
            cv::Mat testFrame;

            if (!cap.read(testFrame) || testFrame.empty()) {
                cap.release();
                continue;
            }

            CameraItem item;
            item.openCVIndex = i;

            // 3. 关键步骤：尝试匹配名称
            // 由于 OpenCV 不直接返回名称，我们采用以下策略：
            // A. 如果 Qt 列表数量和 OpenCV 找到的数量一致，按顺序匹配（最简单但不绝对可靠）
            // B. 更可靠的方式：依赖用户选择或记住上次成功的索引

            // 这里我们先简单记录索引，稍后在 UI 层做匹配
            item.name = "Camera Index " + QString::number(i);

            cameraList.append(item);
            cap.release();
        }

        // 4. 优化：将 Qt 的名称赋予给 OpenCV 索引
        // 注意：这在多摄像头情况下可能错位，但在单摄像头或固定环境下通常有效
        // 更严谨的做法是让 UI 显示 Qt 名称，但后台记录用户上次选择的 OpenCV 索引

        return cameraList;
    }
    */

    // 辅助函数：根据 Qt 设备描述查找最可能的 OpenCV 索引
    // 这是一个启发式方法，因为两者没有直接关联
    static int findOpenCVIndexByDescription(const QString &description) {
        const auto qtCameras = QMediaDevices::videoInputs();
        int qtIndex = -1;

        // 找到该描述在 Qt 列表中的位置
        for (int i = 0; i < qtCameras.size(); ++i) {
            if (qtCameras[i].description().contains(description, Qt::CaseInsensitive)) {
                qtIndex = i;
                break;
            }
        }

        if (qtIndex == -1) return -1;

        // 假设 OpenCV 的索引顺序与 Qt 的设备列表顺序大致相同
        // 验证该索引是否有效
        cv::VideoCapture cap(qtIndex);
        if (cap.isOpened()) {
            cap.release();
            return qtIndex;
        }

        // 如果不对应，可能需要遍历所有 OpenCV 索引并比较分辨率等特征（极复杂）
        // 对于大多数家用/开发环境，顺序通常是一致的
        return -1;
    }
private:
    QList<CameraItem> cameraList;
    QList<int> opencvCameras;
};

#endif // CAMERAHELPER_H
