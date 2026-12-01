#pragma once
#include <memory>
#include <string>
#include <vector>

#include "colo/ChangeAttributor.hpp"
#include "colo/CliqueEnumerator.hpp"
#include "colo/Dataset.hpp"
#include "colo/ErrorBound.hpp"
#include "colo/GridIndex.hpp"
#include "colo/PatternState.hpp"
#include "colo/ThresholdSampler.hpp"

namespace colo {

struct SessionConfig {
    double distance = 200.0;
    int maxPatternSize = 3;
    int samplePerFeature = 300;
    double delta = 0.1;
    std::uint64_t seedSalt = 1;
    bool keepExactReference = true;  // also mine exactly, to show the true values next to the estimates
};

struct InstanceView {
    int id;
    int feature;
    double x;
    double y;
    double utility;
    bool sampled;
    bool participates;  // in the queried pattern (exact if known, false if unknown)
};

struct PatternView {
    std::vector<int> features;
    double estimate;
    double bound;      // for this one pattern at this snapshot (union over its features)
    double listBound;  // valid for all patterns and snapshots at once
    double exact;      // -1 when no exact reference is kept
    std::vector<double> featureTotal;    // U(f)
    std::vector<double> featureShare;    // estimated u(f,c) / U(f)
};

struct GainView {
    double before;
    double after;
    double gain;
    double bound;
    double exactGain;  // NaN-free: equals gain when no exact reference is kept
    bool joins;
};

struct CellGain {
    double x;
    double y;
    double gain;
};

struct ContributionView {
    int id;
    int feature;
    double utility;
    int cause;
    double value;
    double x;
    double y;
};

struct ChangeView {
    double before;
    double after;
    double delta;
    std::vector<double> parts;       // inserted, deleted, utility, neighborhood
    std::vector<double> exactParts;  // empty when no exact reference is kept
    std::vector<ContributionView> top;
};

// Everything the demo front end asks for, answered from the sampled states
// (persistent seeds) of all snapshots.
class DemoSession {
public:
    DemoSession(const SnapshotLoader& loader, SessionConfig config);
    ~DemoSession();

    int snapshotCount() const;
    std::vector<InstanceView> instances(int t, int feature, const std::vector<int>& pattern) const;
    PatternView pattern(int t, const std::vector<int>& features) const;
    std::vector<PatternView> topPatterns(int t, int feature, int count) const;
    GainView openPlace(int t, int feature, double x, double y, double utility, const std::vector<int>& pattern) const;
    std::vector<CellGain> gainMap(int t, int feature, double utility, const std::vector<int>& pattern,
                                  double spacing) const;
    ChangeView change(int t, const std::vector<int>& pattern, int topCount) const;

private:
    struct Frame;
    const Frame& frame(int t) const;

    SessionConfig config_;
    std::vector<std::unique_ptr<Frame>> frames_;
    BernsteinBound bound_;
};

}  // namespace colo
