#include "filters.h"
#include <cmath>

namespace Filters {

std::vector<std::vector<double>> buildMask(int H, int W, const FilterParams &p) {
    std::vector<std::vector<double>> mask(H, std::vector<double>(W, 1.0));
    double cy = H / 2.0;
    double cx = W / 2.0;

    auto dist = [&](int y, int x) {
        double dy = y - cy;
        double dx = x - cx;
        return std::sqrt(dx * dx + dy * dy);
    };

    switch (p.type) {
    case None:
        break;
    case LowPass:
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                mask[y][x] = (dist(y, x) <= p.r1) ? 1.0 : 0.0;
        break;
    case HighPass:
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                mask[y][x] = (dist(y, x) >= p.r1) ? 1.0 : 0.0;
        break;
    case BandReject: {
        double a = std::min(p.r1, p.r2);
        double b = std::max(p.r1, p.r2);
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                double d = dist(y, x);
                mask[y][x] = (d >= a && d <= b) ? 0.0 : 1.0;
            }
        break;
    }
    case BandPass: {
        double a = std::min(p.r1, p.r2);
        double b = std::max(p.r1, p.r2);
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                double d = dist(y, x);
                mask[y][x] = (d >= a && d <= b) ? 1.0 : 0.0;
            }
        break;
    }
    case NotchReject:
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                double dy = y - cy;
                double dx = x - cx;
                bool inside = false;
                for (const auto &n : p.notches) {
                    double d1 = std::sqrt((dx - n.u) * (dx - n.u) + (dy - n.v) * (dy - n.v));
                    double d2 = std::sqrt((dx + n.u) * (dx + n.u) + (dy + n.v) * (dy + n.v));
                    if (d1 <= n.r || d2 <= n.r) { inside = true; break; }
                }
                mask[y][x] = inside ? 0.0 : 1.0;
            }
        break;
    case NotchPass:
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                double dy = y - cy;
                double dx = x - cx;
                bool inside = false;
                for (const auto &n : p.notches) {
                    double d1 = std::sqrt((dx - n.u) * (dx - n.u) + (dy - n.v) * (dy - n.v));
                    double d2 = std::sqrt((dx + n.u) * (dx + n.u) + (dy + n.v) * (dy + n.v));
                    if (d1 <= n.r || d2 <= n.r) { inside = true; break; }
                }
                mask[y][x] = inside ? 1.0 : 0.0;
            }
        break;
    }
    return mask;
}

void applyMask(Fourier::ComplexMat &spectrum,
               const std::vector<std::vector<double>> &mask) {
    int H = (int)spectrum.size();
    if (H == 0) return;
    int W = (int)spectrum[0].size();
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
            spectrum[y][x] *= mask[y][x];
}

QImage maskToImage(const std::vector<std::vector<double>> &mask, int outH, int outW) {
    int Hp = (int)mask.size();
    int Wp = Hp == 0 ? 0 : (int)mask[0].size();
    if (Hp == 0 || Wp == 0) return QImage();
    int offY = (Hp - outH) / 2;
    int offX = (Wp - outW) / 2;
    QImage img(outW, outH, QImage::Format_RGB32);
    for (int y = 0; y < outH; ++y) {
        for (int x = 0; x < outW; ++x) {
            int v = (int)(mask[y + offY][x + offX] * 255.0);
            if (v < 0) v = 0;
            if (v > 255) v = 255;
            img.setPixel(x, y, qRgb(v, v, v));
        }
    }
    return img;
}

} // namespace Filters
