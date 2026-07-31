#ifndef BACKEND_H
#define BACKEND_H

#include <QObject>
#include <QStringList>
#include <QImage>
#include<QMutex>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrent>
#include<QTcpServer>
#include<QTcpSocket>
#include<QModbusClient>
#include<QModbusTcpClient>
#include<QPieSeries>
#include"yolomodel.h"
#include"imageprovider.h"
class Backend : public QObject {
    Q_OBJECT
public:
    explicit Backend(ImageProvider * imageProvider,QObject *parent=nullptr);
    Q_INVOKABLE void setClassNames(const int id);
    Q_INVOKABLE void startDetectBatch(const QStringList &imagePaths,
                                      const QString &outputDir,
                                      const QString &modelPath,
                                      double confThreshold ,
                                      double iouThreshold ,
                                      int imgSize,
                                      QString mode,
                                      bool save);
    Q_INVOKABLE void clearTemp();
    Q_INVOKABLE void clearVideoTemp();
    Q_INVOKABLE void stopMonitorDetection();
    Q_INVOKABLE void startMonitorDetection(const QString &modelPath,
                                           double confThreshold,
                                           double iouThreshold,
                                           int imgSize,
                                           bool save,
                                           const QString &output,
                                           QString monitorMode,
                                           int  localMonitorIndex,
                                           QString remoteMonitorUrl
                                           );

    //模拟相关
    Q_INVOKABLE void startListen();
    Q_INVOKABLE void stopListen();

    Q_INVOKABLE void modbusConnect(QString ip,QString port,QString serverID);
    Q_INVOKABLE void modbusDisconnect();
    Q_INVOKABLE void clearModbusClient();

    Q_INVOKABLE void setModelPath(QString path);
    Q_INVOKABLE void setModelParameter(const float &confidence,const float &iou,const int &imgSize);
    Q_INVOKABLE void startSimulate();
    Q_INVOKABLE QVariantMap proccessPCB(QString filepath,QString savePath,float confidence,float iou);
    Q_INVOKABLE void startProccessPCB(QString filepath,QString savePath,float confidence,float iou);
    void modbusWrite(int value, int address);
    void tcpSend(QByteArray msg);
    Q_INVOKABLE void registerRoot(QObject * root);
    Q_INVOKABLE void setPieSeries(QPieSeries * product,QPieSeries * defect){productRateSeries=product;
                                                                            defectRateSeries=defect;
                                                                            qDebug("%p",productRateSeries);}
signals:
    void Message(QString message);
    void information(QString message);
    void DetectionFinished(const QVariantList &results,QString mode);
    void taskStart();
    void updateProgress(int current,int total);
    void frameUpdated();
    void MonitorQuit();
    void updateResult(QVariantList results);
    void stopSimulate();

    void pclConnected();
    void pclDisconnect();

    void modbusSlaveDisconnect();
    void modbusConnected();
    void modbusConnecting();

    void simulationLogReady(int totalCount, int defectCount, const QString &defectJson);

private:
    bool loadModel(QString modelPath,const int imgSize);
    const QStringList pythonNames={"missing_hole","mouse_bite","open_circuit","short","spur","spurious_copper"};
    const QStringList kaggleNames={"mouse_bite","spur","missing_hole","short","open_circuit","spurious_copper"};


    void drawResults(cv::Mat &image, const std::vector<Detection> &dets);
    QFutureWatcher<QVariantList> m_watcher;
    QFutureWatcher<QVariantMap> m_watcher2;
    QVariantList runImageDetectionTask(const QStringList &imagePaths,
                                       const QString &outputDir,
                                       const QString &modelPath,
                                       double confThreshold,
                                       double iouThreshold,
                                       int imgSize);
    QVariantList runVideoDetectionTask(
        const QStringList&videoPath,
        const QString &outputPath,
        const QString &modelPath,
        double confThreshold,
        double iouThreshold,
        int imgSize);
    void updateProductRate();
    void updateDefectRate();

    std::unique_ptr<YoloModel> m_model;
    QStringList m_classNames;
    QString mode;
    QMutex m_modelMutex;
    QTimer timer;
    bool monitorStatus;
    ImageProvider * imageProvider=nullptr;
    QThread * monitorThread=nullptr;
    QString imageTempDirectory="E:/temp/QT/industralAI";
    QString videoTempDirectory="E:/temp/QT/video";
    QString simulateDirectory="E:/temp/QT/simulate";

    //模拟相关
    QString serverID;
    QTcpServer * tcpServer=nullptr;
    QModbusTcpClient * modbusClient=nullptr;
    QTcpSocket * socket=nullptr;
    float confidence;
    float iou;
    int imgSize;
    QString modelPath;
    QString currentFilePath;
    void onNewConnection();

    QTimer * time1;
    //QTimer * time2;
    int defectCount=0;
    int count=0;
    QVariantList results;
    bool isProccessing=false;
    void pcbIsReady();
    //绘图相关
    QObject * m_root=nullptr;
    QPieSeries * productRateSeries=nullptr;
    QPieSeries * defectRateSeries=nullptr;
    //缺陷统计
    QMap<QString,int>defects;

};

#endif
