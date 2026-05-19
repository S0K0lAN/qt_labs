#ifndef IMAGEFILTER_H
#define IMAGEFILTER_H

#include <QImage>
#include <vector>

class ImageFilter
{
public:
    // Линейная фильтрация с произвольным ядром (прямоугольным, нечетные стороны).
    // Используется зеркальное отражение для граничных пикселей.
    static QImage applyLinear(const QImage &src,
                              const std::vector<std::vector<double>> &kernel);

    // Медианная фильтрация с квадратным окном нечетного размера.
    // Используется зеркальное отражение для граничных пикселей.
    // Медиана ищется алгоритмом quickselect.
    static QImage applyMedian(const QImage &src, int windowSize);

    // Сформировать ядро размытия по Гауссу произвольного (нечетного) размера и сигмы.
    static std::vector<std::vector<double>> makeGaussianKernel(int size, double sigma);
};

#endif // IMAGEFILTER_H
