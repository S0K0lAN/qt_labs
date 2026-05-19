#include "fourier.h"
#include <cmath>
#include <algorithm>
#include <QColor>

namespace Fourier {

int nextPow2(int n) {
    int p = 1;
    while (p < n) p <<= 1;
    return p;
}

void fft1D(ComplexVec &a, bool inverse) {
    const int n = (int)a.size();
    if (n <= 1) return;

    // Bit-reversal permutation
    int j = 0;
    for (int i = 1; i < n; ++i) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }

    for (int len = 2; len <= n; len <<= 1) {
        double ang = (inverse ? 2.0 : -2.0) * M_PI / len;
        Complex wlen(std::cos(ang), std::sin(ang));
        for (int i = 0; i < n; i += len) {
            Complex w(1.0, 0.0);
            int half = len >> 1;
            for (int k = 0; k < half; ++k) {
                Complex u = a[i + k];
                Complex v = a[i + k + half] * w;
                a[i + k] = u + v;
                a[i + k + half] = u - v;
                w *= wlen;
            }
        }
    }

    if (inverse) {
        for (auto &x : a) x /= (double)n;
    }
}

static void fft2DInPlace(ComplexMat &m, bool inverse) {
    int H = (int)m.size();
    if (H == 0) return;
    int W = (int)m[0].size();

    // rows
    for (int y = 0; y < H; ++y) fft1D(m[y], inverse);

    // columns
    ComplexVec col(H);
    for (int x = 0; x < W; ++x) {
        for (int y = 0; y < H; ++y) col[y] = m[y][x];
        fft1D(col, inverse);
        for (int y = 0; y < H; ++y) m[y][x] = col[y];
    }
}

ComplexMat forward2D(const std::vector<std::vector<double>> &channel,
                     int &outH, int &outW) {
    int H = (int)channel.size();
    int W = H == 0 ? 0 : (int)channel[0].size();
    int Hp = nextPow2(std::max(H, 1));
    int Wp = nextPow2(std::max(W, 1));
    outH = Hp;
    outW = Wp;

    ComplexMat m(Hp, ComplexVec(Wp, Complex(0.0, 0.0)));
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            double sign = ((x + y) & 1) ? -1.0 : 1.0;
            m[y][x] = Complex(channel[y][x] * sign, 0.0);
        }
    }
    fft2DInPlace(m, false);
    return m;
}

std::vector<std::vector<double>> inverse2D(const ComplexMat &spectrum,
                                            int origH, int origW) {
    ComplexMat m = spectrum; // copy
    fft2DInPlace(m, true);
    int Hp = (int)m.size();
    int Wp = Hp == 0 ? 0 : (int)m[0].size();
    (void)Hp; (void)Wp;

    std::vector<std::vector<double>> out(origH, std::vector<double>(origW, 0.0));
    for (int y = 0; y < origH; ++y) {
        for (int x = 0; x < origW; ++x) {
            double sign = ((x + y) & 1) ? -1.0 : 1.0;
            out[y][x] = m[y][x].real() * sign;
        }
    }
    return out;
}

QImage spectrumToImage(const std::vector<ComplexMat> &channels, int H, int W) {
    if (channels.empty()) return QImage();
    int Hp = (int)channels[0].size();
    int Wp = Hp == 0 ? 0 : (int)channels[0][0].size();
    if (Hp == 0 || Wp == 0) return QImage();

    // Build log-magnitude for each channel, normalize independently.
    int nch = (int)channels.size();
    std::vector<std::vector<std::vector<double>>> logMag(
        nch, std::vector<std::vector<double>>(Hp, std::vector<double>(Wp, 0.0)));
    std::vector<double> maxV(nch, 0.0);
    for (int c = 0; c < nch; ++c) {
        double mx = 0.0;
        for (int y = 0; y < Hp; ++y) {
            for (int x = 0; x < Wp; ++x) {
                double v = std::log(1.0 + std::abs(channels[c][y][x]));
                logMag[c][y][x] = v;
                if (v > mx) mx = v;
            }
        }
        maxV[c] = mx > 0 ? mx : 1.0;
    }

    QImage img(W, H, QImage::Format_RGB32);
    // Center crop from Hp x Wp to H x W
    int offY = (Hp - H) / 2;
    int offX = (Wp - W) / 2;
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            int sy = y + offY;
            int sx = x + offX;
            int rgb[3] = {0, 0, 0};
            for (int c = 0; c < 3 && c < nch; ++c) {
                double v = logMag[c][sy][sx] / maxV[c] * 255.0;
                if (v < 0) v = 0;
                if (v > 255) v = 255;
                rgb[c] = (int)v;
            }
            if (nch == 1) { rgb[1] = rgb[0]; rgb[2] = rgb[0]; }
            img.setPixel(x, y, qRgb(rgb[0], rgb[1], rgb[2]));
        }
    }
    return img;
}

std::vector<std::vector<std::vector<double>>> imageToChannels(const QImage &img) {
    int H = img.height();
    int W = img.width();
    std::vector<std::vector<std::vector<double>>> ch(
        3, std::vector<std::vector<double>>(H, std::vector<double>(W, 0.0)));
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            QColor c = img.pixelColor(x, y);
            ch[0][y][x] = c.red();
            ch[1][y][x] = c.green();
            ch[2][y][x] = c.blue();
        }
    }
    return ch;
}

QImage channelsToImage(const std::vector<std::vector<std::vector<double>>> &channels,
                       int H, int W) {
    QImage img(W, H, QImage::Format_RGB32);
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            int rgb[3] = {0, 0, 0};
            for (int c = 0; c < 3 && c < (int)channels.size(); ++c) {
                double v = channels[c][y][x];
                if (v < 0) v = 0;
                if (v > 255) v = 255;
                rgb[c] = (int)std::round(v);
            }
            img.setPixel(x, y, qRgb(rgb[0], rgb[1], rgb[2]));
        }
    }
    return img;
}

} // namespace Fourier
