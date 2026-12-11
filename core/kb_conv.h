// kb_conv.h - partitioned FFT convolution (overlap-add), used by the Convolver module.
#pragma once

#include <complex>
#include <vector>

#include "kb_dsp.h"

namespace kb {

// Uniform-partitioned overlap-add convolver. The IR is split into blocks of
// blockSize; each block is convolved with the input in the frequency domain.
// Cost is O(N/B * log B) instead of O(N * taps).
class PartitionedConvolver {
public:
    void prepare(double sr, int blockSize = 1024);
    void setIr(const std::vector<float>& ir);
    void process(const std::vector<float>& in, std::vector<float>& out);
    bool ready() const { return !irSpectrum_.empty(); }
    void clear();

private:
    int block_ = 1024;
    int fftSize_ = 2048;
    std::vector<float> inputAccum_;
    std::vector<float> outputAccum_;
    size_t inputPos_ = 0;
    size_t outputPos_ = 0;
    std::vector<std::vector<std::complex<double>>> irSpectrum_;
    std::vector<std::complex<double>> inputSpectrum_;
    std::vector<std::complex<double>> accum_;
    std::vector<double> re_, im_;
    bool hasTail_ = false;
};

}  // namespace kb
