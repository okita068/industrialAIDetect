#include "backend.h"
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QDebug>
#include<QMap>
#include<QVector>
#include<QPieSeries>
#include"vector"
#include"yolomodel.h"
Backend::Backend(ImageProvider * imageProvider,QObject *parent)
    : QObject(parent), m_model(std::make_unique<YoloModel>())
{
    monitorStatus=false;
    this->imageProvider=imageProvider;
    connect(&m_watcher, &QFutureWatcher<QVariantList>::finished, this, [this]() {
        emit DetectionFinished(m_watcher.result(),this->mode);
        mode="";

    });
    connect(&m_watcher2, &QFutureWatcher<QVariantMap>::finished, this, [this]() {
        results.append(m_watcher2.result());
        emit updateResult(results);
        currentFilePath="";
        QVariantMap item=m_watcher2.result();
        QString outputPath=item["outputPath"].toString();
        qDebug()<<QString("即将发送的文件路径%1").arg(outputPath);
        socket->write(outputPath.toUtf8());
        if(item["defect"]==true){
            emit information(QString("第%1个是残次品").arg(QString::number(count)));
            modbusWrite(1,1);
            defectCount++;
        }else{
            emit information(QString("第%1个是良品").arg(QString::number(count)));
            modbusWrite(2,1);
        }
        updateProductRate();
        updateDefectRate();
        isProccessing=false;

    });
}


void Backend::drawResults(cv::Mat &image, const std::vector<Detection> &dets)
{
    for (const auto &det : dets) {
        cv::rectangle(image, det.box, cv::Scalar(255, 0, 0), 2);
        QString label = m_classNames.value(det.classId, "Unknown") +
                        ": " + QString::number(det.confidence, 'f', 2);
        cv::putText(image, label.toStdString(),
                    cv::Point(det.box.x, det.box.y - 10),
                    cv::FONT_HERSHEY_SIMPLEX, 1.0, cv::Scalar(0, 255, 0), 2);
    }
}

QVariantList Backend::runImageDetectionTask(const QStringList &imagePaths, const QString &outputDir, const QString &modelPath1, double confThreshold, double iouThreshold, int imgSize)
{
    QString modelPath=modelPath1;

    if(!loadModel(modelPath,imgSize)){
        return {};
    }
    emit Message("模型加载成功");
    clearTemp();

    QVariantList results;
    int total = imagePaths.size();
    int defectCount = 0; // 有缺陷的产品数量
    emit taskStart();
    for (int i = 0; i < total; ++i) {
        // 检查是否被取消
        if (m_watcher.isCanceled()) break;

        QString inputPath = imagePaths[i];
        QFileInfo fileInfo(inputPath);

        cv::Mat img = cv::imread(inputPath.toStdString());
        if (img.empty()) {
            qWarning() << "Failed to read:" << inputPath;
            continue;
        }

        // 2. 推理
        //std::vector<Detection> dets = m_model->predict(img, confThreshold, iouThreshold, imgSize);
        std::vector<Detection> dets = m_model->predict(img, confThreshold, iouThreshold);
        // 统计有缺陷的产品
        if (!dets.empty()) {
            defectCount++;
        }

        if (!dets.empty()) {
            auto firstDet = dets[0];
            qDebug() << "--- 调试第一个缺陷 ---";
            qDebug() << "类别ID:" << firstDet.classId;
            qDebug() << "置信度:" << firstDet.confidence;
            qDebug() << "还原后坐标 X:" << firstDet.box.x
                     << "Y:" << firstDet.box.y
                     << "W:" << firstDet.box.width
                     << "H:" << firstDet.box.height;
            qDebug() << "原图尺寸 W:" << img.cols << "H:" << img.rows;
        }
        // 3. 绘制
        drawResults(img, dets);

        // 4. 保存
        QString outputPath = QDir(outputDir).filePath(fileInfo.fileName());
        cv::imwrite(outputPath.toStdString(), img);

        // 5. 构建结果
        QVariantMap item;
        item["inputPath"] = inputPath;
        item["outputPath"] = outputPath;

        // 统计各类别数量
        QMap <QString,int>data;
        for(int i=0;i<m_classNames.size();i++){
            data[m_classNames[i]]=0;
        }
        for (const auto &det : dets) {
            data[m_classNames[det.classId]]++;
        }

        //转换
        QVariantMap detStatsVariant;
        for (auto it = data.begin(); it != data.end(); ++it) {
            detStatsVariant[it.key()] = it.value(); // int 会自动转为 QVariant
        }
        item["detections"] = detStatsVariant;

        results.append(item);
        emit updateProgress(i+1,total);
    }

    if (total > 1) {
        emit Message(QString("检测完成：共 %1 个产品，其中 %2 个发现缺陷").arg(total).arg(defectCount));
    }

    return results;
}


