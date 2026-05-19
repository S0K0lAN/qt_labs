#include "curveeditor.h"

#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QResizeEvent>
#include <algorithm>
#include <cmath>

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#  define MOUSE_POS(ev) ((ev)->position())
#else
#  define MOUSE_POS(ev) ((ev)->localPos())
#endif

static constexpr double kMargin = 20.0;

CurveEditor::CurveEditor(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(260, 260);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMouseTracking(true);
    presetIdentity();
}

QRectF CurveEditor::plotRect() const
{
    return QRectF(kMargin, kMargin,
                  width() - 2 * kMargin,
                  height() - 2 * kMargin);
}

QPointF CurveEditor::valueToWidget(const QPointF &v) const
{
    const QRectF r = plotRect();
    const double x = r.left() + (v.x() / 255.0) * r.width();
    // Ось y инвертирована: 0 снизу, 255 сверху.
    const double y = r.bottom() - (v.y() / 255.0) * r.height();
    return QPointF(x, y);
}

QPointF CurveEditor::widgetToValue(const QPointF &w) const
{
    const QRectF r = plotRect();
    double vx = (w.x() - r.left()) / r.width() * 255.0;
    double vy = (r.bottom() - w.y()) / r.height() * 255.0;
    vx = std::clamp(vx, 0.0, 255.0);
    vy = std::clamp(vy, 0.0, 255.0);
    return QPointF(vx, vy);
}

void CurveEditor::sortPoints()
{
    std::sort(m_points.begin(), m_points.end(),
              [](const QPointF &a, const QPointF &b) { return a.x() < b.x(); });
}

void CurveEditor::setInterpolation(InterpMode mode)
{
    if (m_interp == mode) return;
    m_interp = mode;
    rebuildLut();
    update();
    emit curveChanged();
}

void CurveEditor::setPoints(const QVector<QPointF> &pts)
{
    m_points = pts;
    if (m_points.size() < 2) presetIdentity();
    sortPoints();
    rebuildLut();
    update();
    emit curveChanged();
}

void CurveEditor::presetIdentity()
{
    m_points = { {0, 0}, {255, 255} };
    rebuildLut();
    update();
    emit curveChanged();
}

void CurveEditor::presetSquare()
{
    m_points.clear();
    // 5 опорных точек по s = 255 * (r/255)^2.
    for (int i = 0; i <= 4; ++i) {
        const double r = i * 255.0 / 4.0;
        const double s = 255.0 * std::pow(r / 255.0, 2.0);
        m_points.push_back(QPointF(r, s));
    }
    rebuildLut();
    update();
    emit curveChanged();
}

void CurveEditor::presetSqrt()
{
    m_points.clear();
    for (int i = 0; i <= 4; ++i) {
        const double r = i * 255.0 / 4.0;
        const double s = 255.0 * std::sqrt(r / 255.0);
        m_points.push_back(QPointF(r, s));
    }
    rebuildLut();
    update();
    emit curveChanged();
}

void CurveEditor::presetInvert()
{
    m_points = { {0, 255}, {255, 0} };
    rebuildLut();
    update();
    emit curveChanged();
}

void CurveEditor::presetContrastUp()
{
    // S-образная кривая.
    m_points = { {0, 0}, {64, 32}, {128, 128}, {192, 224}, {255, 255} };
    rebuildLut();
    update();
    emit curveChanged();
}

void CurveEditor::presetContrastDown()
{
    // Обратная S — сжатие диапазона.
    m_points = { {0, 32}, {128, 128}, {255, 224} };
    rebuildLut();
    update();
    emit curveChanged();
}

