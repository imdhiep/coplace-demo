#include "colo/SampleEstimator.hpp"

namespace colo {

PatternState SampleEstimator::estimate(const Snapshot& snapshot, const SampleDraw& sample) const {
    PatternState state(snapshot);
    for (std::size_t j = 0; j < sample.indices.size(); ++j)
        state.record(sample.indices[j], sample.probabilities[j], enumerator_.participation(sample.indices[j]));
    return state;
}

}  // namespace colo
