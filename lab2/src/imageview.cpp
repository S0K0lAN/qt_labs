#include "imageview.h"

#include <QPainter>

ImageView::ImageView(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(200, 150);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setStyleSheet("background-color: #202020;");
}

void ImageView::setImage(const QImage &img)
{
    m_image = img;
    update();
}

void ImageView::paintEvent(QPaintEvent * /*event*/)
{
    QPainter p(this);
    p.fillRect(rect(), QColor(32, 32, 32));
    if (m_image.isNull()) {
        p.setPen(QColor(180, 180, 180));
        p.drawText(rect(), Qt::AlignCenter, QStringLiteral("Нет изображения\n(File → Open)"));
        return;
    }
    QSize target = m_image.size().scaled(size(), Qt::KeepAspectRatio);
    QRect r(QPoint(0, 0), target);
    r.moveCenter(rect().center());
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    p.drawImage(r, m_image);
}
