#include "yolomodel.h"
#include <algorithm>
#include<QDebug>
#include <opencv2/opencv.hpp>
#include <opencv2/cudaimgproc.hpp> // ⚠️ 这一行至关重要！
#include <opencv2/cudawarping.hpp>
#include <opencv2/dnn.hpp>
#include <opencv2/core/ocl.hpp>
#include <opencv2/cudaobjdetect.hpp>
YoloModel::YoloModel() {}
YoloModel::~YoloModel() {}

bool YoloModel::load(const std::string &modelPath,int imgSize) {
    qDebug() << "模型路径：" << modelPath.c_str();

    try {
        m_net = cv::dnn::readNetFromONNX(modelPath);

        // 1. 检查是否有可用的 CUDA 设备
        if (cv::cuda::getCudaEnabledDeviceCount() > 0) {
            // 启用的 NVIDIA CUDA + cuDNN 加速
            m_net.setPreferableBackend(cv::dnn::DNN_BACKEND_CUDA);
            m_net.setPreferableTarget(cv::dnn::DNN_TARGET_CUDA_FP16);
            qDebug() << "✅ 检测到 GPU，已成功启用 NVIDIA CUDA + cuDNN 加速";
        } else {
            // 如果没有 GPU，自动回退到 CPU，防止崩溃
            m_net.setPreferableBackend(cv::dnn::DNN_BACKEND_OPENCV);
            m_net.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);
            qDebug() << "⚠️ 未检测到可用 GPU，已自动切换至 CPU 运行模式";
        }

        m_gpuInput.create(imgSize, imgSize, CV_8UC3);
        m_gpuResized.create(imgSize, imgSize, CV_8UC3);
        m_modelInputSize=imgSize;
        m_loaded = true;
        return true;
    } catch (const cv::Exception& e) {
        qCritical() << "模型加载失败：" << e.what();
        return false;
    } catch (...) {
        qCritical() << "模型加载失败：未知错误";
        return false;
    }
}

/*
std::vector<Detection> YoloModel::predict(const cv::Mat &image, float confThreshold, float iouThreshold, int imgSize) {
    if (!m_loaded || image.empty())
        return{};

    int origH = image.rows;
    int origW = image.cols;

    // 1. 预处理
    cv::Mat blob;
    cv::dnn::blobFromImage(image, blob, 1.0/255.0, cv::Size(imgSize, imgSize), cv::Scalar(), true, false);
    m_net.setInput(blob);

    // 2. 推理
    std::vector<cv::Mat> outputs;
    m_net.forward(outputs, m_net.getUnconnectedOutLayersNames());

    // 3. 计算缩放因子 (Letterbox 逆向)
    float scaleX = static_cast<float>(origW) / imgSize;
    float scaleY = static_cast<float>(origH) / imgSize;
    float scaleFactor = std::max(scaleX, scaleY);

    modelSize=imgSize;
    // 4. 后处理
    return postProcess(outputs[0], confThreshold, iouThreshold, scaleFactor, origW, origH);
}
*/

std::vector<Detection> YoloModel::predict(const cv::Mat &image, float confThreshold, float iouThreshold) {
    if (!m_loaded || image.empty()) return {};
    int origH = image.rows;
    int origW = image.cols;


    cv::Mat blob;
    cv::dnn::blobFromImage(image, blob, 1.0/255.0,
                           cv::Size(m_modelInputSize, m_modelInputSize),
                           cv::Scalar(), true, false);

    m_net.setInput(blob);

    std::vector<cv::Mat> outputs;
    m_net.forward(outputs, m_net.getUnconnectedOutLayersNames());

    float scaleFactor = std::max(static_cast<float>(origW)/m_modelInputSize,
                                 static_cast<float>(origH)/m_modelInputSize);
    return postProcess(outputs[0], confThreshold, iouThreshold, scaleFactor, origW, origH);
}


