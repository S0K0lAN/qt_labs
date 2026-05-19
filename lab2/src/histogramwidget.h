#pragma once

#include <QWidget>
#include <QImage>
#include <array>

// Виджет для отображения гистограммы яркости изображения.
class HistogramWidget : public QWidget
{
    Q_OBJECT
public:
    explicit HistogramWidget(QWidget *parent = nullptr);

    // Пересчитать гистограмму по изображению (средняя яркость по каналам).
    void setImage(const QImage &img);
    // Очистить.
    void clear();

    QSize sizeHint() const override { return QSize(260, 140); }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    std::array<int, 256> m_hist{};
    int m_max = 0;
    bool m_hasData = false;
};