QVariantList Backend::runVideoDetectionTask(const QStringList &videoPath, const QString &outputPath, const QString &modelPath, double confThreshold, double iouThreshold, int imgSize)
{
    QString model=modelPath;
    QString video=videoPath[0];
    //路径处理，去掉file:///

    if (video.startsWith("file:///")) {
        video = video.mid(8); // 去掉 "file:///" (8个字符)
    }

    if(!loadModel(model,imgSize)){
        return {};
    }
    emit Message("模型加载成功");

    qDebug()<<video.toStdString();
    cv::VideoCapture cap(video.toStdString());
    if (!cap.isOpened()) {
        emit Message("视频打开失败");
        return{};
    }
    clearVideoTemp();
    // 获取视频属性
    int frameWidth = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_WIDTH));
    int frameHeight = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_HEIGHT));
    double fps = cap.get(cv::CAP_PROP_FPS);
    int totalFrames = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_COUNT));

    //保存目录
    QString finalOutputDir = outputPath;
    QString fileName = QString("detect_%1.mp4").arg(QDateTime::currentMSecsSinceEpoch());
    finalOutputDir = QDir(finalOutputDir).filePath(fileName);

    // 设置输出视频编码器 (MP4V 兼容性较好)
    cv::VideoWriter writer(finalOutputDir.toStdString(),
                           cv::VideoWriter::fourcc('m', 'p', '4', 'v'),
                           fps,
                           cv::Size(frameWidth, frameHeight));

    if (!writer.isOpened()) {
        emit Message("无法创建输出视频文件");
        return{};
    }

    cv::Mat frame;
    int processedFrames = 0;
    //int totalDetectedObjects = 0;

    qDebug() << "开始视频检测...";

    while (cap.read(frame)) {
        if (frame.empty()) break;

        try {
            /*
            // 1. 预处理 (与图片检测完全一致)
            cv::Mat blob;
            cv::dnn::blobFromImage(frame, blob, 1.0/255.0,
                                   cv::Size(imgSize, imgSize),
                                   cv::Scalar(), true, false);
            */
            std::vector<Detection> dets = m_model->predict(frame, confThreshold, iouThreshold);
            //std::vector<Detection> dets = m_model->predict(frame, confThreshold, iouThreshold, imgSize);
            // 4. 绘制结果
            drawResults(frame, dets);

            //totalDetectedObjects += dets.size();

            // 5. 写入帧
            writer.write(frame);

            processedFrames++;
            // 可选：发送进度信号
            emit updateProgress(processedFrames, totalFrames);

        } catch (const std::exception& e) {
            emit Message(QString("处理第%1帧失败%2").arg(processedFrames).arg(e.what()));
        }
    }

    cap.release();
    writer.release();

    QVariantList results;
    QVariantMap item;
    item["outputPath"] = finalOutputDir;
    results.append(item);
    emit Message("检测完成");
    //qDebug() << "视频检测完成，共检测到" << totalDetectedObjects << "个目标";
    return results;
}