std::vector<Detection> YoloModel::postProcess(cv::Mat &output, float confThreshold, float iouThreshold,
                                              float scaleFactor, int origW, int origH) {
    std::vector<Detection> detections;
    cv::Mat transposed;

    // 1. 格式适配 [1, 10, 33600] -> [33600, 10]
    if (output.dims == 3) {
        if (output.size[1] < output.size[2]) {
            cv::transpose(output.reshape(0, output.size[1]), transposed);
        } else {
            transposed = output.reshape(0, output.size[1]);
        }
    } else {
        transposed = output.reshape(0, output.rows);
    }

    const int rows = transposed.rows;
    const int cols = transposed.cols;


    std::vector<int> classIds;
    std::vector<float> confidences;
    std::vector<cv::Rect> boxes;
    classIds.reserve(500);
    confidences.reserve(500);
    boxes.reserve(500);

    const float ratioX = static_cast<float>(origW) / m_modelInputSize;
    const float ratioY = static_cast<float>(origH) / m_modelInputSize;

    // 2. 遍历与过滤
    for (int i = 0; i < rows; ++i) {
        float* rowPtr = transposed.ptr<float>(i);

        float cx = rowPtr[0];
        float cy = rowPtr[1];
        float w = rowPtr[2];
        float h = rowPtr[3];

        //使用 minMaxLoc 加速类别查找 ---
        cv::Mat classScores = transposed.row(i).colRange(4, cols);
        double maxScore;
        cv::Point maxLoc;
        cv::minMaxLoc(classScores, nullptr, &maxScore, nullptr, &maxLoc);

        if (maxScore > confThreshold) {
            int maxClassId = maxLoc.x;

            // 严格保持原始坐标计算逻辑不变
            int x = static_cast<int>((cx - w * 0.5f) * ratioX);
            int y = static_cast<int>((cy - h * 0.5f) * ratioY);
            int width = static_cast<int>(w * ratioX);
            int height = static_cast<int>(h * ratioY);

            if (x < 0) x = 0;
            if (y < 0) y = 0;

            classIds.push_back(maxClassId);
            confidences.push_back(static_cast<float>(maxScore));
            boxes.push_back(cv::Rect(x, y, width, height));
        }
    }

    if (!boxes.empty()) {
        std::vector<int> indices;


        cv::dnn::NMSBoxes(boxes, confidences, confThreshold, iouThreshold, indices);

        detections.reserve(indices.size());
        for (int idx : indices) {
            detections.push_back({classIds[idx], confidences[idx], boxes[idx]});
        }
    }

    return detections;
}

/*

//将predict预测出的张量转换为可读的detection
std::vector<Detection> YoloModel::postProcess(cv::Mat &output, float confThreshold, float iouThreshold,
                                              float scaleFactor, int origW, int origH) {
    std::vector<Detection> detections;
    cv::Mat transposed;

    // 1. 格式适配
    // 现在的形状是 [1, 10, 33600]，即 size[1]=10, size[2]=33600
    // 因为 10 < 33600，所以不需要转置，直接 reshape 即可
    // 注意：如果输出是 [1, 33600, 10]，则需要转置。请根据实际打印结果确认。

    // 假设输出是 [1, 10, 33600] (YOLOv8 常见格式)
    if (output.dims == 3) {
        // 如果第二维是特征数(10)，第三维是锚点数(33600)，则需要转置
        // 使得每一行是一个预测框: [33600, 10]
        if (output.size[1] < output.size[2]) {
            cv::transpose(output.reshape(0, output.size[1]), transposed);
        } else {
            transposed = output.reshape(0, output.size[1]);
        }
    } else {
        transposed = output.reshape(0, output.rows);
    }

    std::vector<int> classIds;
    std::vector<float> confidences;
    std::vector<cv::Rect> boxes;

    int rows = transposed.rows; // 应该是 33600
    int cols = transposed.cols; // 应该是 10

    for (int i = 0; i < rows; ++i) {
        float* rowPtr = transposed.ptr<float>(i);

        float cx = rowPtr[0];
        float cy = rowPtr[1];
        float w = rowPtr[2];
        float h = rowPtr[3];

        // 3. 找到最大类别置信度
        // 注意：这里从索引 4 开始遍历，直到 cols (10)
        float maxScore = 0;
        int maxClassId = 0;



        for (int j = 4; j < cols; ++j) { // 之前是 85，现在是 10
            if (rowPtr[j] > maxScore) {
                maxScore = rowPtr[j];
                maxClassId = j - 4;
            }
        }

        // 4. 过滤
        if (maxScore > confThreshold) {
            // ... (坐标还原逻辑保持不变) ...
            float ratioX = static_cast<float>(origW) / modelSize; // m_modelInputSize 是 1280
            float ratioY = static_cast<float>(origH) / modelSize;

            int x = static_cast<int>((cx - w/2) * ratioX);
            int y = static_cast<int>((cy - h/2) * ratioY);
            int width = static_cast<int>(w * ratioX);
            int height = static_cast<int>(h * ratioY);

            x = std::max(0, x);
            y = std::max(0, y);

            classIds.push_back(maxClassId);
            confidences.push_back(maxScore);
            boxes.push_back(cv::Rect(x, y, width, height));
        }

    }

    // 5. NMS
    std::vector<int> indices;
    cv::dnn::NMSBoxes(boxes, confidences, confThreshold, iouThreshold, indices);

    for (size_t i = 0; i < indices.size(); ++i) {
        int idx = indices[i];
        detections.push_back({classIds[idx], confidences[idx], boxes[idx]});
    }

    return detections;
}

*/