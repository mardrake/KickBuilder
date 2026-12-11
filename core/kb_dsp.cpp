#include "kb_dsp.h"

#include <cmath>
#include <complex>

namespace kb {

// ---------------------------------------------------------------- resampler
void resample(const std::vector<float>& in, std::vector<float>& out, double speed, bool wrap) {
    if (in.empty() || speed <= 0.0) { out.clear(); return; }
    speed = clampd(speed, 0.03125, 32.0);
    const size_t nOut = (size_t)std::max(1.0, (double)in.size() / speed);
    out.assign(nOut, 0.0f);
    const double step = speed;
    for (size_t i = 0; i < nOut; ++i) {
        const double pos = (double)i * step;
        size_t i0 = (size_t)std::floor(pos);
        const double frac = pos - (double)i0;
        if (i0 + 1 >= in.size()) {
            double a = in[wrap ? (i0 % in.size()) : (in.size() - 1)];
            double b = a;
            if (!wrap && i0 < in.size()) { a = in[i0]; b = in[in.size() - 1]; }
            out[i] = (float)(a * (1.0 - frac) + b * frac);
        } else {
            out[i] = (float)(in[i0] * (1.0 - frac) + in[i0 + 1] * frac);
        }
    }
}

// ---------------------------------------------------------------- phase vocoder
namespace {
constexpr double kTwoPi = 2.0 * kPi;

void fftInPlace(std::vector<float>& re, std::vector<float>& im, bool inverse) {
    const size_t n = re.size();
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) { std::swap(re[i], re[j]); std::swap(im[i], im[j]); }
    }
    for (size_t len = 2; len <= n; len <<= 1) {
        const double ang = 2.0 * kPi / (double)len * (inverse ? 1.0 : -1.0);
        const double wr = std::cos(ang), wi = std::sin(ang);
        for (size_t i = 0; i < n; i += len) {
            double cr = 1.0, ci = 0.0;
            for (size_t k = 0; k < len / 2; ++k) {
                const double ur = re[i + k], ui = im[i + k];
                const double vr = re[i + k + len / 2] * cr - im[i + k + len / 2] * ci;
                const double vi = re[i + k + len / 2] * ci + im[i + k + len / 2] * cr;
                re[i + k] = ur + vr; im[i + k] = ui + vi;
                re[i + k + len / 2] = ur - vr; im[i + k + len / 2] = ui - vi;
                const double ncr = cr * wr - ci * wi;
                ci = cr * wi + ci * wr; cr = ncr;
            }
        }
    }
    if (inverse) {
        for (size_t i = 0; i < n; ++i) { re[i] /= (double)n; im[i] /= (double)n; }
    }
}
}  // namespace

void TimeStretch::prepare(double sr, int fftSize) {
    sr_ = sr;
    n_ = fftSize;
    ha_ = n_ / 4;
    window_.resize(n_);
    for (int i = 0; i < n_; ++i)
        window_[i] = (float)(0.5 - 0.5 * std::cos(2.0 * kPi * (double)i / (double)(n_ - 1)));
    phaseAcc_.assign(n_, 0.0);
    synthPhase_.assign(n_, 0.0);
    fftIn_.assign(n_, 0.0f);
    fftOut_.assign(n_, 0.0f);
    mag_.assign(n_, 0.0);
    phase_.assign(n_, 0.0);
    ifftMag_.assign(n_, 0.0);
    accum_.assign(n_, 0.0f);
    windowSum_.assign(n_, 0.0f);
    bins_.resize(n_ / 2 + 1);
    for (int i = 0; i < (int)bins_.size(); ++i) bins_[i] = i;
}