void Backend::updateProductRate()
{
    productRateSeries->clear();
    QPieSlice *goodSlice = productRateSeries->append(QString("良品:%1").arg(QString::number(count-defectCount)), count-defectCount);
    QPieSlice *badSlice = productRateSeries->append(QString("残次品:%1").arg(QString::number(defectCount)), defectCount);
    goodSlice->setColor("#2ECC71");
    goodSlice->setLabelPosition(QPieSlice::LabelInsideTangential);
    badSlice->setLabelPosition(QPieSlice::LabelInsideTangential);
    badSlice->setColor("#E74C3C");
    goodSlice->setLabelVisible();
    badSlice->setLabelVisible();
}

void Backend::updateDefectRate()
{
    defectRateSeries->clear();
    QPieSlice * missing_hole = defectRateSeries->append(QString("missing_hole:%1").arg(QString::number(defects["missing_hole"])), defects["missing_hole"]);
    QPieSlice * mouse_bite = defectRateSeries->append(QString("mouse_bite:%1").arg(QString::number(defects["mouse_bite"])), defects["mouse_bite"]);
    QPieSlice * open_circuit = defectRateSeries->append(QString("open_circuit:%1").arg(QString::number(defects["open_circuit"])), defects["open_circuit"]);
    QPieSlice * Short = defectRateSeries->append(QString("Short:%1").arg(QString::number(defects["Short"])), defects["Short"]);
    QPieSlice * spur = defectRateSeries->append(QString("spur:%1").arg(QString::number(defects["spur"])), defects["spur"]);
    QPieSlice * spurious_copper = defectRateSeries->append(QString("spurious_copper:%1").arg(QString::number(defects["spurious_copper"])), defects["spurious_copper"]);

    missing_hole->setColor("#1F59E0");
    mouse_bite->setColor("#FF00BB");
    open_circuit->setColor("#00FFE1");
    Short->setColor("#00FF1E");
    spur->setColor("#E1FF00");
    spurious_copper->setColor("#9900FF");

    missing_hole->setLabelPosition(QPieSlice::LabelInsideTangential);
    mouse_bite->setLabelPosition(QPieSlice::LabelInsideTangential);
    open_circuit->setLabelPosition(QPieSlice::LabelInsideTangential);
    Short->setLabelPosition(QPieSlice::LabelInsideTangential);
    spur->setLabelPosition(QPieSlice::LabelInsideTangential);
    spurious_copper->setLabelPosition(QPieSlice::LabelInsideTangential);

    missing_hole->setLabelVisible();
    mouse_bite->setLabelVisible();
    open_circuit->setLabelVisible();
    Short->setLabelVisible();
    spur->setLabelVisible();
    spurious_copper->setLabelVisible();

}

void Backend::setClassNames(const int id) {
    if(id==1)
        m_classNames = pythonNames;
    else
        m_classNames = kaggleNames;
}

void Backend::startDetectBatch(const QStringList &imagePaths, const QString &outputDir, const QString &modelPath, double confThreshold, double iouThreshold, int imgSize,QString mode,bool save)
{
    if (m_watcher.isRunning()) {
        emit Message("当前有任务正在运行，请稍后");
        return;
    }

    emit Message("正在启动后台检测任务...");

    QString outputpath=outputDir;
    if(save==false){
        if(mode=="image" || mode=="directory")
            outputpath=imageTempDirectory;
        else if(mode=="video")
            outputpath=videoTempDirectory;
    }else if(save==true){
        if (outputpath.startsWith("file:///")) {
            outputpath = outputpath.mid(8); // 去掉 "file:///" (8个字符)
        }
    }


    // 使用 QtConcurrent::run 将耗时函数放入全局线程池
    // bind 用于绑定参数
    this->mode=mode;
    if(mode=="image" || mode=="directory"){
        auto future = QtConcurrent::run([=]() -> QVariantList {
            return runImageDetectionTask(imagePaths, outputpath, modelPath, confThreshold, iouThreshold, imgSize);
        });
        m_watcher.setFuture(future);
    }
    else if(mode=="video"){
        auto future = QtConcurrent::run([=]() -> QVariantList {
            return runVideoDetectionTask(imagePaths, outputpath, modelPath, confThreshold, iouThreshold, imgSize);
        });
        m_watcher.setFuture(future);
    }
}

