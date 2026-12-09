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
    QSizeF fitted = m_image.size();
    fitted.scale(boundingRect().size(), Qt::KeepAspectRatio);
    const QRectF target((boundingRect().width() - fitted.width()) / 2.0,
                        (boundingRect().height() - fitted.height()) / 2.0,
                        fitted.width(), fitted.height());
    painter->drawImage(target, m_image);
}
