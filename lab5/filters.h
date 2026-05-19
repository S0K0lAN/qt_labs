#ifndef FILTERS_H
#define FILTERS_H

#include <QImage>
#include <QPointF>
#include <vector>
#include "fourier.h"

namespace Filters {

enum FilterType {
    None,
    LowPass,
    HighPass,
    BandReject,
    BandPass,
    NotchReject,   // narrow-band reject: zero inside small symmetric disks
    NotchPass      // narrow-band pass: keep only small symmetric disks
};

struct NotchPoint {
    double u;   // offset from center (column)
    double v;   // offset from center (row)
    double r;   // radius
};

struct FilterParams {
    FilterType type = None;
    double r1 = 30.0;
    double r2 = 80.0;
    std::vector<NotchPoint> notches;
};

// Build a mask of size H x W (already padded to power-of-two). Values in [0,1].
// Centered: center is at (H/2, W/2).
std::vector<std::vector<double>> buildMask(int H, int W, const FilterParams &p);

// Apply mask to a complex spectrum (centered) in-place.
void applyMask(Fourier::ComplexMat &spectrum,
               const std::vector<std::vector<double>> &mask);

// Visualize mask as QImage (white = passes, black = blocked). Center-cropped to outH x outW.
QImage maskToImage(const std::vector<std::vector<double>> &mask, int outH, int outW);

} // namespace Filters

#endif // FILTERS_H