double CurveEditor::catmullRom(double t, double p0, double p1, double p2, double p3)
{
    // Стандартная Catmull-Rom с натяжением 0.5.
    const double t2 = t * t;
    const double t3 = t2 * t;
    return 0.5 * ((2.0 * p1) +
                  (-p0 + p2) * t +
                  (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * t2 +
                  (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * t3);
}

void CurveEditor::rebuildLut()
{
    const int n = m_points.size();
    if (n < 2) {
        for (int i = 0; i < 256; ++i) m_lut[i] = i;
        return;
    }

    // Дополним кривую крайними значениями — горизонтальное продолжение.
    auto sampleAt = [&](double x) -> double {
        if (x <= m_points.first().x()) return m_points.first().y();
        if (x >= m_points.last().x())  return m_points.last().y();

        // Найдём отрезок [i, i+1], содержащий x.
        int i = 0;
        for (; i < n - 1; ++i) {
            if (x >= m_points[i].x() && x <= m_points[i + 1].x()) break;
        }
        const QPointF &P1 = m_points[i];
        const QPointF &P2 = m_points[i + 1];
        const double seg = P2.x() - P1.x();
        if (seg <= 1e-9) return P1.y();
        const double t = (x - P1.x()) / seg;

        if (m_interp == Linear) {
            return P1.y() + t * (P2.y() - P1.y());
        }

        // CatmullRom: нужны соседи.
        QPointF P0 = (i > 0)         ? m_points[i - 1] : QPointF(P1.x() - seg, P1.y());
        QPointF P3 = (i + 2 < n)     ? m_points[i + 2] : QPointF(P2.x() + seg, P2.y());
        return catmullRom(t, P0.y(), P1.y(), P2.y(), P3.y());
    };

    for (int i = 0; i < 256; ++i) {
        double v = sampleAt(static_cast<double>(i));
        v = std::clamp(v, 0.0, 255.0);
        m_lut[i] = static_cast<int>(std::lround(v));
    }
}

int CurveEditor::findPointAt(const QPointF &widgetPos, double radiusPx) const
{
    int best = -1;
    double bestDist = radiusPx;
    for (int i = 0; i < m_points.size(); ++i) {
        const QPointF wp = valueToWidget(m_points[i]);
        const double d = std::hypot(wp.x() - widgetPos.x(), wp.y() - widgetPos.y());
        if (d < bestDist) {
            bestDist = d;
            best = i;
        }
    }
    return best;
}

void CurveEditor::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    update();
}

void CurveEditor::mousePressEvent(QMouseEvent *event)
{
    const QPointF pos = MOUSE_POS(event);

    if (event->button() == Qt::LeftButton) {
        const int idx = findPointAt(pos);
        if (idx >= 0) {
            m_draggedIndex = idx;
        } else {
            // Добавим новую точку.
            QPointF v = widgetToValue(pos);
            m_points.push_back(v);
            sortPoints();
            // Найдём индекс добавленной точки.
            for (int i = 0; i < m_points.size(); ++i) {
                if (std::abs(m_points[i].x() - v.x()) < 1e-6 &&
                    std::abs(m_points[i].y() - v.y()) < 1e-6) {
                    m_draggedIndex = i;
                    break;
                }
            }
            rebuildLut();
            update();
            emit curveChanged();
        }
    } else if (event->button() == Qt::RightButton) {
        const int idx = findPointAt(pos);
        // Не позволяем удалить концевые точки и не оставлять <2 точек.
        if (idx > 0 && idx < m_points.size() - 1 && m_points.size() > 2) {
            m_points.removeAt(idx);
            rebuildLut();
            update();
            emit curveChanged();
        }
    }
}

void CurveEditor::mouseMoveEvent(QMouseEvent *event)
{
    if (m_draggedIndex < 0) return;
    if (m_draggedIndex >= m_points.size()) { m_draggedIndex = -1; return; }

    QPointF v = widgetToValue(MOUSE_POS(event));

    // Концевые точки можно двигать только по y (x фиксирован 0 или 255).
    if (m_draggedIndex == 0) v.setX(0);
    else if (m_draggedIndex == m_points.size() - 1) v.setX(255);
    else {
        // Внутренние точки — не позволяем «перепрыгнуть» соседей по x.
        const double left  = m_points[m_draggedIndex - 1].x() + 0.5;
        const double right = m_points[m_draggedIndex + 1].x() - 0.5;
        v.setX(std::clamp(v.x(), left, right));
    }
    m_points[m_draggedIndex] = v;
    rebuildLut();
    update();
    emit curveChanged();
}

void CurveEditor::mouseReleaseEvent(QMouseEvent * /*event*/)
{
    m_draggedIndex = -1;
}

void CurveEditor::mouseDoubleClickEvent(QMouseEvent * /*event*/)
{
    presetIdentity();
}

void CurveEditor::paintEvent(QPaintEvent * /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(rect(), QColor(250, 250, 250));

    const QRectF r = plotRect();

    // Фон поля кривой.
    p.fillRect(r, QColor(255, 255, 255));
    p.setPen(QColor(180, 180, 180));
    p.drawRect(r);

    // Сетка.
    p.setPen(QPen(QColor(230, 230, 230), 1));
    for (int i = 1; i < 4; ++i) {
        const double t = i / 4.0;
        const double x = r.left() + t * r.width();
        const double y = r.top() + t * r.height();
        p.drawLine(QPointF(x, r.top()),    QPointF(x, r.bottom()));
        p.drawLine(QPointF(r.left(), y),   QPointF(r.right(), y));
    }
    // Диагональ — y = x (опорная линия).
    p.setPen(QPen(QColor(210, 210, 210), 1, Qt::DashLine));
    p.drawLine(valueToWidget({0, 0}), valueToWidget({255, 255}));

    // Сама кривая, рисуем по LUT — 256 точек.
    QPainterPath path;
    path.moveTo(valueToWidget(QPointF(0, m_lut[0])));
    for (int i = 1; i < 256; ++i) {
        path.lineTo(valueToWidget(QPointF(i, m_lut[i])));
    }
    p.setPen(QPen(QColor(40, 100, 200), 2));
    p.drawPath(path);

    // Точки.
    p.setPen(QPen(QColor(20, 60, 140), 1));
    p.setBrush(QColor(255, 255, 255));
    for (const QPointF &pt : m_points) {
        const QPointF wp = valueToWidget(pt);
        p.drawEllipse(wp, 5.0, 5.0);
    }

    // Подписи осей.
    p.setPen(QColor(80, 80, 80));
    QFont f = p.font();
    f.setPointSize(8);
    p.setFont(f);
    p.drawText(QRectF(r.left(), r.bottom() + 2, r.width(), 16),
               Qt::AlignHCenter, QStringLiteral("input r (0..255)"));
    p.save();
    p.translate(2, r.center().y());
    p.rotate(-90);
    p.drawText(QRectF(-r.height() / 2, -2, r.height(), 14),
               Qt::AlignHCenter, QStringLiteral("output s (0..255)"));
    p.restore();
}
