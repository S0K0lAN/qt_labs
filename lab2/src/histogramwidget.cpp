#include "histogramwidget.h"

#include <QPainter>
#include <algorithm>

HistogramWidget::HistogramWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(260, 120);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_hist.fill(0);
}

void HistogramWidget::clear()
{
    m_hist.fill(0);
    m_max = 0;
    m_hasData = false;
    update();
}

void HistogramWidget::setImage(const QImage &img)
{
    m_hist.fill(0);
    if (img.isNull()) {
        m_max = 0;
        m_hasData = false;
        update();
        return;
    }

    // Преобразуем в стандартный формат для быстрого доступа к пикселям.
    QImage src = img.format() == QImage::Format_ARGB32 || img.format() == QImage::Format_RGB32
                     ? img
                     : img.convertToFormat(QImage::Format_RGB32);

    const int w = src.width();
    const int h = src.height();
    for (int y = 0; y < h; ++y) {
        const QRgb *line = reinterpret_cast<const QRgb *>(src.constScanLine(y));
        for (int x = 0; x < w; ++x) {
            const QRgb px = line[x];
            // Средняя яркость по каналам (как в задании).
            const int c = (qRed(px) + qGreen(px) + qBlue(px)) / 3;
            ++m_hist[c];
        }
    }
    m_max = *std::max_element(m_hist.begin(), m_hist.end());
    m_hasData = m_max > 0;
    update();
}

void HistogramWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter p(this);
    p.fillRect(rect(), QColor(245, 245, 245));
    p.setPen(QColor(120, 120, 120));
    p.drawRect(rect().adjusted(0, 0, -1, -1));

    if (!m_hasData) {
        p.setPen(QColor(120, 120, 120));
        p.drawText(rect(), Qt::AlignCenter, QStringLiteral("Гистограмма пуста"));
        return;
    }

    const int W = width();
    const int H = height();
    const double k = (H - 2) / static_cast<double>(m_max);

    // Полоса гистограммы шириной = ширине виджета, 256 столбиков растянуты.
    const double colW = W / 256.0;
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(70, 110, 200));
    for (int i = 0; i < 256; ++i) {
        const double barH = m_hist[i] * k;
        const double x = i * colW;
        // Линия от низа вверх, как в задании.
        QRectF bar(x, H - 1 - barH, std::max(1.0, colW), barH);
        p.drawRect(bar);
    }
}
