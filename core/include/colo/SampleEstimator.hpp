#pragma once
#include "colo/CliqueEnumerator.hpp"
#include "colo/PatternState.hpp"
#include "colo/ThresholdSampler.hpp"

namespace colo {

// Computes participation only for the sampled instances.
class SampleEstimator {
public:
    explicit SampleEstimator(const CliqueEnumerator& enumerator) : enumerator_(enumerator) {}
    PatternState estimate(const Snapshot& snapshot, const SampleDraw& sample) const;

private:
    const CliqueEnumerator& enumerator_;
};

}  // namespace colo
