#pragma once

#include <QWidget>
#include <QVector>
#include <QPointF>
#include <array>

// Графический редактор градационной кривой.
// Точки задаются пользователем в координатах [0..255] x [0..255]
// (r — вход, s — выход). Между точками — кубическая интерполяция
// (Catmull-Rom). По LUT[256] получается монотонизированная таблица,
// сэмплированная для каждого входного значения яркости.
//
// Управление:
//   ЛКМ по пустому месту        — добавить точку
//   ЛКМ + drag по точке         — переместить точку
//   ПКМ по точке                — удалить точку (концевые удалить нельзя)
//   Двойной клик                — сбросить кривую к y = x
class CurveEditor : public QWidget
{
    Q_OBJECT
public:
    enum InterpMode { Linear, CatmullRom };

    explicit CurveEditor(QWidget *parent = nullptr);

    // Таблица 256 значений (uint8) — текущая LUT.
    const std::array<int, 256> &lut() const { return m_lut; }

    // Установить точки (например, для пресетов).
    void setPoints(const QVector<QPointF> &pts);
    QVector<QPointF> points() const { return m_points; }

    void setInterpolation(InterpMode mode);
    InterpMode interpolation() const { return m_interp; }

    // Пресеты.
    void presetIdentity();
    void presetSquare();      // s = 255 * (r/255)^2
    void presetSqrt();        // s = 255 * sqrt(r/255)
    void presetInvert();      // s = 255 - r
    void presetContrastUp();
    void presetContrastDown();

    QSize sizeHint() const override { return QSize(320, 320); }

signals:
    // Испускается каждый раз, когда меняется LUT.
    void curveChanged();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    // Преобразование координат: значения (0..255) <-> пиксели виджета.
    QPointF valueToWidget(const QPointF &v) const;
    QPointF widgetToValue(const QPointF &w) const;
    QRectF plotRect() const;

    int findPointAt(const QPointF &widgetPos, double radiusPx = 8.0) const;
    void sortPoints();
    void rebuildLut();

    // Catmull-Rom интерполяция между двумя точками p1 и p2,
    // с виртуальными «соседями» p0 и p3.
    static double catmullRom(double t, double p0, double p1, double p2, double p3);

private:
    QVector<QPointF> m_points;   // в координатах значений (0..255)
    InterpMode m_interp = CatmullRom;
    std::array<int, 256> m_lut{};

    int m_draggedIndex = -1;
};