void TimeStretch::process(const std::vector<float>& in, std::vector<float>& out, double ratio) {
    if (in.empty()) { out.clear(); return; }
    ratio = clampd(ratio, 0.25, 4.0);
    const int hs = std::max(1, (int)std::lround((double)ha_ * ratio));
    const size_t nOut = (size_t)std::max(1.0, (double)in.size() * ratio + (double)n_);
    out.assign(nOut, 0.0f);
    windowSum_.assign(nOut, 0.0f);
    std::fill(phaseAcc_.begin(), phaseAcc_.end(), 0.0);
    std::fill(synthPhase_.begin(), synthPhase_.end(), 0.0);

    const double omegaBase = kTwoPi / (double)n_;
    double expectedPos = 0.0;
    int outPos = 0;
    bool first = true;

    while (outPos + n_ < (int)out.size() && expectedPos + n_ < (double)in.size() + (double)n_) {
        // analysis frame
        const int inPos = (int)std::floor(expectedPos);
        for (int i = 0; i < n_; ++i) {
            const int idx = inPos + i;
            float v = 0.0f;
            if (idx >= 0 && idx < (int)in.size()) v = in[idx];
            fftIn_[i] = v * window_[i];
        }
        fftInReal_.assign(fftIn_.begin(), fftIn_.end());
        fftInImag_.assign(n_, 0.0f);
        fftInPlace(fftInReal_, fftInImag_, false);

        for (int k = 0; k < (int)bins_.size(); ++k) {
            const double re = fftInReal_[k], im = fftInImag_[k];
            mag_[k] = (float)std::sqrt(re * re + im * im);
            phase_[k] = (float)std::atan2(im, re);
        }

        // Two phase trackers: the analysis tracker advances with the analysis hop
        // (true input phase), the synthesis tracker advances with the (longer)
        // synthesis hop. Both receive the same per-frame deviation, so the
        // output keeps the original pitch while the timeline is stretched.
        for (int k = 0; k < (int)bins_.size(); ++k) {
            const double omega = omegaBase * (double)k;
            if (first) {
                // seed the trackers with the measured phase: the first frame must
                // reconstruct the windowed input verbatim (no correction allowed).
                phaseAcc_[k] = (double)phase_[k];
                synthPhase_[k] = (double)phase_[k];
                const double c0 = std::cos(synthPhase_[k]), s0 = std::sin(synthPhase_[k]);
                fftInReal_[k] = (double)mag_[k] * c0;
                fftInImag_[k] = (double)mag_[k] * s0;
                continue;
            }
            phaseAcc_[k] += omega * (double)ha_;
            double delta = (double)phase_[k] - phaseAcc_[k];
            delta = std::fmod(delta + kPi, 2.0 * kPi);
            if (delta < 0) delta += 2.0 * kPi;
            delta -= kPi;
            phaseAcc_[k] += delta;
            synthPhase_[k] += omega * (double)hs + delta;
            const double outPhase = synthPhase_[k];
            const double c = std::cos(outPhase), s = std::sin(outPhase);
            fftInReal_[k] = (double)mag_[k] * c;
            fftInImag_[k] = (double)mag_[k] * s;
        }
        // hermitian mirror
        for (int k = (int)bins_.size(); k < n_; ++k) {
            const int src = n_ - k;
            fftInReal_[k] = fftInReal_[src];
            fftInImag_[k] = -fftInImag_[src];
        }
        fftInPlace(fftInReal_, fftInImag_, true);

        for (int i = 0; i < n_; ++i) {
            const int o = outPos + i;
            if (o >= 0 && o < (int)out.size()) {
                out[o] += fftInReal_[i];
                windowSum_[(size_t)o] += window_[i];
            }
        }
        // advance
        expectedPos += (double)ha_;
        outPos += hs;
        if (first) { first = false; }

        // guard
        if (outPos > (int)out.size() + 4 * n_) break;
    }
    // normalize by the window overlap sum (COLA) and fade the unreliable edges
    for (int i = 0; i < (int)out.size(); ++i) {
        const double w = windowSum_[(size_t)i];
        if (w > 1e-6) {
            double g = 1.0;
            if (w < 0.25) { const double t = w / 0.25; g = t * t * (3.0 - 2.0 * t); }
            out[i] = (float)(out[i] / w * g);
        } else {
            out[i] = 0.f;
        }
    }
    // trim
    const size_t target = (size_t)std::max(1.0, (double)in.size() * ratio);
    if (out.size() > target) out.resize(target);
}

void timeStretchKeepPitch(const std::vector<float>& in, std::vector<float>& out, double ratio, double sr) {
    static TimeStretch ts;
    static double lastSr = 0.0;
    if (lastSr != sr) { ts.prepare(sr, 2048); lastSr = sr; }
    ts.process(in, out, ratio);
    // A phase vocoder splits off-bin energy into neighbouring bins, which can add
    // a few dB of constructive gain. Match the input peak so levels stay stable.
    const double pin = peakOf(in), pout = peakOf(out);
    if (pout > 1e-6 && pin > 1e-6) {
        const double g = pin / pout;
        for (auto& v : out) v = (float)((double)v * g);
    }
}

void timeStretchRepitch(const std::vector<float>& in, std::vector<float>& out, double ratio) {
    resample(in, out, 1.0 / std::max(ratio, 0.0001));
}

void pitchShift(const std::vector<float>& in, std::vector<float>& out, double semitones, double sr) {
    if (std::fabs(semitones) < 0.001) { out = in; return; }
    const double f = std::pow(2.0, semitones / 12.0);
    std::vector<float> stretched;
    // stretch by f, then resample by f -> pitch * f, length unchanged
    timeStretchKeepPitch(in, stretched, f, sr);
    resample(stretched, out, f);
}

// ---------------------------------------------------------------- helpers
void reverseBuffer(std::vector<float>& b) { std::reverse(b.begin(), b.end()); }

double peakOf(const std::vector<float>& b) {
    double p = 0.0;
    for (float v : b) { const double a = std::fabs((double)v); if (a > p) p = a; }
    return p;
}

double rmsOf(const std::vector<float>& b) {
    if (b.empty()) return 0.0;
    double s = 0.0;
    for (float v : b) s += (double)v * (double)v;
    return std::sqrt(s / (double)b.size());
}

void normalizeTo(std::vector<float>& b, double targetPeak) {
    const double p = peakOf(b);
    if (p < 1e-9) return;
    const double g = targetPeak / p;
    for (auto& v : b) v = (float)(v * g);
}

std::vector<float> fadeEdges(std::vector<float> b, double fadeInSec, double fadeOutSec) {
    if (b.empty()) return b;
    const double sr = 48000.0;
    const size_t fi = (size_t)std::min<double>(b.size(), fadeInSec * sr);
    const size_t fo = (size_t)std::min<double>(b.size(), fadeOutSec * sr);
    for (size_t i = 0; i < fi; ++i) b[i] *= (float)(0.5 - 0.5 * std::cos(kPi * (double)i / (double)std::max<size_t>(1, fi)));
    for (size_t i = 0; i < fo; ++i) {
        const size_t j = b.size() - 1 - i;
        b[j] *= (float)(0.5 - 0.5 * std::cos(kPi * (double)i / (double)std::max<size_t>(1, fo)));
    }
    return b;
}

int detectOnset(const std::vector<float>& b, double sr) {
    if (b.size() < 4) return 0;
    double best = 0.0;
    int bestIdx = 0;
    for (size_t i = 2; i < b.size(); ++i) {
        const double d = std::fabs((double)b[i] - (double)b[i - 1]);
        if (d > best) { best = d; bestIdx = (int)i; }
    }
    (void)sr;
    return bestIdx;
}

}  // namespace kb
