#ifndef IMAGEPROVIDER_H
#define IMAGEPROVIDER_H
#include <QQuickImageProvider>
#include <QImage>
#include <QMutex>

class ImageProvider : public QQuickImageProvider
{
public:
    ImageProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override {
        QMutexLocker locker(&m_mutex);
        //当目前没有图像缓存时，返回空白图片
        if (m_image.isNull()) {
            return QImage(requestedSize.width() > 0 ? requestedSize.width() : 100,
                          requestedSize.height() > 0 ? requestedSize.height() : 100,
                          QImage::Format_RGB888);
        }

        QImage result = m_image;
        //如果 requestedSize 有效，这里会将图像缩放到请求的大小，同时保持宽高比 (KeepAspectRatio) 并使用平滑算法 (SmoothTransformation) 保证画质。
        if (size) *size = result.size();
        if (requestedSize.width() > 0 && requestedSize.height() > 0) {
            result = result.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
        return result;
    }

    void updateImage(const QImage &image) {
        QMutexLocker locker(&m_mutex);
        m_image = image;
    }

private:
    QImage m_image;
    QMutex m_mutex;
};
#endif // IMAGEPROVIDER_H
