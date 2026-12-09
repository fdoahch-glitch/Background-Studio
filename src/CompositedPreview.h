#pragma once
#include <QImage>
#include <QQuickPaintedItem>

class QPainter;

class CompositedPreview final : public QQuickPaintedItem
{
    Q_OBJECT
public:
    explicit CompositedPreview(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;
    Q_INVOKABLE void setImage(const QImage &image);
private:
    QImage m_image;
};