void Backend::clearTemp()
{
    QDir dir(imageTempDirectory);


    QFileInfoList fileList = dir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);

    int count = 0;
    for (const QFileInfo &file : fileList) {
        // 只删除图片文件和 JSON 报告，防止误删其他重要文件
        if (file.suffix().toLower() == "jpg" ||
            file.suffix().toLower() == "png" ||
            file.suffix().toLower() == "json") {

            if (QFile::remove(file.absoluteFilePath())) {
                count++;
            } else {
                qWarning() << "无法删除文件:" << file.fileName();
            }
        }
    }

}

void Backend::clearVideoTemp()
{
    QDir dir(videoTempDirectory);


    QFileInfoList fileList = dir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);

    int count = 0;
    for (const QFileInfo &file : fileList) {
        // 只删除图片文件和 JSON 报告，防止误删其他重要文件
        if (file.suffix().toLower() == "mp4v") {

            if (QFile::remove(file.absoluteFilePath())) {
                count++;
            } else {
                qWarning() << "无法删除文件:" << file.fileName();
            }
        }
    }
}

void Backend::startMonitorDetection(const QString &modelPath, double confThreshold, double iouThreshold, int imgSize,bool save,const QString &output,QString monitorMode,int localMonitorIndex,QString remoteMonitorUrl)
{
    if (monitorThread && monitorThread->isRunning()) {
        emit Message("监测已在运行中");
        return;
    }

    monitorStatus = true;
    QString outputpath=output;
    if(save==false){
        outputpath=videoTempDirectory;
    }else if(save==true){
        if (outputpath.startsWith("file:///")) {
            outputpath = outputpath.mid(8); // 去掉 "file:///" (8个字符)
        }
    }

    QString fileName = QString("monitor_%1.mp4").arg(QDateTime::currentMSecsSinceEpoch());
    outputpath = QDir(outputpath).filePath(fileName);
    // 创建并启动线程
    monitorThread = new QThread(this);


    // 将当前对象移动到子线程（注意：这会导致该对象的所有槽函数都在子线程运行）
    // 更好的做法是创建一个专门的 Worker 类，但为了简化，我们可以用 Lambda
    QObject::connect(monitorThread, &QThread::started, [=]() {
        // --- 子线程开始执行 ---

        //加载模型
        QString cleanPath = modelPath;
        if (cleanPath.startsWith("file:///")) cleanPath = cleanPath.mid(8);
        if(cleanPath.contains("kaggle")){
            setClassNames(2);
        }else {
            setClassNames(1);
        }
        if (!m_model->load(cleanPath.toStdString(), imgSize)) {
            QMetaObject::invokeMethod(this, "Message", Qt::QueuedConnection, Q_ARG(QString, "模型加载失败"));
            QThread::currentThread()->quit();
            return;
        }

        //打开摄像头
        cv::VideoCapture cap;
        //减小缓冲区
        cap.set(cv::CAP_PROP_BUFFERSIZE, 1);
        // 设置超时时间
        cap.set(cv::CAP_PROP_OPEN_TIMEOUT_MSEC, 10000);

        qDebug()<<remoteMonitorUrl;
        if(monitorMode=="local")
            cap.open(localMonitorIndex,cv::CAP_DSHOW);
        else{
            //减小缓冲区
            cap.set(cv::CAP_PROP_BUFFERSIZE, 1);
            // 设置超时时间
            cap.set(cv::CAP_PROP_OPEN_TIMEOUT_MSEC, 10000);
            cap.open(remoteMonitorUrl.toStdString(), cv::CAP_FFMPEG);
        }

        if (!cap.isOpened()) {
            QMetaObject::invokeMethod(this, "Message", Qt::QueuedConnection, Q_ARG(QString, "无法打开摄像头"));
            QMetaObject::invokeMethod(this, "MonitorQuit", Qt::QueuedConnection);
            QThread::currentThread()->quit();
            return;
        }

        int frameWidth = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_WIDTH));
        int frameHeight = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_HEIGHT));
        double fps = cap.get(cv::CAP_PROP_FPS);
        if (fps <= 0) fps = 30.0; // 默认帧率

        cv::VideoWriter writer(outputpath.toStdString(),
                               cv::VideoWriter::fourcc('m', 'p', '4', 'v'),
                               fps,
                               cv::Size(frameWidth, frameHeight));



        if (!writer.isOpened()) {
            QMetaObject::invokeMethod(this, "Message", Qt::QueuedConnection, Q_ARG(QString, "视频保存初始化失败"));
        } else
            QMetaObject::invokeMethod(this, "Message", Qt::QueuedConnection, Q_ARG(QString, "监测已启动，正在保存至: " + outputpath));

        QMetaObject::invokeMethod(this, "Message", Qt::QueuedConnection, Q_ARG(QString, "实时画面已开启"));


        cv::Mat frame;
        while (monitorStatus) {
            cap >> frame;
            if (frame.empty()) break;

            //推理
            auto dets = m_model->predict(frame, confThreshold, iouThreshold);

            //绘制
            drawResults(frame, dets);

            if (writer.isOpened()) {
                writer.write(frame);
            }

            //转换并更新Provider
            cv::cvtColor(frame, frame, cv::COLOR_BGR2RGB);
            QImage qImg(frame.data, frame.cols, frame.rows, frame.step, QImage::Format_RGB888);


            if (imageProvider) {
                imageProvider->updateImage(qImg.copy());
                QMetaObject::invokeMethod(this, "frameUpdated", Qt::QueuedConnection);// 通知 QML 刷新
            }

            // 稍微休眠，避免 CPU 100%
            QThread::msleep(10);
        }

        cap.release();
        if (writer.isOpened()) {
            writer.release(); // 确保视频文件完整写入
        }
        QMetaObject::invokeMethod(this, "Message", Qt::QueuedConnection, Q_ARG(QString, "监测已停止"));
        QThread::currentThread()->quit();
    });

    QObject::connect(monitorThread, &QThread::finished, monitorThread,[=](){
        delete monitorThread;
        monitorThread=nullptr;
        emit MonitorQuit();
    });
    monitorThread->start();
}

