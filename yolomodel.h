#ifndef YOLOMODEL_H
#define YOLOMODEL_H

#include <opencv2/opencv.hpp>
#include <string>
#include <vector>


//缺陷识别框结构体，缺陷类别，置信度，方框坐标
struct Detection {
    int classId;
    float confidence;
    cv::Rect box;
};

class YoloModel {
public:
    YoloModel();
    ~YoloModel();

    // 加载 ONNX 模型
    bool load(const std::string &modelPath,int imgSize);

    // 核心接口：输入原始图，返回检测结果列表
    // 注意：这里不画图，只返回数据，保持纯净
    //std::vector<Detection> predict(const cv::Mat &image,float confThreshold,float iouThreshold,int imgSize);

    bool isLoaded() const { return m_loaded; }

    std::vector<Detection> predict(const cv::Mat &image, float confThreshold, float iouThreshold);
private:
    cv::dnn::Net m_net;
    bool m_loaded = false;
    int m_modelInputSize;
    cv::cuda::GpuMat m_gpuInput; // 预分配的 GPU 内存
    cv::cuda::GpuMat m_gpuResized;
    // 内部后处理逻辑
    std::vector<Detection> postProcess(cv::Mat &output, float confThresh, float iouThresh,
                                       float scaleFactor, int origW, int origH);
};

#endif // YOLOMODEL_H