#include "kb_conv.h"

#include <cmath>
#include <complex>

namespace kb {

namespace {

void fft(std::vector<std::complex<double>>& a, bool inverse) {
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1) {
        const double ang = 2.0 * kPi / (double)len * (inverse ? 1.0 : -1.0);
        const std::complex<double> w(std::cos(ang), std::sin(ang));
        for (size_t i = 0; i < n; i += len) {
            std::complex<double> u(1.0, 0.0);
            for (size_t k = 0; k < len / 2; ++k) {
                u = std::complex<double>(u.real() * w.real() - u.imag() * w.imag(),
                                         u.real() * w.imag() + u.imag() * w.real());
                const std::complex<double> p = a[i + k];
                const std::complex<double> q = a[i + k + len / 2] * u;
                a[i + k] = p + q;
                a[i + k + len / 2] = p - q;
            }
        }
    }
    if (inverse) for (auto& v : a) v /= (double)n;
}

}  // namespace

void PartitionedConvolver::prepare(double sr, int blockSize) {
    (void)sr;
    block_ = blockSize;
    fftSize_ = block_ * 2;
    inputAccum_.assign((size_t)block_, 0.f);
    outputAccum_.assign((size_t)fftSize_, 0.f);
    accum_.assign((size_t)fftSize_, std::complex<double>(0.0, 0.0));
    inputSpectrum_.assign((size_t)fftSize_, std::complex<double>(0.0, 0.0));
    re_.assign((size_t)fftSize_, 0.0);
    im_.assign((size_t)fftSize_, 0.0);
}

void PartitionedConvolver::setIr(const std::vector<float>& ir) {
    irSpectrum_.clear();
    if (ir.empty()) return;
    const size_t blocks = (ir.size() + (size_t)block_ - 1) / (size_t)block_;
    irSpectrum_.resize(blocks);
    for (size_t b = 0; b < blocks; ++b) {
        std::vector<std::complex<double>> buf((size_t)fftSize_, std::complex<double>(0.0, 0.0));
        for (int i = 0; i < block_; ++i) {
            const size_t idx = b * (size_t)block_ + (size_t)i;
            if (idx < ir.size()) buf[(size_t)i] = std::complex<double>((double)ir[idx], 0.0);
        }
        fft(buf, false);
        irSpectrum_[b] = std::move(buf);
    }
    clear();
}

void PartitionedConvolver::clear() {
    std::fill(inputAccum_.begin(), inputAccum_.end(), 0.f);
    std::fill(outputAccum_.begin(), outputAccum_.end(), 0.f);
    std::fill(accum_.begin(), accum_.end(), std::complex<double>(0.0, 0.0));
    inputPos_ = 0;
    outputPos_ = 0;
    hasTail_ = false;
}

void PartitionedConvolver::process(const std::vector<float>& in, std::vector<float>& out) {
    out.assign(in.size(), 0.f);
    if (irSpectrum_.empty()) { out = in; return; }

    size_t readPos = 0;
    size_t writePos = 0;
    while (readPos < in.size()) {
        // fill one input block
        for (int i = 0; i < block_; ++i) {
            const size_t idx = readPos + (size_t)i;
            inputAccum_[(size_t)i] = (idx < in.size()) ? in[idx] : 0.f;
        }
        readPos += (size_t)block_;

        // FFT of the zero-padded input block
        for (int i = 0; i < fftSize_; ++i) {
            const double v = (i < block_) ? (double)inputAccum_[(size_t)i] : 0.0;
            accum_[(size_t)i] = std::complex<double>(v, 0.0);
        }
        fft(accum_, false);

        // multiply-accumulate with every IR block
        for (size_t b = 0; b < irSpectrum_.size(); ++b) {
            std::vector<std::complex<double>> prod((size_t)fftSize_);
            for (int i = 0; i < fftSize_; ++i) prod[(size_t)i] = accum_[(size_t)i] * irSpectrum_[b][(size_t)i];
            fft(prod, true);
            for (int i = 0; i < block_; ++i) {
                outputAccum_[(size_t)i] += (float)prod[(size_t)i].real();
            }
        }

        // emit one output block
        const size_t n = std::min((size_t)block_, in.size() - writePos);
        for (size_t i = 0; i < n; ++i) out[writePos + i] = outputAccum_[i];
        writePos += n;
        // shift the accumulator
        for (int i = 0; i < block_; ++i) outputAccum_[(size_t)i] = outputAccum_[(size_t)(i + block_)];
        std::fill(outputAccum_.begin() + block_, outputAccum_.end(), 0.f);
        if (writePos >= in.size()) break;
    }
    hasTail_ = false;
}

}  // namespace kb