void Backend::stopMonitorDetection()
{
    monitorStatus=false;
}
//TCP,modbus连接相关
void Backend::startListen()
{
    tcpServer=new QTcpServer;
    connect(tcpServer,&QTcpServer::newConnection,this,&Backend::onNewConnection);
    tcpServer->listen(QHostAddress::Any, 8888);
}

void Backend::stopListen()
{
    if(socket){
        if (socket->state() == QAbstractSocket::ConnectedState) {
            socket->disconnect();
            socket->disconnectFromHost(); // 优雅断开
            // 或者 socket->abort(); // 强制立即断开
            delete socket;
            socket=nullptr;
            emit pclDisconnect();
        }
    }
    if(tcpServer->isListening()){
        tcpServer->disconnect();
        tcpServer->close();
        delete tcpServer;
        tcpServer=nullptr;
    }

}

void Backend::modbusConnect(QString ip, QString port, QString serverID)
{
    this->serverID=serverID;
    modbusClient=new QModbusTcpClient;
    modbusClient->setConnectionParameter(QModbusDevice::NetworkAddressParameter,ip);
    modbusClient->setConnectionParameter(QModbusDevice::NetworkPortParameter,port.toInt());
    /*
    connect(modbusClient, &QModbusClient::errorOccurred, this, [this](QModbusDevice::Error error) {
        if (error != QModbusDevice::NoError) {
            qWarning() << "[Modbus] ⚠️ 发生错误:"
                       << modbusClient->errorString();
        }
    });
*/
    connect(modbusClient,&QModbusTcpClient::stateChanged,this,[this](QModbusDevice::State state){
        switch (state) {
        case QModbusDevice::ConnectedState:
            emit modbusConnected();
            qDebug()<<"连接成功";
            break;
        case QModbusDevice::UnconnectedState:
            clearModbusClient();
            qDebug()<<"断开连接";
            emit modbusSlaveDisconnect();
            break;
        case QModbusDevice::ConnectingState:
            emit modbusConnecting();
            qDebug()<<"连接中";
            break;
        default:
            break;
        }

    });
    modbusClient->connectDevice();

    /*
        if(!modbusClient->connectDevice()){
        delete modbusClient;
        modbusClient=nullptr;

        return false;
    }
    */
}

