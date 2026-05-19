#include "binarization.h"
#include <QImage>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <limits>

namespace Binarization {

QImage toGrayscale(const QImage &src) {
    if (src.isNull()) return QImage();
    return src.convertToFormat(QImage::Format_Grayscale8);
}

static QImage makeBinaryImage(int w, int h) {
    return QImage(w, h, QImage::Format_Grayscale8);
}

// ---------- Gavrilov: global threshold = mean ----------
QImage gavrilov(const QImage &gray) {
    if (gray.isNull()) return QImage();
    const int w = gray.width();
    const int h = gray.height();

    quint64 sum = 0;
    for (int y = 0; y < h; ++y) {
        const uchar *line = gray.constScanLine(y);
        for (int x = 0; x < w; ++x) sum += line[x];
    }
    const double t = static_cast<double>(sum) / (static_cast<double>(w) * h);

    QImage out = makeBinaryImage(w, h);
    for (int y = 0; y < h; ++y) {
        const uchar *in = gray.constScanLine(y);
        uchar *o = out.scanLine(y);
        for (int x = 0; x < w; ++x)
            o[x] = (in[x] < t) ? 0 : 255;
    }
    return out;
}

// ---------- Otsu ----------
QImage otsu(const QImage &gray) {
    if (gray.isNull()) return QImage();
    const int w = gray.width();
    const int h = gray.height();
    const quint64 total = static_cast<quint64>(w) * h;

    quint64 hist[256] = {0};
    int maxV = 0;
    for (int y = 0; y < h; ++y) {
        const uchar *line = gray.constScanLine(y);
        for (int x = 0; x < w; ++x) {
            ++hist[line[x]];
            if (line[x] > maxV) maxV = line[x];
        }
    }

    double sumTotal = 0.0;
    for (int i = 0; i < 256; ++i) sumTotal += static_cast<double>(i) * hist[i];

    double sumB = 0.0;
    quint64 wB = 0;
    double maxVar = -1.0;
    int bestT = 0;

    for (int t = 0; t <= maxV; ++t) {
        wB += hist[t];
        if (wB == 0) continue;
        quint64 wF = total - wB;
        if (wF == 0) break;
        sumB += static_cast<double>(t) * hist[t];
        const double mB = sumB / wB;
        const double mF = (sumTotal - sumB) / wF;
        const double var = static_cast<double>(wB) * wF * (mB - mF) * (mB - mF);
        if (var > maxVar) {
            maxVar = var;
            bestT = t;
        }
    }

    QImage out = makeBinaryImage(w, h);
    for (int y = 0; y < h; ++y) {
        const uchar *in = gray.constScanLine(y);
        uchar *o = out.scanLine(y);
        for (int x = 0; x < w; ++x)
            o[x] = (in[x] < bestT) ? 0 : 255;
    }
    return out;
}

// ---------- Integral images helpers ----------
// Build integral images for sum and sum of squares. Sizes (w+1) x (h+1).
static void buildIntegrals(const QImage &gray,
                           std::vector<quint64> &integ,
                           std::vector<quint64> &integSq) {
    const int w = gray.width();
    const int h = gray.height();
    const int W = w + 1;
    integ.assign(static_cast<size_t>(W) * (h + 1), 0);
    integSq.assign(static_cast<size_t>(W) * (h + 1), 0);

    for (int y = 1; y <= h; ++y) {
        const uchar *line = gray.constScanLine(y - 1);
        quint64 rowSum = 0;
        quint64 rowSumSq = 0;
        for (int x = 1; x <= w; ++x) {
            const quint64 v = line[x - 1];
            rowSum += v;
            rowSumSq += v * v;
            integ[y * W + x] = integ[(y - 1) * W + x] + rowSum;
            integSq[y * W + x] = integSq[(y - 1) * W + x] + rowSumSq;
        }
    }
}

// Returns sum in the rectangle [x1..x2] x [y1..y2] (inclusive) of original image.
static inline quint64 rectSum(const std::vector<quint64> &integ, int W,
                              int x1, int y1, int x2, int y2) {
    // Convert to integral coords (shifted by +1)
    return integ[(y2 + 1) * W + (x2 + 1)]
         - integ[y1 * W + (x2 + 1)]
         - integ[(y2 + 1) * W + x1]
         + integ[y1 * W + x1];
}

// For each pixel (x,y) compute window bounds, count, sum and sumSq using integrals.
// Common helper that calls a functor with computed M, std-dev, count, and original pixel.
template <typename Fn>
static QImage localThresholdApply(const QImage &gray, int windowSize, Fn computeThreshold) {
    const int w = gray.width();
    const int h = gray.height();
    const int half = windowSize / 2;
    const int W = w + 1;

    std::vector<quint64> integ, integSq;
    buildIntegrals(gray, integ, integSq);

    QImage out = makeBinaryImage(w, h);

    for (int y = 0; y < h; ++y) {
        const uchar *in = gray.constScanLine(y);
        uchar *o = out.scanLine(y);
        const int y1 = std::max(0, y - half);
        const int y2 = std::min(h - 1, y + half);
        for (int x = 0; x < w; ++x) {
            const int x1 = std::max(0, x - half);
            const int x2 = std::min(w - 1, x + half);
            const quint64 cnt = static_cast<quint64>(x2 - x1 + 1) * (y2 - y1 + 1);
            const quint64 s  = rectSum(integ,  W, x1, y1, x2, y2);
            const quint64 sq = rectSum(integSq, W, x1, y1, x2, y2);
            const double M = static_cast<double>(s) / cnt;
            double var = static_cast<double>(sq) / cnt - M * M;
            if (var < 0) var = 0;
            const double sigma = std::sqrt(var);
            const double t = computeThreshold(M, sigma, cnt, s, in[x], x, y);
            o[x] = (in[x] < t) ? 0 : 255;
        }
    }
    return out;
}

// ---------- Niblack ----------
QImage niblack(const QImage &gray, int windowSize, double k) {
    if (gray.isNull()) return QImage();
    return localThresholdApply(gray, windowSize,
        [k](double M, double sigma, quint64, quint64, uchar, int, int) {
            return M + k * sigma;
        });
}

// ---------- Sauvola ----------
QImage sauvola(const QImage &gray, int windowSize, double k, double R) {
    if (gray.isNull()) return QImage();
    return localThresholdApply(gray, windowSize,
        [k, R](double M, double sigma, quint64, quint64, uchar, int, int) {
            return M * (1.0 + k * (sigma / R - 1.0));
        });
}

// ---------- Wolf-Christian ----------
QImage wolf(const QImage &gray, int windowSize, double a) {
    if (gray.isNull()) return QImage();
    const int w = gray.width();
    const int h = gray.height();
    const int half = windowSize / 2;
    const int W = w + 1;

    std::vector<quint64> integ, integSq;
    buildIntegrals(gray, integ, integSq);

    // First pass: find m = min pixel and maxSigma over all windows
    int mMin = 255;
    for (int y = 0; y < h; ++y) {
        const uchar *line = gray.constScanLine(y);
        for (int x = 0; x < w; ++x) if (line[x] < mMin) mMin = line[x];
    }

    double maxSigma = 0.0;
    for (int y = 0; y < h; ++y) {
        const int y1 = std::max(0, y - half);
        const int y2 = std::min(h - 1, y + half);
        for (int x = 0; x < w; ++x) {
            const int x1 = std::max(0, x - half);
            const int x2 = std::min(w - 1, x + half);
            const quint64 cnt = static_cast<quint64>(x2 - x1 + 1) * (y2 - y1 + 1);
            const quint64 s  = rectSum(integ,  W, x1, y1, x2, y2);
            const quint64 sq = rectSum(integSq, W, x1, y1, x2, y2);
            const double M = static_cast<double>(s) / cnt;
            double var = static_cast<double>(sq) / cnt - M * M;
            if (var < 0) var = 0;
            const double sigma = std::sqrt(var);
            if (sigma > maxSigma) maxSigma = sigma;
        }
    }
    if (maxSigma < 1e-9) maxSigma = 1.0;

    QImage out = makeBinaryImage(w, h);
    for (int y = 0; y < h; ++y) {
        const uchar *in = gray.constScanLine(y);
        uchar *o = out.scanLine(y);
        const int y1 = std::max(0, y - half);
        const int y2 = std::min(h - 1, y + half);
        for (int x = 0; x < w; ++x) {
            const int x1 = std::max(0, x - half);
            const int x2 = std::min(w - 1, x + half);
            const quint64 cnt = static_cast<quint64>(x2 - x1 + 1) * (y2 - y1 + 1);
            const quint64 s  = rectSum(integ,  W, x1, y1, x2, y2);
            const quint64 sq = rectSum(integSq, W, x1, y1, x2, y2);
            const double M = static_cast<double>(s) / cnt;
            double var = static_cast<double>(sq) / cnt - M * M;
            if (var < 0) var = 0;
            const double sigma = std::sqrt(var);
            // t = (1-a)*M + a*m + a*(sigma/maxSigma)*(M-m)
            const double t = (1.0 - a) * M + a * mMin + a * (sigma / maxSigma) * (M - mMin);
            o[x] = (in[x] < t) ? 0 : 255;
        }
    }
    return out;
}

// ---------- Bradley-Roth ----------
QImage bradley(const QImage &gray, int windowSize, double k) {
    if (gray.isNull()) return QImage();
    const int w = gray.width();
    const int h = gray.height();
    const int half = windowSize / 2;
    const int W = w + 1;

    std::vector<quint64> integ, integSq;
    buildIntegrals(gray, integ, integSq);

    QImage out = makeBinaryImage(w, h);
    for (int y = 0; y < h; ++y) {
        const uchar *in = gray.constScanLine(y);
        uchar *o = out.scanLine(y);
        const int y1 = std::max(0, y - half);
        const int y2 = std::min(h - 1, y + half);
        for (int x = 0; x < w; ++x) {
            const int x1 = std::max(0, x - half);
            const int x2 = std::min(w - 1, x + half);
            const quint64 cnt = static_cast<quint64>(x2 - x1 + 1) * (y2 - y1 + 1);
            const quint64 s = rectSum(integ, W, x1, y1, x2, y2);
            // I(x,y) * count < sum * (1 - k)  -> черное
            const double lhs = static_cast<double>(in[x]) * cnt;
            const double rhs = static_cast<double>(s) * (1.0 - k);
            o[x] = (lhs < rhs) ? 0 : 255;
        }
    }
    return out;
}

} // namespace Binarization
