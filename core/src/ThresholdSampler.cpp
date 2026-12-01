#include "colo/ThresholdSampler.hpp"

#include <algorithm>
#include <stdexcept>

#include "colo/Check.hpp"

namespace colo {

double SeedFunction::operator()(int id) const {
    std::uint64_t z = static_cast<std::uint64_t>(id) * 0x9E3779B97F4A7C15ULL ^ salt_;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    z ^= z >> 31;
    return (static_cast<double>(z >> 11) + 0.5) * (1.0 / 9007199254740992.0);
}

ThresholdSampler::ThresholdSampler(int samplePerFeature, SeedFunction seed)
    : samplePerFeature_(samplePerFeature), seed_(seed) {
    if (samplePerFeature < 1) fail<std::invalid_argument>("sample size");
}

double ThresholdSampler::threshold(const Snapshot& snapshot, int feature) const {
    return snapshot.totalUtility(feature) / samplePerFeature_;
}

SampleDraw ThresholdSampler::draw(const Snapshot& snapshot) const {
    SampleDraw sample;
    for (int i = 0; i < snapshot.size(); ++i) {
        const Instance& o = snapshot.at(i);
        const double tau = threshold(snapshot, o.feature);
        if (o.utility > tau * seed_(o.id)) {
            sample.indices.push_back(i);
            sample.probabilities.push_back(std::min(1.0, o.utility / tau));
        }
    }
    return sample;
}

}  // namespace colo