void Backend::modbusDisconnect()
{
    qDebug()<<"后端断开连接执行";
    modbusClient->disconnectDevice();
}

void Backend::clearModbusClient()
{   if(modbusClient){
        modbusClient->disconnect();
        delete modbusClient;
        modbusClient=nullptr;
    }
}


void Backend::onNewConnection()
{
    qDebug()<<"有新连接";
    emit pclConnected();
    socket=tcpServer->nextPendingConnection();
    connect(socket,&QTcpSocket::readyRead,this,[=](){
        QString temp=QString::fromUtf8(socket->readAll());
        if(temp=="检测结束"){
            time1->stop();
            delete time1;
            time1=nullptr;

            // 构建缺陷统计JSON
            QJsonObject defectObj;
            for (auto it = defects.begin(); it != defects.end(); ++it) {
                defectObj[it.key()] = it.value();
            }
            QString defectJson = QJsonDocument(defectObj).toJson(QJsonDocument::Compact);
            emit simulationLogReady(count, defectCount, defectJson);

            emit stopSimulate();
        }else{
        currentFilePath=temp;
        }
    });
    connect(socket,&QTcpSocket::disconnected,this,[=](){
        delete socket;
        socket = nullptr;
        emit pclDisconnect();
    });
}



//模型参数相关
void Backend::setModelPath(QString path)
{
    this->modelPath=path;
}

void Backend::setModelParameter(const float &confidence, const float &iou, const int &imgSize)
{
    this->confidence=confidence;
    this->iou=iou;
    this->imgSize=imgSize;
}

void Backend::startSimulate()
{
    if(!loadModel(modelPath,imgSize))
        return;
    defects={
        {"missing_hole",0},
        {"mouse_bite",0},
        {"open_circuit",0},
        {"short",0},
        {"spur",0},
        {"spurious_copper",0}
    };
    isProccessing=false;
    currentFilePath="";
    results.clear();
    count=0;
    defectCount=0;
    time1=new QTimer;
    //time2=new QTimer;
    connect(time1,&QTimer::timeout,this,&Backend::pcbIsReady);
    //connect(time2,&QTimer::timeout,this,);
    time1->start(1000);
    //time2->start(1000);

}





void Backend::pcbIsReady()
{
    if(!isProccessing){
        QModbusDataUnit readUnit(QModbusDataUnit::HoldingRegisters, 0,1);
        if (auto *reply = modbusClient->sendReadRequest(readUnit,serverID.toInt())) {
            if (!reply->isFinished()) {
                // 连接完成信号
                connect(reply, &QModbusReply::finished, this, [=]() {
                    if (reply->error() == QModbusDevice::NoError) {
                        const QModbusDataUnit unit = reply->result();
                        if(unit.value(0)==1 && currentFilePath!=""){
                            isProccessing=true;
                            //todo 处理函数
                            startProccessPCB(currentFilePath,simulateDirectory,confidence,iou);
                        }
                    } else {
                        qDebug() << "读取错误:" << reply->errorString();
                    }
                    reply->deleteLater(); // 重要：释放内存
                });
            } else {
                delete reply; // 广播错误，立即删除
            }
        }
    }
}

