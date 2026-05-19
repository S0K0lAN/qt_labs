#ifndef FOURIER_H
#define FOURIER_H

#include <complex>
#include <vector>
#include <QImage>

namespace Fourier {

using Complex = std::complex<double>;
using ComplexVec = std::vector<Complex>;
using ComplexMat = std::vector<ComplexVec>;

// Round up to next power of two (for FFT). If already power of two, returns same.
int nextPow2(int n);

// In-place iterative Cooley-Tukey FFT. Size of a must be power of two.
// inverse=false -> forward DFT (no 1/N), inverse=true -> inverse DFT divides by N.
void fft1D(ComplexVec &a, bool inverse);

// Forward 2D FFT with centering (multiply input by (-1)^(x+y) so DC is at center).
// Input: real-valued channel of size H x W, stored as channel[y][x].
// Output: complex matrix of size Hp x Wp (padded to powers of two) with centered spectrum.
ComplexMat forward2D(const std::vector<std::vector<double>> &channel,
                     int &outH, int &outW);

// Inverse 2D FFT. Input is centered spectrum (Hp x Wp). Output is real channel of size H x W
// (cropped back to original size). Applies (-1)^(x+y) compensation.
std::vector<std::vector<double>> inverse2D(const ComplexMat &spectrum,
                                            int origH, int origW);

// Build a visualization image from a complex spectrum using log-magnitude scaling.
QImage spectrumToImage(const std::vector<ComplexMat> &channels, int H, int W);

// Convert QImage to up to 3 real channels (R,G,B) of size H x W.
std::vector<std::vector<std::vector<double>>> imageToChannels(const QImage &img);

// Convert real channels back to QImage (clamping to 0..255).
QImage channelsToImage(const std::vector<std::vector<std::vector<double>>> &channels,
                      int H, int W);

} // namespace Fourier

#endif // FOURIER_H
