# Lab 5 — Frequency-domain image filtering (Qt6 / C++)

Implements the lab task on top of a 2D DFT computed via the iterative
Cooley–Tukey **FFT** algorithm (bonus included). Supports all six filters:
low-pass, high-pass, band-reject, band-pass, notch-reject (narrow-band
reject) and notch-pass (narrow-band pass).

## Building

```bash
qmake6
make -j$(nproc)
./lab5
```

Requires Qt 6 (`qt6-base-dev` on Debian/Ubuntu).

## Usage

1. **Load image…** — open a PNG/JPG. For images larger than 512×512 the
   program offers to downscale (Fourier without GPU is slow on big images).
2. After loading, the **Fourier spectrum** (centered, log-magnitude,
   per-channel, normalized) is shown automatically.
3. Pick a filter from the dropdown. Adjust `r1` / `r2` (in pixels of the
   padded spectrum coordinates). The **Filter mask** preview updates live.
4. For notch filters, type offsets `(u,v)` from the center and a radius,
   then **Add notch**. Each notch is automatically mirrored around the
   center (as required by the lab). Remove with **Remove selected**.
5. Click **Apply filter**. The result is shown in the bottom-right panel
   and can be saved via **Save result…**.

## Filter semantics

| Filter           | Pass (mask=1)                              |
|------------------|--------------------------------------------|
| Low-pass         | `d ≤ r1`                                   |
| High-pass        | `d ≥ r1`                                   |
| Band-reject      | `d < r1` or `d > r2`                       |
| Band-pass        | `r1 ≤ d ≤ r2`                              |
| Notch-reject     | outside every (mirrored) notch disk        |
| Notch-pass       | inside any (mirrored) notch disk           |

`d` is the Euclidean distance from the spectrum center.

## Implementation notes

* `fourier.cpp` — bit-reversal iterative FFT (`O(N log N)`), 2D transform
  done as row-FFTs then column-FFTs, with `(-1)^(x+y)` centering on the
  input and the same compensation on the output of the inverse.
* Non-power-of-two sizes are zero-padded to the next power of two; the
  result is cropped back.
* The spectrum is computed once on load and cached, so changing the
  filter only re-runs the inverse FFT — interactive parameter tuning
  works without recomputing the forward transform.
* Color images are processed channel-by-channel (R, G, B).

## wash_me.png

Open `wash_me.png` (placed in this directory if present). The spectrum
shows several bright symmetric **point-like peaks** off-axis — these are
the periodic noise components added to the picture. Use the
**Notch-reject** filter and add notches at those bright peaks
(e.g. roughly `u≈±64, v≈0` and `u≈0, v≈±64` for a 256-px padded image,
exact positions depend on the actual image size — read them off the
spectrum view). A radius of `r ≈ 4…10` is usually enough.

A typical successful parameter set was:

* Filter: **Notch-reject**
* Notches (offsets from center, radius):
  * `(64, 0, 6)`, `(0, 64, 6)` (mirrors auto-added)

Save the result with **Save result…** and submit it together with the
spectrum screenshot.