void Backend::startProccessPCB(QString filepath,QString savePath,float confidence,float iou)
{
    if (m_watcher2.isRunning()) {
        emit information("当前有任务正在运行，请稍后");
        return;
    }


    // 使用 QtConcurrent::run 将耗时函数放入全局线程池
    // bind 用于绑定参数

    auto future = QtConcurrent::run([=]() -> QVariantMap {
        return proccessPCB(filepath,savePath,confidence,iou);
    });
    m_watcher2.setFuture(future);

}

//处理函数
QVariantMap Backend::proccessPCB(QString filePath,QString savePath,float confidence,float iou)
{
    cv::Mat img = cv::imread(filePath.toStdString());
    if (img.empty()) {
        qWarning() << "Failed to read:" << filePath;
        return{};
    }
    count++;
    qDebug()<<QString("第%1产品路径%2").arg(QString::number(count)).arg(filePath);
    // 2. 推理
    //std::vector<Detection> dets = m_model->predict(img, confThreshold, iouThreshold, imgSize);
    std::vector<Detection> dets = m_model->predict(img, confidence, iou);
    for(auto item:dets){
        defects[m_classNames[item.classId]]++;
    }


    // 3. 绘制
    drawResults(img, dets);

    // 4. 保存
    QFileInfo fileInfo(filePath);
    QString outputPath = QDir(savePath).filePath(fileInfo.fileName());
    cv::imwrite(outputPath.toStdString(), img);

    // 5. 构建结果
    QVariantMap item;
    if (!dets.empty()) {
        item["defect"]=true;
    }else{
        item["defect"]=false;
    }

    item["outputPath"] = outputPath;

    // 统计各类别数量
    QMap <QString,int>data;
    for(int i=0;i<m_classNames.size();i++){
        data[m_classNames[i]]=0;
    }
    for (const auto &det : dets) {
        data[m_classNames[det.classId]]++;
    }

    //转换
    QVariantMap detStatsVariant;
    for (auto it = data.begin(); it != data.end(); ++it) {
        detStatsVariant[it.key()] = it.value(); // int 会自动转为 QVariant
    }
    item["detections"] = detStatsVariant;

    return item;
}

void Backend::modbusWrite(int value, int address)
{
    QModbusDataUnit writeUnit(QModbusDataUnit::HoldingRegisters, address, 1);
    writeUnit.setValue(0, value);

    if (auto *reply = modbusClient->sendWriteRequest(writeUnit,serverID.toInt())) {
        if (!reply->isFinished()) {
            connect(reply, &QModbusReply::finished, this, [=]() {
                if (reply->error() == QModbusDevice::NoError) {
                    qDebug() << "写入成功";
                } else {
                    qDebug() << "写入错误:" << reply->errorString();
                }
                reply->deleteLater();
            });
        } else {
            delete reply;
        }
    }
}

void Backend::registerRoot(QObject *root)
{
    m_root=root;
    qDebug("%p",m_root);
}

bool Backend::loadModel(QString modelPath, const int imgSize)
{
    if (modelPath.startsWith("file:///")) {
        modelPath = modelPath.mid(8); // 去掉 "file:///" (8个字符)
    }

    if(modelPath.contains("kaggle")){
        setClassNames(2);
    }else {
        setClassNames(1);
    }
    if (!m_model->load(modelPath.toStdString(),imgSize)) {
        emit information("模型加载失败"); // 注意：跨线程发射信号是安全的
        return false;
    }
    return true;
}




