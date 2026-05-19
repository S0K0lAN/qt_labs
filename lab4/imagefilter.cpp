#include "imagefilter.h"
#include <QtMath>
#include <algorithm>
#include <cstdint>
#include <cstring>

// Зеркальное отражение индекса относительно границ [0, n-1].
static inline int reflect(int v, int n)
{
    if (n <= 1) return 0;
    // повторяющиеся отражения, на случай если ядро больше изображения
    while (v < 0 || v >= n) {
        if (v < 0) v = -v - 1;
        if (v >= n) v = 2 * n - v - 1;
    }
    return v;
}

// Quickselect: находит k-й элемент (0-индексация) в массиве по индексу, изменяет массив.
static int quickselect(std::vector<int> &arr, int k)
{
    int left = 0;
    int right = static_cast<int>(arr.size()) - 1;
    while (left < right) {
        // medain-of-three pivot
        int mid = left + (right - left) / 2;
        if (arr[left] > arr[mid]) std::swap(arr[left], arr[mid]);
        if (arr[left] > arr[right]) std::swap(arr[left], arr[right]);
        if (arr[mid] > arr[right]) std::swap(arr[mid], arr[right]);
        int pivot = arr[mid];

        std::swap(arr[mid], arr[right - 1]);
        int i = left;
        int j = right - 1;
        while (true) {
            while (arr[++i] < pivot) {}
            while (arr[--j] > pivot) {}
            if (i >= j) break;
            std::swap(arr[i], arr[j]);
        }
        std::swap(arr[i], arr[right - 1]);

        if (i == k) return arr[i];
        else if (i < k) left = i + 1;
        else right = i - 1;
    }
    return arr[k];
}

QImage ImageFilter::applyLinear(const QImage &srcIn,
                                const std::vector<std::vector<double>> &kernel)
{
    if (srcIn.isNull() || kernel.empty() || kernel[0].empty())
        return srcIn;

    QImage src = srcIn.convertToFormat(QImage::Format_ARGB32);
    const int W = src.width();
    const int H = src.height();
    const int kH = static_cast<int>(kernel.size());
    const int kW = static_cast<int>(kernel[0].size());
    const int khy = kH / 2;
    const int khx = kW / 2;

    QImage dst(W, H, QImage::Format_ARGB32);

    // Считаем сумму ядра для нормализации (если != 0).
    double ksum = 0.0;
    for (const auto &row : kernel)
        for (double v : row) ksum += v;
    const bool normalize = std::abs(ksum) > 1e-9;

    // Получаем сырые байты для оптимизированного доступа.
    const int srcBpl = src.bytesPerLine();
    const int dstBpl = dst.bytesPerLine();
    const uchar *sBits = src.constBits();
    uchar *dBits = dst.bits();

    // Подготовим индексные таблицы для зеркального отражения.
    std::vector<int> rowIdx(H + 2 * khy);
    for (int i = 0; i < static_cast<int>(rowIdx.size()); ++i)
        rowIdx[i] = reflect(i - khy, H);
    std::vector<int> colIdx(W + 2 * khx);
    for (int i = 0; i < static_cast<int>(colIdx.size()); ++i)
        colIdx[i] = reflect(i - khx, W);

    for (int y = 0; y < H; ++y) {
        uchar *dRow = dBits + y * dstBpl;
        for (int x = 0; x < W; ++x) {
            double rs = 0, gs = 0, bs = 0;
            for (int ky = 0; ky < kH; ++ky) {
                int sy = rowIdx[y + ky];
                const uchar *sRow = sBits + sy * srcBpl;
                const double *krow = kernel[ky].data();
                for (int kx = 0; kx < kW; ++kx) {
                    int sx = colIdx[x + kx];
                    const uchar *p = sRow + sx * 4;
                    double k = krow[kx];
                    // ARGB32: B,G,R,A в памяти на little-endian
                    bs += p[0] * k;
                    gs += p[1] * k;
                    rs += p[2] * k;
                }
            }
            if (normalize) {
                rs /= ksum; gs /= ksum; bs /= ksum;
            }
            // Сохраняем альфу исходного пикселя.
            const uchar *srcP = sBits + y * srcBpl + x * 4;
            uchar *p = dRow + x * 4;
            p[0] = static_cast<uchar>(std::clamp<int>(static_cast<int>(bs + 0.5), 0, 255));
            p[1] = static_cast<uchar>(std::clamp<int>(static_cast<int>(gs + 0.5), 0, 255));
            p[2] = static_cast<uchar>(std::clamp<int>(static_cast<int>(rs + 0.5), 0, 255));
            p[3] = srcP[3];
        }
    }
    return dst;
}

