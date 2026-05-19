#ifndef BINARIZATION_H
#define BINARIZATION_H

#include <QImage>

namespace Binarization {

// Convert any image to grayscale 8-bit format
QImage toGrayscale(const QImage &src);

// Global methods
QImage gavrilov(const QImage &gray);
QImage otsu(const QImage &gray);

// Local methods
QImage niblack(const QImage &gray, int windowSize, double k = -0.2);
QImage sauvola(const QImage &gray, int windowSize, double k = 0.3, double R = 128.0);
QImage wolf(const QImage &gray, int windowSize, double a = 0.5);
QImage bradley(const QImage &gray, int windowSize, double k = 0.15);

} // namespace Binarization

#endif // BINARIZATION_H
