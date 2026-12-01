#pragma once
#include <cstdint>
#include <vector>

#include "colo/Dataset.hpp"

namespace colo {

// Fixed random number in (0, 1) for every instance identifier.
class SeedFunction {
public:
    explicit SeedFunction(std::uint64_t salt) : salt_(salt) {}
    double operator()(int id) const;

private:
    std::uint64_t salt_;
};

struct SampleDraw {
    std::vector<int> indices;          // kept instances
    std::vector<double> probabilities;  // inclusion probability of each kept instance
};

// Keeps instance o of feature f iff u(o) > tau_f * r(o), with tau_f = U(f) / m.
class ThresholdSampler {
public:
    ThresholdSampler(int samplePerFeature, SeedFunction seed);
    SampleDraw draw(const Snapshot& snapshot) const;
    double threshold(const Snapshot& snapshot, int feature) const;

private:
    int samplePerFeature_;
    SeedFunction seed_;
};

}  // namespace colo
