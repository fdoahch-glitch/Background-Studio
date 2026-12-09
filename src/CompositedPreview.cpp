#include "CompositedPreview.h"
#include <QPainter>

CompositedPreview::CompositedPreview(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    setAntialiasing(false);
    setOpaquePainting(false);
}
void CompositedPreview::setImage(const QImage &image)
{
    m_image = image;
    update();
}
void CompositedPreview::paint(QPainter *painter)
{
    if (m_image.isNull()) return;
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter->drawImage(boundingRect(), m_image);
}