QImage ImageFilter::applyMedian(const QImage &srcIn, int windowSize)
{
    if (srcIn.isNull() || windowSize < 1) return srcIn;
    if (windowSize % 2 == 0) windowSize += 1;

    QImage src = srcIn.convertToFormat(QImage::Format_ARGB32);
    const int W = src.width();
    const int H = src.height();
    const int kh = windowSize / 2;

    QImage dst(W, H, QImage::Format_ARGB32);
    const int srcBpl = src.bytesPerLine();
    const int dstBpl = dst.bytesPerLine();
    const uchar *sBits = src.constBits();
    uchar *dBits = dst.bits();

    std::vector<int> rowIdx(H + 2 * kh);
    for (int i = 0; i < static_cast<int>(rowIdx.size()); ++i)
        rowIdx[i] = reflect(i - kh, H);
    std::vector<int> colIdx(W + 2 * kh);
    for (int i = 0; i < static_cast<int>(colIdx.size()); ++i)
        colIdx[i] = reflect(i - kh, W);

    const int wsq = windowSize * windowSize;
    std::vector<int> rBuf(wsq), gBuf(wsq), bBuf(wsq);
    const int medIdx = wsq / 2;

    for (int y = 0; y < H; ++y) {
        uchar *dRow = dBits + y * dstBpl;
        for (int x = 0; x < W; ++x) {
            int idx = 0;
            for (int ky = 0; ky < windowSize; ++ky) {
                int sy = rowIdx[y + ky];
                const uchar *sRow = sBits + sy * srcBpl;
                for (int kx = 0; kx < windowSize; ++kx) {
                    int sx = colIdx[x + kx];
                    const uchar *p = sRow + sx * 4;
                    bBuf[idx] = p[0];
                    gBuf[idx] = p[1];
                    rBuf[idx] = p[2];
                    ++idx;
                }
            }
            int bm = quickselect(bBuf, medIdx);
            int gm = quickselect(gBuf, medIdx);
            int rm = quickselect(rBuf, medIdx);
            const uchar *srcP = sBits + y * srcBpl + x * 4;
            uchar *p = dRow + x * 4;
            p[0] = static_cast<uchar>(bm);
            p[1] = static_cast<uchar>(gm);
            p[2] = static_cast<uchar>(rm);
            p[3] = srcP[3];
        }
    }
    return dst;
}

std::vector<std::vector<double>> ImageFilter::makeGaussianKernel(int size, double sigma)
{
    if (size < 1) size = 1;
    if (size % 2 == 0) size += 1;
    if (sigma <= 0) sigma = 1.0;

    std::vector<std::vector<double>> k(size, std::vector<double>(size, 0.0));
    const int h = size / 2;
    const double s2 = 2.0 * sigma * sigma;
    double sum = 0.0;
    for (int y = -h; y <= h; ++y) {
        for (int x = -h; x <= h; ++x) {
            double v = std::exp(-(x * x + y * y) / s2) / (M_PI * s2);
            k[y + h][x + h] = v;
            sum += v;
        }
    }
    // Нормализация (чтобы сумма = 1).
    for (auto &row : k)
        for (auto &v : row) v /= sum;
    return k;
}
